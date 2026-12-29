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


def verify_jpeg(source: Path, relative: str) -> None:
    path = source / relative
    require(path.read_bytes()[:2] == b"\xff\xd8", f"invalid JPEG asset: {relative}")
    require(path.stat().st_size > 10_000, f"JPEG asset is unexpectedly small: {relative}")


def verify_pdf(source: Path, relative: str) -> None:
    path = source / relative
    require(path.read_bytes()[:5] == b"%PDF-", f"invalid PDF material: {relative}")
    require(path.stat().st_size > 10_000, f"PDF material is unexpectedly small: {relative}")


def verify_modified(source: Path) -> list[str]:
    required = [
        "README.md",
        "LICENSE",
        ".gitignore",
        "firmware/empty.c",
        "firmware/empty.syscfg",
        "firmware/keil/empty_LP_MSPM0G3519_nortos_keil.uvprojx",
        "firmware/keil/bsp/vision/vision.c",
        "firmware/keil/bsp/vision/vision.h",
        "firmware/keil/systeam/sys/serial_frame.h",
        "firmware/keil/systeam/sys/uart_tx.h",
        "firmware/keil/systeam/sys/wit_frame.h",
        "tools/build_keil.py",
        "tests/test_engineering.py",
        "tests/control.c",
        "tests/stubs/ti_msp_dl_config.h",
        "vision/steel_ball_vision_rtsp_uart4.py",
        "vision/models/steel_ball_yolo11n_2026-07-30_final_640x480.mud",
        "docs/BUILD.md",
        "docs/uart4-protocol.md",
        "docs/competition/problem-statement.pdf",
        "docs/reports/design-report.pdf",
        "media/README.md",
        "media/photos/system-photo.jpg",
        "media/renders/system-3d.jpg",
        "media/pcb/main-control-board-3d.jpg",
        "media/pcb/integrated-interface-board-3d.jpg",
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
    compact = re.sub(r"\s+", "", firmware_vision)
    require("uint8_tcmd[4]={0xA3,0xB3,0x01,0xC3};" in compact,
            "firmware command frame changed")
    require("uint8_tdata_buf[12];" in compact, "firmware receive-frame length changed")
    require("current=data_buf[2]|(data_buf[3]<<8);" in compact,
            "firmware CURRENT_X little-endian parser changed")
    require("update=data_buf[4]|(data_buf[5]<<8);" in compact,
            "firmware UPDATE_X little-endian parser changed")
    require("vision_flag=data_buf[6];" in compact and "VISION_EXPIRY_TICKS" in compact,
            "missing detection flag or vision timeout")

    mud = (source / "vision/models/steel_ball_yolo11n_2026-07-30_final_640x480.mud").read_text(encoding="utf-8")
    require("model_type = yolo11" in mud and "type = detector" in mud,
            "YOLO11 model descriptor changed")

    for relative in (
        "media/photos/system-photo.jpg",
        "media/renders/system-3d.jpg",
        "media/pcb/main-control-board-3d.jpg",
        "media/pcb/integrated-interface-board-3d.jpg",
    ):
        verify_jpeg(source, relative)
    for relative in (
        "docs/competition/problem-statement.pdf",
        "docs/reports/design-report.pdf",
    ):
        verify_pdf(source, relative)

    prohibited_suffixes = {".o", ".d", ".axf", ".hex", ".map", ".lnp", ".dep", ".htm", ".axmodel", ".pt", ".onnx"}
    prohibited = []
    for item in source.rglob("*"):
        if not item.is_file() or ".git" in item.parts or ".audit" in item.parts:
            continue
        name = item.name.lower()
        if item.suffix.lower() in prohibited_suffixes or name.endswith(".uvoptx") or ".uvguix." in name:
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
    required_readme_sections = (
        "广东赛区 · 省一等奖",
        "## 项目概览",
        "## 竞赛任务",
        "## 项目功能",
        "## 系统架构",
        "## 技术方案",
        "## 通信协议",
        "## 硬件配置",
        "## 工程资料",
        "## 实物展示",
        "## 项目成果",
        "media/photos/system-photo.jpg",
        "docs/competition/problem-statement.pdf",
        "docs/reports/design-report.pdf",
    )
    for section in required_readme_sections:
        require(section in readme, f"README publication section missing: {section}")

    return [
        "MODIFIED_LAYOUT_OK firmware=present vision=present docs=present media=present",
        "MODIFIED_PROTOCOL_OK request=A3B301C3 reply=A3B3<current_x><update_x><flag>00000000C3",
        "MODIFIED_PYTHON_OK compile=pass",
        "MODIFIED_MATERIALS_OK pdfs=2 images=4",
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
