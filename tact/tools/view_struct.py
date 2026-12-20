#!/usr/bin/env python3
"""把 ``struct_for_view`` JSON 画成 Graphviz。

组件是 Application / Module / Process / Initial / Router / Device。
节点上写出激活的能力、Port、Bus 使用和本节点 Memory；Port 用实线，
Bus 用虚线从 client 指到 host。Memory 不是一层组件。

不依赖第三方 Python 包。``--format png|svg|pdf`` 时调用系统里的 ``dot``。
"""

from __future__ import annotations

import argparse
import html
import json
import subprocess
import sys
from collections.abc import Mapping, Sequence
from typing import Any

# 每层采用一组边框和背景色，层级同时由文字表示。
_PALETTE = {
    "Application": ("#193956", "#F1F5FA"),
    "Module": ("#265EAD", "#E4EEFF"),
    "Process": ("#3667A4", "#FFFFFF"),
    "Initial": ("#875514", "#FFF3D6"),
    "Device": ("#086959", "#DCF5EE"),
    "Router": ("#6444A1", "#F2ECFF"),
}


def extract_json(text: str) -> dict[str, Any]:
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
        raise TypeError("struct_for_view 根必须是对象")
    return obj


def load_view(source: str) -> dict[str, Any]:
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
    """去掉命名空间，只留最后一段类型名。

    ``tact::Topic<"RawImage">`` 显示成 ``RawImage``。
    """
    if not name:
        return "?"
    marker = 'Topic<"'
    start = name.find(marker)
    if start >= 0:
        start += len(marker)
        end = name.find('"', start)
        if end > start:
            return name[start:end]
    return name.partition("<")[0].rsplit("::", 1)[-1]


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


def _title(node: Mapping[str, Any]) -> str:
    """保留应用命名空间，避免模板参数中的限定名遮住组件本名。"""
    name = str(node.get("name", "?"))
    if node.get("layer") == "Application":
        return name.rpartition("::")[0] if name.endswith("::Application") else name
    short = _short_name(name)
    # 泛型设备的驱动类型用于区分多个相同包装器。
    if short == "DriverDevice" and ", " in name:
        return short + " · " + _short_name(name.split(", ", 1)[1].rstrip(">"))
    return short


def _memory_key(host: str, item: Mapping[str, Any]) -> tuple[str, ...]:
    """按宿主、作用域、完整主题和载荷定位存储，避免同名短标签串线。"""
    return (
        host,
        str(item.get("scope", "")),
        str(item.get("topic", "")),
        str(item.get("type", "")),
    )


def _memory_table(
    node: Mapping[str, Any], heading: str, targets: dict[tuple[str, ...], str]
) -> str:
    """同一宿主的 Memory 共用一个外框，每一行提供独立的 Graphviz 连接点。"""
    host = str(node.get("id", "?"))
    rows = [
        '<TABLE BORDER="1" COLOR="#526E8D" CELLBORDER="0" CELLSPACING="0" CELLPADDING="10">',
        f'<TR><TD BGCOLOR="#193956"><FONT COLOR="white">{heading}</FONT></TD></TR>',
    ]
    for index, memory in enumerate(node["memories"]):
        port = f"mem{index}"
        targets[_memory_key(host, memory)] = f"{_quote_id(host)}:{port}"
        topic = html.escape(_short_name(str(memory.get("topic", ""))))
        payload = html.escape(_short_name(str(memory.get("type", ""))))
        scope = html.escape(str(memory.get("scope", "")).upper())
        fill = "#FFFFFF" if index % 2 == 0 else "#EAF0F8"
        rows.append(
            f'<TR><TD PORT="{port}" ALIGN="LEFT" HEIGHT="54" BGCOLOR="{fill}">'
            f'<B>{topic}</B><BR ALIGN="LEFT"/>'
            f'<FONT COLOR="#506987" POINT-SIZE="10">{scope}   {payload}</FONT>'
            '<BR ALIGN="LEFT"/></TD></TR>'
        )
    return "".join(rows) + "</TABLE>"


