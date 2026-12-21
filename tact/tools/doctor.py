#!/usr/bin/env python3
"""TacT Doctor：解释错误码、核对目录与源码是否一致。"""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CATALOG_JSON = Path(__file__).resolve().parent / "diag_catalog.json"
CODE_RE = re.compile(r"TACT-[EW]\d{4}")


def load_catalog() -> list[dict]:
    return json.loads(CATALOG_JSON.read_text(encoding="utf-8"))


def cmd_list() -> int:
    for entry in load_catalog():
        print(f"{entry['code']}\t{entry['title']}")
    return 0


def cmd_explain(code: str) -> int:
    wanted = code.upper()
    if not wanted.startswith("TACT-"):
        wanted = f"TACT-{wanted}"
    for entry in load_catalog():
        if entry["code"] == wanted:
            print(f"[{entry['code']}] {entry['title']}")
            print(f"修复    {entry['hint']}")
            print(f"文档    docs/api/Diagnostics.html#{entry['code']}")
            return 0
    print(f"未知编号: {wanted}", file=sys.stderr)
    return 1


def cmd_check() -> int:
    catalog = load_catalog()
    codes = [e["code"] for e in catalog]
    if len(codes) != 68:
        print(f"目录条数应为 68，实际 {len(codes)}", file=sys.stderr)
        return 1
    if len(set(codes)) != len(codes):
        print("目录编号重复", file=sys.stderr)
        return 1
    sources: list[Path] = []
    for folder in (ROOT / "tact", ROOT / "docs"):
        sources.extend(folder.rglob("*"))
    text = "\n".join(
        p.read_text(encoding="utf-8", errors="ignore")
        for p in sources
        if p.suffix in {".hpp", ".cpp", ".md", ".html", ".py", ".json"}
    )
    missing = [c for c in codes if c not in text]
    if missing:
        print("源码或文档未出现: " + ", ".join(missing), file=sys.stderr)
        return 1
    extra = sorted(set(CODE_RE.findall(text)) - set(codes) - {"TACT-E0000"})
    # 允许文档示例之外没有额外编号
    print(f"ok {len(codes)} codes")
    if extra:
        print("额外编号: " + ", ".join(extra))
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="TacT 诊断助手")
    sub = parser.add_subparsers(dest="cmd", required=True)
    sub.add_parser("list")
    explain = sub.add_parser("explain")
    explain.add_argument("code")
    sub.add_parser("check")
    args = parser.parse_args()
    if args.cmd == "list":
        return cmd_list()
    if args.cmd == "explain":
        return cmd_explain(args.code)
    return cmd_check()


if __name__ == "__main__":
    sys.exit(main())
