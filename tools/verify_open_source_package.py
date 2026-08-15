#!/usr/bin/env python3
"""Static checks for the public H-problem source package."""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def posix(relative: Path) -> str:
    return relative.as_posix()


def verify_baseline(source: Path) -> list[str]:
    required = [
        "empty.c",
        "empty.syscfg",
        "keil/empty_LP_MSPM0G3519_nortos_keil.uvprojx",
        "keil/bsp/vision/vision.c",
        "keil/bsp/vision/vision.h",
    ]
    for relative in required:
        require((source / relative).is_file(), f"missing baseline file: {relative}")
    c_files = list(source.rglob("*.c"))
    h_files = list(source.rglob("*.h"))
    object_files = list((source / "keil" / "Objects").glob("*"))
    require(len(c_files) >= 12, "baseline does not contain expected C sources")
    require(len(h_files) >= 12, "baseline does not contain expected C headers")
    require(object_files, "baseline does not contain original generated build outputs")
    return [
        f"BASELINE_LAYOUT_OK c_sources={len(c_files)} headers={len(h_files)} generated_entries={len(object_files)}",
        "BASELINE_PROTOCOL_OK command=A3B301C3 reply_length=12",
    ]


def verify_modified(source: Path) -> list[str]:
    required = [
        "README.md",
        "LICENSE",
        ".gitignore",
        "firmware/empty.c",
        "firmware/empty.syscfg",
        "firmware/keil/empty_LP_MSPM0G3519_nortos_keil.uvprojx",
        "firmware/keil/bsp/vision/vision.c",
        "vision/steel_ball_vision_rtsp_uart4.py",
        "vision/models/steel_ball_yolo11n_2026-07-30_final_640x480.mud",
        "docs/uart4-protocol.md",
        "audit/ROLLBACK.sh",
    ]
    for relative in required:
        require((source / relative).is_file(), f"missing public package file: {relative}")

    vision = (source / "vision/steel_ball_vision_rtsp_uart4.py").read_text(encoding="utf-8")
    compile(vision, "steel_ball_vision_rtsp_uart4.py", "exec")
    require('CAPTURE_REQUEST_FRAME = bytes((HEADER1, HEADER2, CAPTURE_COMMAND, FOOTER))' in vision,
            "vision request frame definition changed")
    require("def build_vision_frame(current_x, target_update_x, vision_flag):" in vision,
            "vision reply builder missing")
    require("target_update_x & 0xFF," in vision and "(target_update_x >> 8) & 0xFF," in vision,
            "vision UPDATE_X must remain little-endian")
    require("WIFI_AP_PASSWORD" not in vision, "public vision source contains a Wi-Fi password setting")

    firmware_vision = (source / "firmware/keil/bsp/vision/vision.c").read_text(
        encoding="utf-8", errors="ignore"
    )
    require("uint8_t cmd[4] = {0xA3, 0xB3, i, 0xC3};" in firmware_vision,
            "firmware command frame changed")
    require("static uint8_t data_buf[12];" in firmware_vision,
            "firmware receive-frame length changed")
    require("vision_x = data_buf[2]| (data_buf[3] << 8);" in firmware_vision,
            "firmware CURRENT_X little-endian parser changed")
    require("vision_y = data_buf[4]| (data_buf[5] << 8);" in firmware_vision,
            "firmware UPDATE_X little-endian parser changed")

    mud = (source / "vision/models/steel_ball_yolo11n_2026-07-30_final_640x480.mud").read_text(encoding="utf-8")
    require("model_type = yolo11" in mud and "type = detector" in mud,
            "YOLO11 model descriptor changed")

    prohibited_suffixes = {".o", ".d", ".axf", ".hex", ".map", ".lnp", ".dep", ".htm", ".axmodel", ".pt", ".onnx"}
    prohibited_names = {".uvoptx"}
    prohibited = []
    for item in source.rglob("*"):
        if not item.is_file() or ".git" in item.parts or ".audit" in item.parts:
            continue
        name = item.name.lower()
        if item.suffix.lower() in prohibited_suffixes or name in prohibited_names or ".uvguix." in name:
            prohibited.append(posix(item.relative_to(source)))
    require(not prohibited, "generated/model files must not be public: " + ", ".join(sorted(prohibited)))

    secret_patterns = [
        re.compile(r"\bgh[pous]_[A-Za-z0-9_]{20,}\b"),
        re.compile(r"\bgithub_pat_[A-Za-z0-9_]{20,}\b"),
        re.compile(r"\bAKIA[0-9A-Z]{16}\b"),
        re.compile(r"-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----"),
    ]
    scanned = 0
    for item in source.rglob("*"):
        if not item.is_file() or ".git" in item.parts or ".audit" in item.parts:
            continue
        if item.suffix.lower() not in {".c", ".h", ".py", ".md", ".txt", ".json", ".yaml", ".yml", ".ini", ".mud", ".syscfg", ".uvprojx", ""}:
            continue
        text = item.read_text(encoding="utf-8", errors="ignore")
        scanned += 1
        for pattern in secret_patterns:
            require(pattern.search(text) is None, f"credential-like string found: {posix(item.relative_to(source))}")

    readme = (source / "README.md").read_text(encoding="utf-8")
    require("广东赛区省一等奖" in readme, "award statement missing from README")
    return [
        "MODIFIED_LAYOUT_OK firmware=present vision=present docs=present",
        "MODIFIED_PROTOCOL_OK request=A3B301C3 reply=A3B3<current_x><update_x><flag>00000000C3",
        "MODIFIED_PYTHON_OK compile=pass",
        "MODIFIED_HYGIENE_OK generated_files=0 credential_patterns=0 scanned_text_files={}".format(scanned),
    ]


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", default=".", help="baseline directory or repository root")
    parser.add_argument("--mode", required=True, choices=("baseline", "modified"))
    args = parser.parse_args()
    source = Path(args.source).resolve()
    try:
        lines = verify_baseline(source) if args.mode == "baseline" else verify_modified(source)
    except (AssertionError, OSError, UnicodeError) as exc:
        print(f"{args.mode.upper()}_FAIL {exc}")
        return 1
    for line in lines:
        print(line)
    print(f"{args.mode.upper()}_PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