def _memory_band(
    lines: list[str],
    root: Mapping[str, Any],
    indent: str,
    targets: dict[tuple[str, ...], str],
) -> None:
    """把共享存储布置在数据流上方，各存储与使用它的组件尽量对齐。"""
    host = str(root["id"])
    lines.append(f"{indent}subgraph {_cluster_name(host)}_memory {{")
    lines.append(
        f'{indent}  graph [label="SHARED MEMORY", labeljust=l, labelloc=b, '
        'fontcolor="#193956", fontsize=13, style="rounded,filled", '
        'fillcolor="#DFE9F3", color="#526E8D", margin=16, penwidth=1.5];'
    )

    for index, memory in enumerate(root["memories"]):
        key = _memory_key(host, memory)
        endpoint = _quote_id(f"{host}:mem{index}")
        targets[key] = endpoint
        topic = html.escape(_short_name(key[2]))
        payload = html.escape(_short_name(key[3]))
        scope = html.escape(key[1].upper())
        lines.append(
            f"{indent}  {endpoint} [label=<<B>{topic}</B><BR/>"
            f'<FONT POINT-SIZE="10">{scope}   {payload}</FONT>>, '
            'fillcolor="white", color="#526E8D", fontcolor="#193956"];'
        )
    lines.append(indent + "}")


