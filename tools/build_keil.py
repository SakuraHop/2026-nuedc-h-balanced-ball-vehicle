"""Rebuild the MSPM0G3519 firmware without changing the checked-in Keil project."""
from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
PROJECT = Path("keil/empty_LP_MSPM0G3519_nortos_keil.uvprojx")
SDK_REL = Path("../../../../sdk/mspm0-sdk/mspm0_sdk_2_10_00_04")
OUTPUT = ROOT / ".audit" / "keil"


def stage_project(work: Path, sdk: Path) -> Path:
    # Older uVision builds can fail before writing a log on non-ANSI paths.
    firmware = shutil.copytree(
        ROOT / "firmware", work / "firmware",
        ignore=shutil.ignore_patterns("Objects", "*.uvoptx", "*.uvguix.*", "*.map"),
    )
    project = firmware / PROJECT
    tree = ET.parse(project)
    for key in ("Cads/VariousControls/IncludePath", "LDads/Misc"):
        field = tree.find(f".//TargetArmAds/{key}")
        if field is None or not field.text:
            raise SystemExit(f"Cannot locate SDK path in {key}")
        original = field.text
        field.text = original.replace(str(SDK_REL), str(sdk))
        field.text = field.text.replace(SDK_REL.as_posix(), sdk.as_posix())
        if field.text == original:
            raise SystemExit(f"Cannot locate SDK path in {key}")
    tree.write(project, encoding="utf-8", xml_declaration=True)
    return project


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    default_sdk = (ROOT / "firmware" / PROJECT.parent / SDK_REL).resolve()
    default_uv4 = Path(os.environ.get("LOCALAPPDATA", "")) / "Keil_v5/UV4/UV4.exe"
    parser.add_argument("--sdk", type=Path, default=default_sdk, help="MSPM0 SDK root")
    parser.add_argument("--uv4", type=Path, default=shutil.which("UV4.exe") or default_uv4)
    args = parser.parse_args()
    sdk, uv4 = args.sdk.resolve(), args.uv4.resolve()
    for required in (uv4, sdk / "source/ti/driverlib/lib/keil/m0p/mspm0gx51x/driverlib.a"):
        if not required.is_file():
            parser.error(f"File not found: {required}. Check --uv4 and --sdk.")

    with tempfile.TemporaryDirectory(prefix="nuedc-h-") as folder:
        work = Path(folder)
        project = stage_project(work, sdk)
        log = work / "build.log"
        result = subprocess.run(
            [uv4, "-r", project, "-j0", "-o", log], cwd=project.parent, check=False,
        )
        if not log.is_file():
            raise SystemExit(f"Keil exited with {result.returncode} without a log. Check TEMP: {work.parent}")
        print(log.read_text(encoding="mbcs", errors="replace"))
        objects = project.parent / "Objects"
        outputs = [objects / (project.stem + ext) for ext in (".axf", ".hex", ".map")]
        # uVision returns 1 for a successful build with warnings.
        if result.returncode not in (0, 1) or not all(p.is_file() and p.stat().st_size for p in outputs):
            raise SystemExit(f"Keil build failed (exit {result.returncode}). No outputs copied.")
        OUTPUT.mkdir(parents=True, exist_ok=True)
        for artifact in [*outputs, log]:
            shutil.copy2(artifact, OUTPUT)
        print(f"Build outputs: {OUTPUT.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
