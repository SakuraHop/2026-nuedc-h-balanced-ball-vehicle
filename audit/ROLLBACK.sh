#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$repo_root"

git reset --hard HEAD
git clean -fd -e .audit/source/ -e .audit/baseline/
python tools/verify_open_source_package.py --source . --mode modified
