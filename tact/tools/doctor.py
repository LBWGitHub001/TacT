#!/usr/bin/env python3
"""TacT Doctor：解释错误码、解析日志/拓扑/运行快照，并做严格覆盖验收。"""

from __future__ import annotations

import argparse
import hashlib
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
            source = path.read_text(encoding="utf-8", errors="ignore")
            chunks.append(re.sub(r"//[^\n]*|/\*.*?\*/", "", source, flags=re.S))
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
    "TACT-E3002", "TACT-E3009", "TACT-E5001", "TACT-E5005", "TACT-E5006", "TACT-E5007",
    "TACT-W1001", "TACT-W1004", "TACT-W1006", "TACT-W2002", "TACT-W2004",
    "TACT-W2005", "TACT-W2009", "TACT-E6001", "TACT-W1011",
]


def referenced_codes() -> set[str]:
    body = impl_text()
    return {"TACT-" + code for code in re.findall(
        r"(?:\[TACT-|diag::|\bfail\()([EW]\d{4})\b", body
    )}


def cmd_check() -> int:
    catalog = load_catalog()
    codes = [e["code"] for e in catalog]
    if len(codes) != 69 or len(set(codes)) != 69:
        print("目录必须恰好 69 个不重复编号", file=sys.stderr)
        return 1
    entries = re.findall(r'\{([EW]\d{4}), "([^"]*)", "([^"]*)"\}',
                         (ROOT / "tact/core/diag/catalog.hpp").read_text())
    cpp = {"TACT-" + code: (title, hint) for code, title, hint in entries}
    if cpp != {e["code"]: (e["title"], e["hint"]) for e in catalog}:
        print("C++ 与 Doctor 目录不一致", file=sys.stderr)
        return 1
    implemented = referenced_codes()
    missing_required = sorted(set(MUST_IMPL) - implemented)
    if missing_required:
        print("必验实现缺失: " + ", ".join(missing_required), file=sys.stderr)
        return 1
    print(
        f"catalog 69; required_impl {len(MUST_IMPL)}; referenced {len(implemented)}"
    )
    return 0


def fingerprint() -> str:
    digest = hashlib.sha256()
    for folder in ("tact", "tests", "cmake", "examples"):
        for path in sorted((ROOT / folder).rglob("*")):
            if path.suffix in {".hpp", ".cpp", ".py", ".json", ".cmake", ".txt"}:
                digest.update(path.relative_to(ROOT).as_posix().encode() + b"\0")
                digest.update(hashlib.sha256(path.read_bytes()).digest())
    digest.update((ROOT / "CMakeLists.txt").read_bytes())
    return digest.hexdigest()


def read_object(path: str) -> dict:
    data = json.loads(Path(path).read_text(encoding="utf-8"))
    if not isinstance(data, dict):
        raise ValueError("需要 JSON 对象")
    return data


def cmd_verify(report: str) -> int:
    if cmd_check():
        return 1
    data = read_object(report)
    if data.get("source") != fingerprint():
        raise ValueError("缺少或过期的源码指纹，请重新运行测试")
    rows = data.get("results")
    if data.get("skipped") or data.get("failed") or not isinstance(rows, list) or not rows:
        raise ValueError("结果缺失、失败或含跳过项")
    expected = {(e["code"], case) for e in load_catalog() for case in ("trigger", "control")}
    for row in rows:
        if not isinstance(row, dict) or row.get("status") != "passed" or row.get("skipped"):
            raise ValueError(f"场景未通过 {row}")
        pair = (row.get("code"), row.get("case"))
        if pair not in expected:
            raise ValueError(f"重复或未知场景 {pair}")
        observed = [pair[0]] if pair[1] == "trigger" else []
        if row.get("observed") != observed or not isinstance(row.get("test"), str) or not row["test"].strip():
            raise ValueError(f"实测编号或测试名不符 {pair}")
        expected.remove(pair)
    if expected:
        raise ValueError(f"缺少 {len(expected)} 项，首项 {min(expected)}")
    missing = {e["code"] for e in load_catalog()} - referenced_codes()
    if missing:
        raise ValueError("缺少实现引用 " + ", ".join(sorted(missing)))
    print("136 个场景报告校验通过")
    return 0


def parse_build_log(text: str) -> dict:
    lines = [line for line in text.splitlines() if re.search(r"(?:error|warning):", line)]
    known = {e["code"] for e in load_catalog()}
    codes = list(dict.fromkeys(c for line in lines for c in CODE_RE.findall(line) if c in known))
    status = "error" if any("error:" in line for line in lines) else "warning" if codes else "unknown"
    return {"status": status, "codes": codes, "raw": text[:4000]}


def emit(result: dict, as_json: bool) -> int:
    if as_json:
        print(json.dumps(result, ensure_ascii=False))
    else:
        print(result["status"], *result["codes"], result.get("reason", ""))
        for item in load_catalog():
            if item["code"] in result["codes"]:
                print(item["title"], item["hint"])
    return int(result["status"] not in ("ok", "warning"))


