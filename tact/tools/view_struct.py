#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""把 ``struct_for_view`` JSON 画成 Graphviz。

组件是 Application / Module / Process / Initial / Router / Device。
节点上写出激活的能力、Port、Bus 使用和本节点 Memory；Port 用实线，
Bus 用虚线从 client 指到 host。Memory 不是一层组件。

不依赖第三方 Python 包。``--format png|svg|pdf`` 时调用系统里的 ``dot``。
"""

from __future__ import annotations

import argparse
import json
import subprocess
import sys
from typing import Any, Dict, List, Mapping, Optional, Sequence

# Graphviz 按层级上色。未知 layer 仍白。
_LAYER_FILL = {
    "Application": "lightblue",
    "Module": "lightgoldenrod1",
    "Process": "lightgrey",
    "Initial": "palegreen",
    "Device": "lightpink",
    "Router": "lightcyan",
}


def extract_json(text: str) -> Dict[str, Any]:
    """从可能夹杂 ``struct_info`` 的文本里解析第一个 JSON 对象。

    Args:
        text: 文件或 stdout 全文。

    Returns:
        ``struct_for_view`` 根对象。

    Raises:
        ValueError: 找不到 ``{`` 或 JSON 不完整。
    """
    start = text.find("{")
    if start < 0:
        raise ValueError("输入里没有 JSON 对象")
    try:
        obj, _ = json.JSONDecoder().raw_decode(text[start:])
    except json.JSONDecodeError as exc:
        raise ValueError("无法解析 struct_for_view JSON") from exc
    if not isinstance(obj, dict):
        raise ValueError("struct_for_view 根必须是对象")
    return obj


def load_view(source: str) -> Dict[str, Any]:
    """从文件或 stdin 读取视图。

    Args:
        source: 路径，或 ``-`` 表示 stdin。

    Returns:
        根 JSON 对象。
    """
    if source == "-":
        return extract_json(sys.stdin.read())
    with open(source, encoding="utf-8") as handle:
        return extract_json(handle.read())


def _short_name(name: str) -> str:
    """去掉命名空间，只留最后一段类型名。"""
    if not name:
        return "?"
    return name.rsplit("::", 1)[-1]


def _escape_dot(text: str) -> str:
    """转义 Graphviz 双引号标签。"""
    return (
        text.replace("\\", "\\\\")
        .replace('"', '\\"')
        .replace("\n", "\\n")
        .replace("\r", "")
    )


def _quote_id(node_id: str) -> str:
    """路径 id 含点号，必须加引号。"""
    return '"' + _escape_dot(node_id) + '"'


def _cluster_name(node_id: str) -> str:
    """Graphviz subgraph 名不能含点号。"""
    return "cluster_" + node_id.replace(".", "_")


def _node_label(node: Mapping[str, Any]) -> str:
    """拼节点标签：短名、trigger、能力、ports / buses / memories。"""
    name = str(node.get("name", ""))
    short = _short_name(name)
    layer = str(node.get("layer", ""))
    if layer and short and short != layer:
        title = layer + " " + short
    else:
        title = layer or short or "?"
    lines: List[str] = [title]
    trigger = str(node.get("trigger", ""))
    if trigger:
        lines.append(trigger)
    capabilities = node.get("capabilities") or []
    if capabilities:
        lines.append("cap " + " ".join(str(item) for item in capabilities))
    for port in node.get("ports") or []:
        direction = str(port.get("dir", "?"))
        topic = _short_name(str(port.get("topic", "")))
        lines.append(direction + " " + topic)
    for bus in node.get("buses") or []:
        scope = str(bus.get("scope", ""))
        topic = _short_name(str(bus.get("topic", "")))
        lines.append("bus " + scope + " " + topic)
    for memory in node.get("memories") or []:
        scope = str(memory.get("scope", ""))
        topic = _short_name(str(memory.get("topic", "")))
        lines.append("mem " + scope + " " + topic)
    return "\\n".join(_escape_dot(line) for line in lines)


def _emit_node(lines: List[str], node: Mapping[str, Any], indent: str) -> None:
    """写一个 Graphviz node 语句。"""
    node_id = str(node.get("id", "?"))
    fill = _LAYER_FILL.get(str(node.get("layer", "")), "white")
    lines.append(
        '{indent}{qid} [label="{label}", fillcolor={fill}];'.format(
            indent=indent,
            qid=_quote_id(node_id),
            label=_node_label(node),
            fill=fill,
        )
    )


def _emit_tree(lines: List[str], node: Mapping[str, Any], indent: str) -> None:
    """有子组件则包成 cluster，并把本节点留在里面给 Bus 边用。"""
    children = node.get("children") or []
    if not children:
        _emit_node(lines, node, indent)
        return
    node_id = str(node.get("id", "?"))
    title = "{layer} {name}".format(
        layer=node.get("layer", ""),
        name=node.get("name", ""),
    )
    lines.append(
        "{indent}subgraph {cluster} {{".format(
            indent=indent, cluster=_cluster_name(node_id)
        )
    )
    inner = indent + "  "
    lines.append('{inner}label="{label}";'.format(inner=inner, label=_escape_dot(title)))
    _emit_node(lines, node, inner)
    for child in children:
        _emit_tree(lines, child, inner)
    lines.append(indent + "}")


def _emit_links(lines: List[str], root: Mapping[str, Any]) -> None:
    """Port 实线，Bus 虚线。``from``/``host`` 为 ``?`` 的边跳过。"""
    for link in root.get("links") or []:
        kind = str(link.get("kind", ""))
        if kind == "port":
            src = str(link.get("from", "?"))
            dst = str(link.get("to", "?"))
            if src == "?" or dst == "?":
                sys.stderr.write("跳过残缺 Port 边 topic={}\n".format(link.get("topic")))
                continue
            topic = _short_name(str(link.get("topic", "")))
            lines.append(
                "  {src} -> {dst} [label=\"{topic}\"];".format(
                    src=_quote_id(src),
                    dst=_quote_id(dst),
                    topic=_escape_dot(topic),
                )
            )
            continue
        if kind == "bus":
            host = str(link.get("host", "?"))
            if host == "?":
                sys.stderr.write("跳过无 host 的 Bus 边 topic={}\n".format(link.get("topic")))
                continue
            scope = str(link.get("scope", ""))
            kind_label = "GlobalBus" if scope == "global" else "LocalBus"
            topic = _short_name(str(link.get("topic", "")))
            edge_label = kind_label + " " + topic
            clients = link.get("clients") or []
            if not clients:
                continue
            for client in clients:
                src = str(client)
                if src == "?":
                    continue
                # 自己既是 host 又是 client 时仍画一条边，表示在本节点创建并使用。
                lines.append(
                    "  {src} -> {dst} [style=dashed, label=\"{label}\"];".format(
                        src=_quote_id(src),
                        dst=_quote_id(host),
                        label=_escape_dot(edge_label),
                    )
                )
            continue
        sys.stderr.write("忽略未知 links.kind={}\n".format(kind))


def to_dot(root: Mapping[str, Any], rankdir: str = "LR") -> str:
    """把视图对象编成 DOT 文本。

    Args:
        root: ``struct_for_view`` 根对象。
        rankdir: Graphviz ``rankdir``，``LR`` 或 ``TB``。

    Returns:
        完整 DOT 源。
    """
    lines: List[str] = [
        "digraph struct_for_view {",
        "  rankdir={};".format(rankdir),
        "  compound=true;",
        '  node [shape=box, style="filled,rounded"];',
        "  edge [fontsize=10];",
    ]
    _emit_tree(lines, root, "  ")
    _emit_links(lines, root)
    lines.append("}")
    lines.append("")
    return "\n".join(lines)


def render_dot(dot_source: str, output_path: str, image_format: str) -> None:
    """调用系统 ``dot`` 把 DOT 渲成图片。

    Args:
        dot_source: DOT 文本。
        output_path: 输出路径。
        image_format: ``png``、``svg`` 或 ``pdf``，原样交给 ``dot -T``。

    Raises:
        FileNotFoundError: 找不到 ``dot``。
        subprocess.CalledProcessError: ``dot`` 失败。
    """
    subprocess.run(
        ["dot", "-T" + image_format, "-o", output_path],
        input=dot_source.encode("utf-8"),
        check=True,
    )


def _parse_args(argv: Optional[Sequence[str]] = None) -> argparse.Namespace:
    """解析命令行。"""
    parser = argparse.ArgumentParser(
        description="读取 struct_for_view JSON，生成组件功能拓扑图。"
    )
    parser.add_argument(
        "json_file",
        help="JSON 文件，或 - 表示 stdin",
    )
    parser.add_argument(
        "-o",
        "--output",
        default="",
        help="输出路径；默认把 DOT 写到 stdout",
    )
    parser.add_argument(
        "--format",
        choices=("dot", "png", "svg", "pdf"),
        default="dot",
        help="输出格式；png/svg/pdf 需要系统安装 Graphviz",
    )
    parser.add_argument(
        "--rankdir",
        choices=("LR", "TB"),
        default="LR",
        help="Graphviz 布局方向",
    )
    return parser.parse_args(argv)


def main(argv: Optional[Sequence[str]] = None) -> int:
    """入口。

    Args:
        argv: 参数列表；None 则用 ``sys.argv``。

    Returns:
        进程退出码。
    """
    args = _parse_args(argv)
    try:
        view = load_view(args.json_file)
        dot_source = to_dot(view, rankdir=args.rankdir)
    except (OSError, ValueError) as exc:
        sys.stderr.write(str(exc) + "\n")
        return 1

    if args.format == "dot":
        if args.output:
            with open(args.output, "w", encoding="utf-8") as handle:
                handle.write(dot_source)
        else:
            sys.stdout.write(dot_source)
        return 0

    if not args.output:
        sys.stderr.write("png/svg/pdf 必须指定 -o 输出路径\n")
        return 1
    try:
        render_dot(dot_source, args.output, args.format)
    except FileNotFoundError:
        sys.stderr.write("找不到 dot，请安装 Graphviz 后再用 --format png|svg|pdf\n")
        return 1
    except subprocess.CalledProcessError as exc:
        sys.stderr.write("dot 失败，退出码 {}\n".format(exc.returncode))
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
