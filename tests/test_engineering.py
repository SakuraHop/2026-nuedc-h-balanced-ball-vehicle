"""Run with python -B -m unittest discover -s tests -v and a host GCC on PATH."""
import importlib.util
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch


ROOT = Path(__file__).resolve().parents[1]


def load_sender():
    path = ROOT / "vision/steel_ball_vision_rtsp_uart4.py"
    spec = importlib.util.spec_from_file_location("camera_sender", path)
    module = importlib.util.module_from_spec(spec)
    maix = SimpleNamespace(**dict.fromkeys("app camera display err image nn pinmap rtsp uart".split()))
    with patch.dict(sys.modules, maix=maix):
        spec.loader.exec_module(module)
    module.UART_DEBUG = False
    return module


sender = load_sender()


class VisionTests(unittest.TestCase):
    def test_split_requests(self):
        stream = bytearray()
        request = bytes.fromhex("A3 B3 01 C3")
        for split in range(1, 4):
            chunks = iter([b"\xa3" + request[:split], request[split:] + bytes(200),
                           b"invalid" + request + request[:2], request[2:]])
            serial = SimpleNamespace(read=lambda: next(chunks))
            result = [sender.poll_capture_request(serial, stream) for _ in range(4)]
            self.assertEqual(result, [False, True, True, True])
            self.assertLess(len(stream), 4)

    def test_capture_timeout(self):
        state = sender.Capture()
        state.request(0)
        self.assertFalse(state.update(0.5, None))
        self.assertTrue(state.update(0.99, 311))
        self.assertFalse(state.update(1.0, 42))
        state.request(2)
        self.assertFalse(state.update(3.0, 51))
        self.assertEqual(state.locked_x, 311)
        state.request(5)
        self.assertTrue(state.update(5.1, 0))
        self.assertEqual(state.locked_x, 0)

    def test_uart_writes(self):
        data = bytearray()

        def partial(frame):
            data.extend(frame[:3])
            return len(frame[:3])

        sender.send_vision_data(SimpleNamespace(write=partial), 321, 318, True)
        self.assertEqual(data, bytes.fromhex("a3 b3 41 01 3e 01 01 00 00 00 00 c3"))
        self.assertEqual(sender.build_vision_frame(-1, 640, False)[2:7], b"\0\0\x7f\x02\0")
        with self.assertRaises(OSError):
            sender.send_vision_data(SimpleNamespace(write=lambda frame: 0), 2, 2, True)

    def test_detection(self):
        boxes = [SimpleNamespace(w=w, h=3, score=score)
                 for w, score in [(0, 1), (3, 0.8), (4, 0.95), (2, float("nan"))]]
        self.assertIs(sender.find_best_object(boxes), boxes[2])
        self.assertIsNone(sender.find_best_object([]))
        self.assertIsNone(sender.find_best_object(None))


class FirmwareTests(unittest.TestCase):
    def test_controller_with_real_frames(self):
        cc = shutil.which(os.environ.get("CC", "gcc"))
        self.assertIsNotNone(cc, "Install GCC or set CC to a C11 compiler")
        env = os.environ.copy()
        env["PATH"] = str(Path(cc).parent) + os.pathsep + env.get("PATH", "")
        frames = b"".join(sender.build_vision_frame(*frame)
                          for frame in [(321, 318, True), (0, 318, False), (0, 0, True)])
        includes = [ROOT / "tests/stubs"]
        for directory in ["bsp", "systeam"]:
            includes.extend(p for p in (ROOT / "firmware/keil" / directory).iterdir() if p.is_dir())
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "control.exe"
            subprocess.run([cc, "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror",
                            *["-I" + str(p.relative_to(ROOT)) for p in includes],
                            "tests/control.c", "-o", exe, "-lm"],
                           cwd=ROOT, env=env, check=True, timeout=60)
            subprocess.run([exe], input=frames, env=env, check=True, timeout=10)


if __name__ == "__main__":
    unittest.main()
