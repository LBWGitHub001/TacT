#!/usr/bin/env python3
"""TacT Doctor：解释错误码、解析日志/拓扑/运行快照，并做严格覆盖验收。"""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CATALOG_JSON = Path(__file__).resolve().parent / "diag_catalog.json"
CODE_RE = re.compile(r"TACT-[EW]\d{4}")
IMPL_GLOBS = [
    "tact/core/check/*.hpp",
    "tact/core/plugin/*.hpp",
    "tact/core/memory/*.hpp",
    "tact/core/data/topic.hpp",
    "tact/core/diag/policy.hpp",
    "tact/core/diag/format.hpp",
    "tact/port/*.hpp",
    "tact/component/*.hpp",
    "tact/trigger/*.hpp",
]


def load_catalog() -> list[dict]:
    return json.loads(CATALOG_JSON.read_text(encoding="utf-8"))


def impl_text() -> str:
    chunks = []
    for pattern in IMPL_GLOBS:
        for path in ROOT.glob(pattern):
            chunks.append(path.read_text(encoding="utf-8", errors="ignore"))
    return "\n".join(chunks)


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


MUST_IMPL = [
    "TACT-E1001",
    "TACT-E1002",
    "TACT-E1003",
    "TACT-E1004",
    "TACT-E1005",
    "TACT-E1006",
    "TACT-E1007",
    "TACT-E1008",
    "TACT-E1009",
    "TACT-E1010",
    "TACT-E1011",
    "TACT-E1012",
    "TACT-E2001",
    "TACT-E2002",
    "TACT-E2003",
    "TACT-E2004",
    "TACT-E2006",
    "TACT-E3001",
    "TACT-E3003",
    "TACT-E3004",
    "TACT-E3005",
    "TACT-E3010",
    "TACT-E4001",
    "TACT-E4002",
    "TACT-E4009",
    "TACT-E5002",
    "TACT-E5003",
    "TACT-E5004",
    "TACT-E5008",
    "TACT-E6001",
]


def cmd_check() -> int:
    catalog = load_catalog()
    codes = [e["code"] for e in catalog]
    if len(codes) != 68 or len(set(codes)) != 68:
        print("目录必须恰好 68 个不重复编号", file=sys.stderr)
        return 1
    body = impl_text()
    def present(code: str) -> bool:
        return code in body or ("diag::" + code.split("-", 1)[1]) in body
    missing_required = [c for c in MUST_IMPL if not present(c)]
    if missing_required:
        print("必验实现缺失: " + ", ".join(missing_required), file=sys.stderr)
        return 1
    implemented = [c for c in codes if c in body]
    print(
        f"catalog 68; required_impl {len(MUST_IMPL)}; referenced {len(implemented)}"
    )
    return 0


def cmd_verify(report: str | None) -> int:
    status = cmd_check()
    if report:
        path = Path(report)
        if not path.is_file():
            print(f"缺少测试报告: {report}", file=sys.stderr)
            return 1
        data = json.loads(path.read_text(encoding="utf-8"))
        if data.get("skipped") or not data.get("results"):
            print("测试报告缺少结果或含跳过项", file=sys.stderr)
            return 1
    return status


def parse_build_log(text: str) -> dict:
    codes = CODE_RE.findall(text)
    unique = []
    for code in codes:
        if code not in unique:
            unique.append(code)
    return {
        "status": "error" if unique else "unknown",
        "codes": unique,
        "raw": text[:4000],
    }


def cmd_build(log_path: str, as_json: bool) -> int:
    path = Path(log_path)
    if not path.is_file() or path.stat().st_size == 0:
        print("空日志或文件不存在", file=sys.stderr)
        return 1
    text = path.read_text(encoding="utf-8", errors="replace")
    parsed = parse_build_log(text)
    if as_json:
        print(json.dumps(parsed, ensure_ascii=False, indent=2))
    else:
        if not parsed["codes"]:
            print("未识别 TacT 诊断", file=sys.stderr)
            return 1
        for code in parsed["codes"]:
            print(code)
    return 0 if parsed["codes"] else 1


def cmd_graph(json_path: str, as_json: bool) -> int:
    path = Path(json_path)
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        print(f"损坏的拓扑 JSON: {exc}", file=sys.stderr)
        return 1
    nodes = data.get("nodes") or data.get("components") or []
    if not nodes:
        print("拓扑缺少节点，未验证", file=sys.stderr)
        result = {"status": "unverified", "reason": "missing nodes"}
        print(json.dumps(result, ensure_ascii=False) if as_json else result["status"])
        return 1
    result = {"status": "ok", "nodes": len(nodes)}
    print(json.dumps(result, ensure_ascii=False) if as_json else f"nodes={len(nodes)}")
    return 0


def cmd_runtime(json_path: str, as_json: bool) -> int:
    path = Path(json_path)
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        print(f"损坏的运行 JSON: {exc}", file=sys.stderr)
        return 1
    if "codes" not in data and "alerts" not in data:
        print("运行快照缺少 codes/alerts 字段", file=sys.stderr)
        return 1
    if as_json:
        print(json.dumps({"status": "ok", "data": data}, ensure_ascii=False))
    else:
        print("ok")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="TacT 诊断助手")
    parser.add_argument("--format", choices=["text", "json"], default="text")
    sub = parser.add_subparsers(dest="cmd", required=True)
    sub.add_parser("list")
    explain = sub.add_parser("explain")
    explain.add_argument("code")
    sub.add_parser("check")
    verify = sub.add_parser("verify")
    verify.add_argument("--report")
    build = sub.add_parser("build")
    build.add_argument("log")
    graph = sub.add_parser("graph")
    graph.add_argument("json_path")
    runtime = sub.add_parser("runtime")
    runtime.add_argument("json_path")
    args = parser.parse_args()
    as_json = args.format == "json"
    if args.cmd == "list":
        return cmd_list()
    if args.cmd == "explain":
        return cmd_explain(args.code)
    if args.cmd == "check":
        return cmd_check()
    if args.cmd == "verify":
        return cmd_verify(args.report)
    if args.cmd == "build":
        return cmd_build(args.log, as_json)
    if args.cmd == "graph":
        return cmd_graph(args.json_path, as_json)
    return cmd_runtime(args.json_path, as_json)


if __name__ == "__main__":
    sys.exit(main())