def _emit_tree(
    lines: list[str],
    node: Mapping[str, Any],
    indent: str,
    targets: dict[tuple[str, ...], str],
    horizontal: bool = False,
) -> None:
    """按 children 递归创建容器；即使没有 Process，Module 也有独立边界。

    容器内的端口或存储卡片沿用原始 ID，因而不会引入虚假的包含关系边。
    """
    children = node.get("children") or []
    layer = str(node.get("layer", "?"))
    title = html.escape(_title(node))
    node_id = str(node.get("id", "?"))
    color, fill = _PALETTE.get(layer, ("#40546A", "#FFFFFF"))
    app = layer == "Application"
    container = bool(children) or layer in ("Application", "Module")
    if container:
        size = 21 if app else 15
        lines.append(f"{indent}subgraph {_cluster_name(node_id)} {{")
        lines.append(
            f'{indent}  graph [style="rounded,filled", color="{color}", '
            f'fillcolor="{fill}", penwidth={2.6 if app else 1.5}, '
            f"margin={24 if app else 14}, labeljust=l, labelloc=t, "
            f'label=<<FONT COLOR="{color}" POINT-SIZE="11">{html.escape(layer.upper())}'
            f'   </FONT><FONT COLOR="{color}" POINT-SIZE="{size}"><B>{title}</B></FONT>>];'
        )
    # 连接点是组件自身的接口；子过程仍是独立节点，可直接连接 Bus。
    inner = indent + "  " if container else indent
    if horizontal:
        for child in children:
            if child.get("layer") == "Initial":
                lines.append(
                    inner
                    + "subgraph cluster_init_"
                    + _cluster_name(str(child["id"]))
                    + ' {graph [style=invis, label="", margin=0];'
                )
                _emit_tree(lines, child, inner, targets)
                lines.append(inner + "}")
        _memory_band(lines, node, inner, targets)
        # 一个共享存储只能与一列对齐，否则多个读者会被强行挤到同一列。
        aligned = set()
        for child in children:
            cid = str(child["id"])
            if child.get("layer") == "Initial":
                mid = list(targets.values())[(len(targets) - 1) // 2]
                lines.append(f"{inner}{{rank=same; {_quote_id(cid)}; {mid};}}")
                continue
            owners = {cid, *(str(n["id"]) for n in child.get("children", []))}
            lines.append(
                inner
                + "{rank=same; "
                + "; ".join(map(_quote_id, sorted(owners)))
                + ";}"
            )
            for edge in node.get("links", []):
                if edge.get("kind") != "bus" or not owners.intersection(
                    edge.get("clients", [])
                ):
                    continue
                mem = targets.get(_memory_key(str(edge.get("host", "?")), edge))
                if mem and mem not in aligned:
                    aligned.add(mem)
                    lines.append(f"{inner}{{rank=same; {_quote_id(cid)}; {mem};}}")
    else:
        rows = []
        if not container:
            rows.extend([html.escape(layer.upper()), f"<B>{title}</B>"])
        elif app:
            rows.append(
                "<B>Shared memory</B>"
                if node.get("memories")
                else "<B>App interface</B>"
            )
        else:
            rows.append(html.escape(str(node.get("trigger") or "Interface")))
        if not container and node.get("trigger"):
            rows.append(html.escape(str(node["trigger"])))
        for port in node.get("ports") or []:
            direction = html.escape(str(port.get("dir", "?")).upper())
            topic = html.escape(_short_name(str(port.get("topic", ""))))
            rows.append(f"{direction}   {topic}")
        for item in node.get("buses") or []:
            topic = html.escape(_short_name(str(item.get("topic", ""))))
            scope = html.escape(str(item.get("scope", "")))
            rows.append(f"BUS {scope}   {topic}")
        caps = list(map(str, node.get("capabilities") or []))
        caption_color = "#D0E0F1" if node.get("memories") else "#536780"
        for offset in range(0, len(caps), 3):
            text = html.escape(" · ".join(caps[offset : offset + 3]))
            rows.append(f'<FONT POINT-SIZE="9" COLOR="{caption_color}">{text}</FONT>')
        label = '<BR ALIGN="LEFT"/>'.join(rows) + '<BR ALIGN="LEFT"/>'
        shape = ""
        if node.get("memories"):
            label = _memory_table(node, label, targets)
            shape = 'shape=plain, style="", '
        background = "#FFFFFF" if container else fill
        tooltip = _escape_dot(str(node.get("name", "")))
        lines.append(
            f'{inner}{_quote_id(node_id)} [{shape}label=<{label}>, tooltip="{tooltip}", '
            f'color="{color}", fontcolor="{color}", fillcolor="{background}"];'
        )
    for child in children:
        if horizontal and child.get("layer") == "Initial":
            continue
        _emit_tree(lines, child, inner, targets)
    if container:
        lines.append(indent + "}")


def _emit_links(
    lines: list[str],
    root: Mapping[str, Any],
    targets: Mapping[tuple[str, ...], str],
    horizontal: bool = False,
) -> None:
    """Port 实线，Bus 虚线。``from``/``host`` 为 ``?`` 的边跳过。"""
    links = root.get("links") or []
    ports = {
        (str(edge.get("from")), str(edge.get("to")))
        for edge in links
        if edge.get("kind") == "port"
    }
    order = {
        str(child.get("id", "?")): i
        for i, child in enumerate(root.get("children") or [])
    }
    modules = {
        str(child.get("id", "?"))
        for child in root.get("children") or []
        if child.get("layer") == "Module"
    }
    parent = {
        str(n["id"]): str(child["id"])
        for child in root.get("children", [])
        if child.get("layer") == "Module"
        for n in child.get("children", [])
    }
    layers: dict[str, str] = {}

    def _collect_layers(node: Mapping[str, Any]) -> None:
        node_id = str(node.get("id", "?"))
        layer = str(node.get("layer", ""))
        if node_id != "?" and layer:
            layers[node_id] = layer
        for child in node.get("children") or []:
            _collect_layers(child)

    _collect_layers(root)

    def _edge_colors(
        src_id: str, dst_id: str = "", default_color: str = "", default_font: str = ""
    ) -> str:
        src_layer = layers.get(src_id, "")
        dst_layer = layers.get(dst_id, "")
        if "Initial" in (src_layer, dst_layer):
            return 'color="#D4A017", fontcolor="#875514", '
        if "Device" in (src_layer, dst_layer):
            return 'color="#1B8A5A", fontcolor="#086959", '
        if default_color:
            return f'color="{default_color}", fontcolor="{default_font}", '
        return ""

    for link in links:
        kind = str(link.get("kind", ""))
        if kind == "port":
            src = str(link.get("from", "?"))
            dst = str(link.get("to", "?"))
            if src == "?" or dst == "?":
                sys.stderr.write(
                    "跳过残缺 Port 边 topic={}\n".format(link.get("topic"))
                )
                continue
            topic = _short_name(str(link.get("topic", "")))
            # 互连的组件以注册顺序决定布局，回边仍保留真实方向和标签。
            reverse = (dst, src) in ports and order.get(src, 0) > order.get(dst, 0)
            constraint = "constraint=false, " if reverse else ""
            # 对外端口连到模块边界，避免纵向布局时箭头穿过标题。
            if src != dst and src in modules and dst in order:
                constraint += f"ltail={_cluster_name(src)}, "
            if src != dst and dst in modules and src in order:
                constraint += f"lhead={_cluster_name(dst)}, "
            edge_colors = _edge_colors(src, dst)
            lines.append(
                f"  {_quote_id(src)} -> {_quote_id(dst)} "
                f'[{constraint}{edge_colors}label="{_escape_dot(topic)}"];'
            )
            continue
        if kind == "bus":
            host = str(link.get("host", "?"))
            if host == "?":
                sys.stderr.write(
                    "跳过无 host 的 Bus 边 topic={}\n".format(link.get("topic"))
                )
                continue
            scope = str(link.get("scope", ""))
            kind_label = "GlobalBus" if scope == "global" else "LocalBus"
            topic = _short_name(str(link.get("topic", "")))
            edge_label = kind_label + " " + topic
            endpoint = targets.get(_memory_key(host, link))
            # 存储行已标明主题，连线上只保留悬停说明，旧格式缺少存储时仍显示标签。
            attribute = "tooltip" if endpoint else "label"
            clients = link.get("clients") or []
            if not clients:
                continue
            if horizontal and endpoint and host == str(root["id"]):
                clients = list(
                    dict.fromkeys(
                        parent.get(str(client), str(client)) for client in clients
                    )
                )
            for client in clients:
                src = str(client)
                if src == "?":
                    continue
                source, dest = _quote_id(src), endpoint or _quote_id(host)
                options = ""
                if horizontal and endpoint and host == str(root["id"]):
                    # 虚线不影响数据流的左右排序，模块内的读者共用边界上的连接点。
                    options = "constraint=false, "
                    if src in modules:
                        options += f"ltail={_cluster_name(src)}, "
                edge_colors = _edge_colors(
                    src, default_color="#758CA6", default_font="#526786"
                )
                lines.append(
                    f"  {source} -> {dest} [style=dashed, {options}{edge_colors}"
                    f'penwidth=1.2, fontsize=9, {attribute}="{_escape_dot(edge_label)}"];'
                )
            continue
        sys.stderr.write(f"忽略未知 links.kind={kind}\n")


def to_dot(root: Mapping[str, Any], rankdir: str = "LR") -> str:
    """把视图对象编成 DOT 文本。

    Args:
        root: ``struct_for_view`` 根对象。
        rankdir: Graphviz ``rankdir``，``LR`` 或 ``TB``。

    Returns:
        完整 DOT 源。
    """
    horizontal = bool(
        rankdir == "LR"
        and root.get("layer") == "Application"
        and root.get("memories")
        and root.get("children")
        and not root.get("ports")
    )
    lines: list[str] = [
        "digraph struct_for_view {",
        "  rankdir=LR; newrank=true;" if horizontal else f"  rankdir={rankdir};",
        "  compound=true;",
        '  graph [fontname="DejaVu Sans", pad=0.2, nodesep=0.32, ranksep=0.48, dpi=120];',
        '  node [fontname="DejaVu Sans", fontsize=11, margin="0.16,0.12", shape=box, style="filled,rounded"];',
        '  edge [fontname="DejaVu Sans", fontsize=10, color="#2D60A6", fontcolor="#224C84", penwidth=1.5, arrowsize=0.75];',
    ]
    targets: dict[tuple[str, ...], str] = {}
    _emit_tree(lines, root, "  ", targets, horizontal)
    _emit_links(lines, root, targets, horizontal)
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


def _parse_args(argv: Sequence[str] | None = None) -> argparse.Namespace:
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


def main(argv: Sequence[str] | None = None) -> int:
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
    except (OSError, ValueError, TypeError) as exc:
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
        sys.stderr.write(f"dot 失败，退出码 {exc.returncode}\n")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