def cmd_graph(path: str, as_json: bool) -> int:
    data = read_object(path)
    # Accept the native recursive structure export as well as a flat node array.
    stack = [data] if "children" in data else data.get("nodes", data.get("components"))
    if not isinstance(stack, list) or not stack:
        raise ValueError("缺少非空节点数组")
    ids, ports, strict_out = set(), {}, {}
    while stack:
        node = stack.pop()
        if not isinstance(node, dict) or not isinstance(node.get("id"), str) or not node["id"]:
            raise ValueError("节点需要非空 id")
        if node["id"] in ids:
            raise ValueError("节点 id 重复")
        ids.add(node["id"])
        children = node.get("children", [])
        if not isinstance(children, list) or not isinstance(node.get("ports"), list):
            raise ValueError("children 和 ports 必须为数组")
        stack.extend(children)
        for port in node["ports"]:
            if not isinstance(port, dict) or port.get("dir") not in ("in", "out"):
                raise ValueError("无效端口方向")
            topic = port.get("symbol") or port.get("topic")
            if not isinstance(topic, str) or not topic or topic == "?":
                raise ValueError("无效 Topic")
            ports.setdefault(topic, []).append(port["dir"])
            if port["dir"] == "out":
                # 未提供 strict 字段的旧 JSON 默认视为严格，以兼容既有检查。
                strict_out[topic] = bool(port.get("strict", True))
    issues = {}
    for topic, directions in ports.items():
        ins, outs = directions.count("in"), directions.count("out")
        if ins != 1 or outs != 1:
            if outs > 1:
                issues[topic] = "TACT-E1003"
            elif ins > 1:
                issues[topic] = "TACT-E1004"
            elif not outs:
                issues[topic] = "TACT-E1001"
            elif strict_out.get(topic, True):
                issues[topic] = "TACT-E1002"
            else:
                issues[topic] = "TACT-W1011"
    all_codes = sorted(set(issues.values()))
    has_error = any(c.startswith("TACT-E") for c in all_codes)
    has_warning = any(c.startswith("TACT-W") for c in all_codes)
    status = "error" if has_error else "warning" if has_warning else "ok" if ports else "unverified"
    return emit({"status": status,
                 "nodes": len(ids), "codes": all_codes, "issues": issues,
                 "reason": "仅检查端口配对，等待关系未验证"}, as_json)


def cmd_runtime(path: str, as_json: bool) -> int:
    data = read_object(path)
    known = {e["code"] for e in load_catalog()}
    codes = []
    if not any(k in data for k in ("codes", "alerts")):
        raise ValueError("缺少 codes 或 alerts")
    for field in ("codes", "alerts"):
        rows = data.get(field, [])
        if not isinstance(rows, list):
            raise ValueError(f"{field} 必须为数组")
        for row in rows:
            code = row.get("code") if isinstance(row, dict) and field == "alerts" else row
            if code not in known:
                raise ValueError(f"未知编号 {code}")
            codes.append(code)
    status = "error" if any(c.startswith("TACT-E") for c in codes) else "warning" if codes else "unverified"
    return emit({"status": status, "codes": codes}, as_json)


def main() -> int:
    parser = argparse.ArgumentParser(description="TacT 诊断助手")
    parser.add_argument("--format", choices=["text", "json"], default="text")
    sub = parser.add_subparsers(dest="cmd", required=True)
    sub.add_parser("list")
    explain = sub.add_parser("explain")
    explain.add_argument("code")
    sub.add_parser("check")
    verify = sub.add_parser("verify")
    sub.add_parser("fingerprint")
    verify.add_argument("--report", required=True)
    build = sub.add_parser("build")
    build.add_argument("log", nargs="?")
    build.add_argument("--log", dest="log_file")
    graph = sub.add_parser("graph")
    graph.add_argument("json_path")
    runtime = sub.add_parser("runtime")
    runtime.add_argument("json_path")
    for command in (build, graph, runtime):
        command.add_argument("--format", choices=["text", "json"], default=argparse.SUPPRESS)
    args = parser.parse_args()
    as_json = args.format == "json"
    if args.cmd == "fingerprint":
        print(fingerprint())
        return 0
    if args.cmd == "list":
        return cmd_list()
    if args.cmd == "explain":
        return cmd_explain(args.code)
    if args.cmd == "check":
        return cmd_check()
    if args.cmd == "verify":
        return cmd_verify(args.report)
    if args.cmd == "build":
        path = args.log_file or args.log
        if not path:
            parser.error("需要日志路径")
        return emit(parse_build_log(Path(path).read_text(errors="replace")), as_json)
    if args.cmd == "graph":
        return cmd_graph(args.json_path, as_json)
    return cmd_runtime(args.json_path, as_json)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (ValueError, OSError, TypeError, RecursionError) as exc:
        if "json" in sys.argv or "--format=json" in sys.argv:
            print(json.dumps({"status": "invalid", "reason": str(exc)}, ensure_ascii=False))
        else:
            print(exc, file=sys.stderr)
        sys.exit(1)
