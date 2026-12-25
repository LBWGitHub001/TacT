#!/usr/bin/env python3
"""把 ``struct_for_view`` JSON 画成 Graphviz。

组件保留六种层级，专用组件按 role 区分配色和标签。
节点上写出激活的能力、Port、Bus 使用和本节点 Memory；Port 用实线，
GlobalBus 横向分格，虚线接到模块外框。局部存储在所属组件中横排。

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

# 角色决定标题和配色，容器归属与连线始终使用原始层级。
_PALETTE = {
    "Application": ("#193956", "#F1F5FA"),
    "Module": ("#265EAD", "#E4EEFF"),
    "Process": ("#3667A4", "#FFFFFF"),
    "Initial": ("#875514", "#FFF3D6"),
    "Device": ("#086959", "#DCF5EE"),
    "Router": ("#6444A1", "#F2ECFF"),
    "Parameter": ("#8B460B", "#FFE7C7"),
    "Server": ("#A52648", "#FFE7EF"),
    "DataFanout": ("#6444A1", "#F2ECFF"),
    "DataSelector": ("#4338A1", "#E1E7FF"),
}

_ROLE_LAYER = {
    "Parameter": "Module",
    "Server": "Module",
    "DataFanout": "Router",
    "DataSelector": "Router",
}


def _view_role(node: Mapping[str, Any]) -> str:
    """优先读取导出角色。旧数据只认框架类型全名，避免误判业务类名。"""
    layer = str(node.get("layer", "?"))
    role = node.get("role")
    if role is None:
        base = str(node.get("name", "")).partition("<")[0]
        role = base.removeprefix("tact::") if base.startswith("tact::") else ""
    if isinstance(role, str) and _ROLE_LAYER.get(role) == layer:
        return role
    return layer


def _legend(root: Mapping[str, Any]) -> str:
    """只列图中出现的角色，每行最多四项，图例不参与节点布局。"""
    roles = set()

    def collect(node: Mapping[str, Any]) -> None:
        roles.add(_view_role(node))
        for child in node.get("children") or []:
            collect(child)

    collect(root)
    entries = [
        f'<FONT COLOR="{color}">■  {role}</FONT>'
        for role, (color, _) in _PALETTE.items()
        if role in roles and role != "Application"
    ]
    rows = ["     ".join(entries[i : i + 4]) for i in range(0, len(entries), 4)]
    return '<BR ALIGN="LEFT"/>'.join(rows)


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
    # 模板内部可能有多个 Topic；标题只取最外层组件，主题逐项显示在端口行。
    short = _short_name(name.partition("<")[0])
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
    """接口使用浅色底，同一宿主的存储在下方一行横排，分别保留连接点。"""
    host = str(node.get("id", "?"))
    cells = []
    for index, memory in enumerate(node["memories"]):
        port = f"mem{index}"
        targets[_memory_key(host, memory)] = f"{_quote_id(host)}:{port}"
        topic = html.escape(_short_name(str(memory.get("topic", ""))))
        payload = html.escape(_short_name(str(memory.get("type", ""))))
        scope = "GlobalBus" if memory.get("scope") == "global" else "LocalBus"
        cells.append(
            f'<TD PORT="{port}" BGCOLOR="#F0F6FB"><B>{topic}</B><BR/>'
            f'<FONT COLOR="#506987" POINT-SIZE="10">{scope} · {payload}</FONT></TD>'
        )
    return (
        '<TABLE BORDER="0" COLOR="#91ABC3" CELLBORDER="1" CELLSPACING="0" CELLPADDING="9">'
        f'<TR><TD COLSPAN="{len(cells)}" ALIGN="LEFT" BGCOLOR="#FFFFFF">{heading}</TD></TR>'
        f"<TR>{''.join(cells)}</TR></TABLE>"
    )


_HEADER_TABLE = (
    '<TABLE BORDER="0" CELLBORDER="0" CELLSPACING="0" CELLPADDING="7" COLOR="#B8CADA">'
)


def _application_header(
    root: Mapping[str, Any], heading: str, setup: Sequence[Mapping[str, Any]]
) -> str:
    """把应用、初始化组件、全局总线放在固定表头，Port 排序只作用于下方计算区。"""
    rows = [f'<TR><TD ALIGN="LEFT">{heading}</TD></TR>']
    cards = []
    for node in setup:
        role = _view_role(node)
        color, fill = _PALETTE[role]
        name = _title(node)
        label = role if name == role else f"{role} · {name}"
        topics = [
            html.escape(_short_name(bus["topic"])) for bus in node.get("buses", [])
        ]
        topics.extend(node.get("global_refs", []))
        detail = "<BR/>" + " │ ".join(topics) if topics else ""
        cards.append(
            f'<TD COLOR="{color}" BGCOLOR="{fill}" TOOLTIP="{html.escape(str(node.get("name", "")))}">'
            f'<FONT COLOR="{color}"><B>{html.escape(label)}</B>{detail}</FONT></TD>'
        )
    if cards:
        cards.append('<TD BORDER="0" WIDTH="1"> </TD>')
        rows.append(
            '<TR><TD ALIGN="LEFT"><TABLE BORDER="0" CELLSPACING="6" CELLPADDING="8"><TR>'
            + "".join(cards)
            + "</TR></TABLE></TD></TR>"
        )
    if root.get("writes"):
        # 每次写入独占一条通道，槽位上方留出箭头空间。
        gap = 14 + 9 * len(root["writes"])
        rows[-1] += f'<TR><TD HEIGHT="{gap}"></TD></TR>'
    memories = root.get("memories") or []
    if memories:
        cells = ['<TD BGCOLOR="#E0EFF1"><B>GlobalBus</B></TD>']
        for i, memory in enumerate(memories, 1):
            topic = html.escape(_short_name(memory["topic"]))
            payload = html.escape(_short_name(memory.get("type", "")))
            is_param = "ParamTable" in str(memory.get("type", "")) or "ParamTopic" in str(
                memory.get("topic", "")
            )
            if is_param:
                cells.append(
                    f'<TD BGCOLOR="#FFE7C7" COLOR="#8B460B"><FONT COLOR="#8B460B"><B>P</B></FONT>  '
                    f'<B>{topic}</B><BR/><FONT POINT-SIZE="10" COLOR="#8B460B">{payload}</FONT></TD>'
                )
            else:
                cells.append(
                    f'<TD BGCOLOR="white"><FONT COLOR="#007368"><B>G{i}</B></FONT>  '
                    f'<B>{topic}</B><BR/><FONT POINT-SIZE="10" COLOR="#506987">{payload}</FONT></TD>'
                )
        rows.append(
            '<TR><TD ALIGN="LEFT"><TABLE BORDER="0" CELLBORDER="1" COLOR="#91ABC3" CELLSPACING="0" CELLPADDING="9"><TR>'
            + "".join(cells)
            + "</TR></TABLE></TD></TR>"
        )
    rows.append(
        f'<TR><TD ALIGN="LEFT" HEIGHT="{30 + 11 * len(memories)}" VALIGN="BOTTOM"><FONT COLOR="#526780" POINT-SIZE="11"><B>PLUGINS   /   DATA FLOW</B></FONT></TD></TR>'
    )
    return _HEADER_TABLE + "<HR/>".join(rows) + "</TABLE>"


def _connected_port_topics(root: Mapping[str, Any]) -> set[str]:
    """提取两端均已连接的 Port topic（含原串与短名），用于隐藏悬空端口。"""
    connected: set[str] = set()
    for link in root.get("links") or []:
        if str(link.get("kind", "")) != "port":
            continue
        src = str(link.get("from", "?"))
        dst = str(link.get("to", "?"))
        if not src or not dst or src == "?" or dst == "?":
            continue
        topic = str(link.get("topic", ""))
        if topic:
            connected.add(topic)
            connected.add(_short_name(topic))
    return connected


def _emit_tree(
    lines: list[str],
    node: Mapping[str, Any],
    indent: str,
    targets: dict[tuple[str, ...], str],
    horizontal: bool = False,
    connected_ports: set[str] | None = None,
) -> None:
    """按 children 递归创建容器；即使没有 Process，Module 也有独立边界。

    容器内的端口或存储卡片沿用原始 ID，因而不会引入虚假的包含关系边。
    """
    children = node.get("children") or []
    layer = str(node.get("layer", "?"))
    node_id = str(node.get("id", "?"))
    role = _view_role(node)
    # Server 的业务类名区分不同服务，其余专用组件直接使用角色名。
    title = html.escape(role if role != layer else _title(node))
    badge = html.escape(layer.upper()) if role == layer else ""
    if role == "Server" and _title(node) != role:
        badge, title = role, html.escape(_title(node))
    color, fill = _PALETTE.get(role, ("#40546A", "#FFFFFF"))
    app = layer == "Application"
    container = bool(children) or layer in ("Application", "Module")
    if container:
        size = 21 if app else 15
        prefix = (
            f'<FONT COLOR="{color}" POINT-SIZE="11">{badge}   </FONT>' if badge else ""
        )
        heading = (
            f'{prefix}<FONT COLOR="{color}" POINT-SIZE="{size}"><B>{title}</B></FONT>'
        )
        if horizontal:
            setup = [
                child
                for child in children
                if _view_role(child) in ("Initial", "Parameter")
            ]
            heading = _application_header(node, heading, setup)
        lines.append(f"{indent}subgraph {_cluster_name(node_id)} {{")
        lines.append(
            f'{indent}  graph [style="rounded,filled", color="{color}", '
            f'fillcolor="{fill}", penwidth={2.6 if app else 1.5}, '
            f"margin={24 if app else 14}, labeljust=l, labelloc=t, "
            f"label=<{heading}>];"
        )
    # 连接点是组件自身的接口；子过程仍是独立节点，可直接连接 Bus。
    inner = indent + "  " if container else indent
    if horizontal:
        if all(_view_role(child) in ("Initial", "Parameter") for child in children):
            # Graphviz 忽略没有节点的容器，只有初始化组件的应用仍须显示表头。
            lines.append(
                f"{inner}{_quote_id(node_id)} [shape=point, width=0, style=invis];"
            )
        # 独立 DOT 使用编号接点，导出图片时将接点对齐到表头分格。
        references = node.get("references", [])
        if references:
            start = len(lines)
            lines.append(f"{inner}subgraph {_cluster_name(node_id)}_memory {{")
            lines.append(f'{inner}  graph [label="GlobalBus", color="#91ABC3"];')
            for i, memory in references:
                endpoint = _quote_id(f"{node_id}:mem{i}")
                targets[_memory_key(node_id, memory)] = endpoint
                lines.append(
                    f'{inner}  {endpoint} [label="G{i + 1}", fillcolor="white"];'
                )
            lines.append(inner + "}")
            lines[start:] = [line + " // bus-anchor" for line in lines[start:]]
        aligned = set()
        for child in children:
            if child["id"] in node["setup_ids"]:
                continue
            cid = str(child["id"])
            owners = {cid, *(str(n["id"]) for n in child.get("children", []))}
            if len(owners) > 1:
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
                    lines.append(
                        f"{inner}{{rank=same; {_quote_id(cid)}; {mem};}} // bus-anchor"
                    )
    else:
        rows = []
        if not container:
            if badge:
                rows.append(badge)
            rows.append(f"<B>{title}</B>")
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
            raw_topic = str(port.get("topic", ""))
            short_topic = _short_name(raw_topic)
            if connected_ports is not None and raw_topic not in connected_ports and short_topic not in connected_ports:
                continue
            direction = html.escape(str(port.get("dir", "?")).upper())
            topic = html.escape(short_topic)
            rows.append(f"{direction}   {topic}")
        if node.get("global_refs"):
            ids = node["global_refs"]
            refs = "  │  ".join(
                ids if len(ids) <= 2 else [ref.partition(" ")[0] for ref in ids]
            )
            rows.append(f'<FONT COLOR="#007368"><B>{refs}</B></FONT>')
        for item in node.get("buses") or []:
            if item.get("scope") == "local":
                continue
            topic = html.escape(_short_name(str(item.get("topic", ""))))
            scope = html.escape(str(item.get("scope", "")))
            rows.append(f"BUS {scope}   {topic}")
        # 能力只代表可创建槽位，实际存在的 LocalBus 由模块存储表统一展示。
        caps = [
            str(cap)
            for cap in node.get("capabilities") or []
            if cap not in ("bus.local", "memory.local")
        ]
        caption_color = "#536780"
        for offset in range(0, len(caps), 3):
            text = html.escape(" · ".join(caps[offset : offset + 3]))
            rows.append(f'<FONT POINT-SIZE="9" COLOR="{caption_color}">{text}</FONT>')
        label = '<BR ALIGN="LEFT"/>'.join(rows) + '<BR ALIGN="LEFT"/>'
        shape = ""
        if layer == "Router":
            shape = 'style="filled,diagonals", penwidth=1.8, '
        elif role == "Parameter":
            shape = "shape=tab, "
        elif role == "Server":
            shape = "shape=component, "
        if node.get("memories"):
            label = _memory_table(node, label, targets)
            shape = 'shape=plain, style="", '
        background = "#FFFFFF" if container else fill
        name = str(node.get("name", ""))
        # 旧导出器可能把多个模板主题串成一个字符串，不把它当成组件名。
        if 'Topic<"' in name:
            name = f"{name.partition('<')[0]} · {node_id}"
        tooltip = _escape_dot(name)
        lines.append(
            f'{inner}{_quote_id(node_id)} [{shape}label=<{label}>, tooltip="{tooltip}", '
            f'color="{color}", fontcolor="{color}", fillcolor="{background}"];'
        )
    for child in children:
        if horizontal and _view_role(child) in ("Initial", "Parameter"):
            continue
        _emit_tree(lines, child, inner, targets, False, connected_ports)
    if container:
        lines.append(indent + "}")


def _bus_flow(reads: bool, writes: bool) -> str:
    """把 GlobalBus/TransformBus 的读写标记转成客户端视角徽章：R / W / RW。"""
    if reads and writes:
        return "RW"
    if writes:
        return "W"
    if reads:
        return "R"
    return ""


def _emit_transforms(lines: list[str], root: Mapping[str, Any]) -> None:
    """在图底部渲染独立横向 TF 栏及读写方向箭头，忽略无有效客户端的 TF 项。"""
    transforms = []
    for tf in root.get("transforms") or []:
        valid_clients = [
            client
            for client in (tf.get("clients") or [])
            if str(client.get("id", "")) and str(client.get("id", "")) != "?"
        ]
        if valid_clients:
            transforms.append((tf, valid_clients))
    if not transforms:
        return
    cells = ['<TD BGCOLOR="#CFFAFE"><FONT COLOR="#0E7490"><B>TF</B></FONT></TD>']
    for i, (tf, _clients) in enumerate(transforms, 1):
        topic = html.escape(_short_name(str(tf.get("topic", "?"))))
        is_static = bool(tf.get("static", False))
        cap = int(tf.get("capacity", 0) or 0)
        kind_text = "Static" if is_static else f"Dynamic({cap})"
        cells.append(
            f'<TD PORT="tf{i}" BGCOLOR="#ECFEFF"><FONT COLOR="#0E7490"><B>TF{i}</B></FONT>  '
            f'<B>{topic}</B><BR/><FONT POINT-SIZE="10" COLOR="#155E75">{kind_text}</FONT></TD>'
        )
    table = (
        '<TABLE BORDER="0" CELLBORDER="1" COLOR="#0E7490" CELLSPACING="0" CELLPADDING="8"><TR>'
        + "".join(cells)
        + "</TR></TABLE>"
    )
    lines.append("  subgraph cluster_tf {")
    lines.append('    graph [label="", style="rounded", color="#0E7490", bgcolor="#F0FDFA", margin="10"];')
    lines.append(f'    tf_bar [shape=plain, style="", margin="0", label=<{table}>];')
    lines.append("  }")
    for i, (_tf, valid_clients) in enumerate(transforms, 1):
        for client in valid_clients:
            cid = str(client.get("id", ""))
            reads = bool(client.get("reads", False))
            writes = bool(client.get("writes", False))
            flow = _bus_flow(reads, writes)
            node_name = _quote_id(cid)
            if reads and writes:
                lines.append(
                    f'  {node_name} -> tf_bar:tf{i} [dir=both, color="#0E7490", fontcolor="#0E7490", '
                    f'style=dashed, penwidth=1.3, label="RW"];'
                )
            elif writes:
                lines.append(
                    f'  {node_name} -> tf_bar:tf{i} [color="#0E7490", fontcolor="#0E7490", '
                    f'style=solid, penwidth=1.4, label="W"];'
                )
            elif reads:
                lines.append(
                    f'  tf_bar:tf{i} -> {node_name} [color="#0E7490", fontcolor="#0E7490", '
                    f'style=dashed, penwidth=1.2, label="R"];'
                )
            else:
                lines.append(
                    f'  {node_name} -> tf_bar:tf{i} [dir=none, color="#0E7490", style=dashed, label="{flow}"];'
                )


def _emit_links(
    lines: list[str],
    root: Mapping[str, Any],
    targets: Mapping[tuple[str, ...], str],
    horizontal: bool = False,
) -> None:
    """Port 实线，全局访问合并到模块外框，局部 Bus 仅列槽位。``from``/``host`` 为 ``?`` 的边跳过。"""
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

    writers = {
        (str(child["id"]), _memory_key(str(root["id"]), bus))
        for child in root.get("children") or []
        if _view_role(child) in ("Initial", "Parameter")
        for bus in child.get("buses") or []
        if bus.get("writes") is True
    }
    bus_access: dict[tuple[str, tuple[str, ...]], set[str]] = {}

    def _collect_bus_access(node: Mapping[str, Any]) -> None:
        nid = str(node.get("id", "?"))
        owner = parent.get(nid, nid)
        for bus in node.get("buses") or []:
            if bus.get("scope") != "global":
                continue
            key = (owner, _memory_key(str(root["id"]), bus))
            if bus.get("writes") is True:
                bus_access.setdefault(key, set()).add("in")
            if bus.get("reads") is True:
                bus_access.setdefault(key, set()).add("out")
        for child in node.get("children") or []:
            _collect_bus_access(child)

    _collect_bus_access(root)
    banded_flow = root.get("bus_flow") or {}
    for link in links:
        kind = str(link.get("kind", ""))
        if kind == "port":
            src = str(link.get("from", "?"))
            dst = str(link.get("to", "?"))
            if not src or not dst or src == "?" or dst == "?":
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
            if scope == "local":
                continue
            kind_label = "GlobalBus" if scope == "global" else "LocalBus"
            topic = _short_name(str(link.get("topic", "")))
            edge_label = kind_label + " " + topic
            endpoint = targets.get(_memory_key(host, link))
            # 存储行已标明主题，连线上只保留悬停说明，旧格式缺少存储时仍显示标签。
            attribute = "tooltip" if endpoint else "label"
            clients = link.get("clients") or []
            if not clients:
                continue
            if horizontal and host == str(root["id"]):
                clients = [
                    client for client in clients if client not in root["setup_ids"]
                ]
            if scope == "global" and host == str(root["id"]):
                clients = list(
                    dict.fromkeys(
                        parent.get(str(client), str(client)) for client in clients
                    )
                )
            for client in clients:
                src = str(client)
                if src == "?":
                    continue
                if src == host and endpoint:
                    continue
                source, dest = _quote_id(src), endpoint or _quote_id(host)
                options = ""
                marker = ""
                flow = ""
                if scope == "global" and host == str(root["id"]):
                    # 虚线不影响数据流的左右排序，模块内的读者共用边界上的连接点。
                    options = "constraint=false, "
                    if horizontal and endpoint:
                        index = int(endpoint.rsplit(":mem", 1)[1].rstrip('"'))
                        flow = banded_flow.get((src, index), "")
                        marker = " // bus-wire " + json.dumps([host, index, src, flow])
                    else:
                        flags = bus_access.get((src, _memory_key(host, link)), set())
                        flow = _bus_flow("out" in flags, "in" in flags)
                    if src in modules:
                        options += f"ltail={_cluster_name(src)}, "
                if (src, _memory_key(host, link)) in writers:
                    lines.append(
                        f'  {source} -> {dest} [{options}color="#B45309", penwidth=1.6, tooltip="WRITE {_escape_dot(topic)}"];'
                    )
                    continue
                dir_attr = {
                    "W": "dir=forward",
                    "R": "dir=back",
                    "RW": "dir=both",
                    "in": "dir=forward",
                    "out": "dir=back",
                    "in/out": "dir=both",
                }.get(flow, "dir=none")
                flow_suffix = f" ({flow})" if flow else ""
                edge_colors = _edge_colors(
                    src,
                    default_color="#007368" if scope == "global" else "#758CA6",
                    default_font="#526786",
                )
                lines.append(
                    f"  {source} -> {dest} [style=dashed, {options}{edge_colors}"
                    f'{dir_attr}, penwidth=1.2, fontsize=9, {attribute}="{_escape_dot(edge_label + flow_suffix)}"];{marker}'
                )
            continue
        sys.stderr.write(f"忽略未知 links.kind={kind}\n")


def _banded_view(root: Mapping[str, Any]) -> dict[str, Any]:
    """按完整存储键给全局访问编号，将全局接线聚合到模块。输入 JSON 保持不变。"""
    host = str(root["id"])
    memories = root.get("memories") or []
    numbers = {_memory_key(host, m): i for i, m in enumerate(memories)}
    setup_ids = {
        n["id"] for n in root["children"] if _view_role(n) in ("Initial", "Parameter")
    }
    # 一个槽位每个模块只接一次。新旧导出分别可能只提供 buses 或 links。
    clients = {i: set() for i in numbers.values()}
    owners = {}

    writes = []
    access: dict[tuple[str, int], set[str]] = {}

    def collect(node, owner):
        """递归记录所属模块，并从过程卡片移走全局访问标记。"""
        owners[node["id"]] = owner
        buses = []
        written = set()
        for bus in node.get("buses") or []:
            index = numbers.get(_memory_key(host, bus))
            if index is None:
                buses.append(bus)
            else:
                clients[index].add(owner)
                if bus.get("writes") is True:
                    access.setdefault((owner, index), set()).add("in")
                    if owner in setup_ids:
                        written.add(index)
                if bus.get("reads") is True:
                    access.setdefault((owner, index), set()).add("out")
        return dict(
            node,
            written=written,
            buses=buses,
            children=[collect(c, owner) for c in node.get("children") or []],
        )

    children = [collect(n, n["id"]) for n in root["children"]]
    links, missing = [], set()
    for link in root.get("links", []):
        index = numbers.get(_memory_key(host, link))
        if link.get("kind") == "bus" and link.get("host") == host and index is not None:
            clients[index].update(
                owners[c] for c in link.get("clients", []) if c in owners
            )
        else:
            links.append(link)
    setup = [child for child in children if child["id"] in setup_ids]
    # 按目标槽位从左到右排列写入者，避免两条写入线交换顺序。
    setup.sort(key=lambda child: min(child["written"], default=len(memories)))
    children = setup + [child for child in children if child["id"] not in setup_ids]
    for card, child in enumerate(setup):
        for index in sorted(child["written"]):
            writes.append([host, index, child["id"], card, len(setup)])
    bus_flow = {
        key: _bus_flow("out" in flags, "in" in flags)
        for key, flags in access.items()
    }
    for child in children:
        refs = []
        for i, ids in clients.items():
            if child["id"] not in ids:
                continue
            if i in child["written"]:
                prefix = "WRITE "
            else:
                flow = bus_flow.get((child["id"], i), "")
                prefix = f"{flow.upper()} " if flow else ""
            refs.append(
                prefix + f"G{i + 1} {html.escape(_short_name(memories[i]['topic']))}"
            )
        child["global_refs"] = refs
    for i, ids in clients.items():
        if ids - setup_ids:
            missing.add(i)
            links.append(
                dict(
                    memories[i], kind="bus", host=host, clients=sorted(ids - setup_ids)
                )
            )
    return dict(
        root,
        children=children,
        links=links,
        setup_ids=setup_ids,
        writes=writes,
        bus_flow=bus_flow,
        references=[(i, memories[i]) for i in sorted(missing)],
    )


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
        and root.get("children")
        and (
            root.get("memories")
            or any(_view_role(n) in ("Initial", "Parameter") for n in root["children"])
            or not any(
                link.get("kind") == "bus" and link.get("host") == root["id"]
                for link in root.get("links", [])
            )
        )
        and not root.get("ports")
    )
    if horizontal:
        root = _banded_view(root)
    lines: list[str] = [
        "digraph struct_for_view {",
        "  rankdir=LR; newrank=true;" if horizontal else f"  rankdir={rankdir};",
        "  compound=true;",
        '  graph [fontname="DejaVu Sans", pad=0.2, nodesep=0.32, ranksep=0.48, dpi=120];',
        '  node [fontname="DejaVu Sans", fontsize=11, margin="0.16,0.12", shape=box, style="filled,rounded"];',
        '  edge [fontname="DejaVu Sans", fontsize=10, color="#2D60A6", fontcolor="#224C84", penwidth=1.5, arrowsize=0.75];',
    ]
    targets: dict[tuple[str, ...], str] = {}
    legend = _legend(root)
    if legend:
        lines.append(
            f"  graph [labelloc=b, labeljust=l, fontsize=11, label=<{legend}>];"
        )
    connected_ports = _connected_port_topics(root)
    _emit_tree(lines, root, "  ", targets, horizontal, connected_ports)
    _emit_links(lines, root, targets, horizontal)
    _emit_transforms(lines, root)
    if horizontal:
        for write in root["writes"]:
            lines.append("  // bus-wire " + json.dumps(write))
    lines.append("}")
    lines.append("")
    return "\n".join(lines)


def _wire_layout(source: str, wires: list) -> str:
    """在 dot 已排好的图上接线。坐标单位为点，原点在左下角。"""

    def layout(fmt):
        """从同一份输入取得表格绘制指令及可复用的固定布局。"""
        return subprocess.check_output(
            ["dot", "-T" + fmt], input=source.encode()
        ).decode()

    objects = {obj["name"]: obj for obj in json.loads(layout("json"))["objects"]}
    header = objects[_cluster_name(wires[0][0])]["_ldraw_"]
    start = next(i for i, op in enumerate(header) if op.get("text") == "GlobalBus")
    cells = [op["points"] for op in header[start + 1 :] if op["op"] == "P"]
    caption = next(op for op in header if "DATA FLOW" in op.get("text", ""))
    caption_right = caption["pt"][0] + caption["width"] + 10
    boxes = {
        name: tuple(map(float, obj["bb"].split(",")))
        for name, obj in objects.items()
        if "bb" in obj
    }
    result = [layout("dot").rsplit("}", 1)[0]]
    # 最后一块填充色是 GlobalBus 行标题，之前各块依次是初始化卡片。
    cards = [op["points"] for op in header[:start] if op["op"] == "P"][:-1]
    write_lane = 0
    for k, wire in enumerate(wires):
        # 一格一条横向通道。下方模块从同列外侧引入，绕开上方组件。
        _, index, client = wire[:3]
        cell = cells[index]
        x = (cell[0][0] + cell[2][0]) / 2
        if len(wire) == 5:
            # 表头中的卡片和槽位均由 HTML 表格绘制，按实际边界连接。
            card_index, count = wire[3], wire[4]
            card = cards[-count + card_index]
            sx = (card[0][0] + card[2][0]) / 2
            sy = min(pt[1] for pt in card)
            y = max(pt[1] for pt in cell)
            lane = y + 16 + 9 * write_lane
            write_lane += 1
            pos = f"e,{x},{y} {sx},{sy} {sx},{sy} {sx},{lane} {sx},{lane} {sx},{lane} {x},{lane} {x},{lane} {x},{lane} {x},{y + 8} {x},{y + 8}"
            result.append(
                f'writer{k} [shape=point,width=0,style=invis,pos="{sx},{sy}!"];'
            )
            result.append(
                f'write_slot{k} [shape=point,width=0,style=invis,pos="{x},{y}!"];'
            )
            result.append(
                f'writer{k} -> write_slot{k} [color="#B45309",penwidth=1.6,tooltip="WRITE G{index + 1} · {_escape_dot(client)}",pos="{pos}"];'
            )
            continue
        flow = wire[3] if len(wire) >= 4 else ""
        y = min(pt[1] for pt in cell)
        lane = y - 16 - 11 * index
        box = boxes.get(_cluster_name(client))
        if not box:
            node = objects[client]
            cx, cy = map(float, node["pos"].split(","))
            box = (
                cx - 36 * float(node["width"]),
                cy,
                cx + 36 * float(node["width"]),
                cy + 36 * float(node["height"]),
            )
        left, bottom, right, top = box
        above = [
            b for b in boxes.values() if b[1] >= top and b[0] < right and b[2] > left
        ]
        if above:
            branch = min(left, *(b[0] for b in above)) - 7 - 4 * index
            end = (
                left,
                top - 12 - min(55, top - bottom - 24) * (index + 1) / (len(cells) + 1),
            )
            points = [(x, y), (x, lane), (branch, lane), (branch, end[1]), end]
        else:
            branch = left + (right - left) * (index + 1) / (len(cells) + 1)
            end = (branch, top)
            points = [(x, y), (x, lane), (branch, lane), end]
        # 先绕过数据流标题，再回到模块上方的接线位置。
        if branch < caption_right:
            bypass = caption_right + 5 * index
            turn = caption["pt"][1] - 9 - 2 * index
            points[2:3] = [(bypass, lane), (bypass, turn), (branch, turn)]
        arrow_to_gsm = flow in ("W", "RW", "in", "in/out")
        arrow_to_client = flow in ("R", "RW", "out", "in/out")
        spline_pts = list(points)
        if arrow_to_gsm:
            spline_pts[0] = (x, y - 8)
        if arrow_to_client:
            if above:
                spline_pts[-1] = (end[0] - 8, end[1])
            else:
                spline_pts[-1] = (end[0], end[1] + 8)
        # nop2 按三次贝塞尔段读取路径。重合控制点保持直角折线。
        path = [spline_pts[0]]
        for idx, b in enumerate(spline_pts[1:]):
            a = spline_pts[idx]
            path.extend([a, b, b])
        pos_parts = []
        if arrow_to_gsm:
            pos_parts.append(f"s,{x},{y}")
        if arrow_to_client:
            pos_parts.append(f"e,{end[0]},{end[1]}")
        pos_parts.extend(f"{u},{v}" for u, v in path)
        pos = " ".join(pos_parts)
        dir_attr = {
            (True, True): "dir=both",
            (True, False): "dir=back",
            (False, True): "dir=forward",
            (False, False): "dir=none",
        }[(arrow_to_gsm, arrow_to_client)]
        color = "#007368"
        for suffix, (u, v), has_arrow in (
            ("slot", (x, y), arrow_to_gsm),
            ("tap", end, arrow_to_client),
        ):
            if has_arrow:
                result.append(
                    f'gb{k}_{suffix} [shape=point,width=0,style=invis,pos="{u},{v}!"];'
                )
            else:
                result.append(
                    f'gb{k}_{suffix} [shape=point,width=.065,label="",color="{color}",fillcolor="{color}",pos="{u},{v}!"];'
                )
        flow_tag = f" ({flow})" if flow else ""
        result.append(
            f'gb{k}_slot -> gb{k}_tap [{dir_attr},color="{color}",style=dashed,penwidth=1.2,arrowsize=0.7,tooltip="GlobalBus G{index + 1} · {_escape_dot(client)}{flow_tag}",pos="{pos}"];'
        )
    return "\n".join(result + ["}"])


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
    # 先测量计算区，再把横向总线与分隔线延伸到应用边界。DOT 单独使用时
    # 保留自适应宽度，不要求生成 DOT 的机器已安装 Graphviz。
    wires = []
    body = []
    for line in dot_source.splitlines():
        if line.endswith(" // bus-anchor"):
            continue
        if " // bus-wire " in line and line.endswith("]"):
            wires.append(json.loads(line.rsplit(" // bus-wire ", 1)[1]))
        else:
            body.append(line)
    if wires:
        dot_source = "\n".join(body)
    bus_cell = '<TD BGCOLOR="white">'
    if _HEADER_TABLE in dot_source and bus_cell in dot_source:
        plain = subprocess.run(
            ["dot", "-Tplain"],
            input=dot_source.encode("utf-8"),
            stdout=subprocess.PIPE,
            check=True,
        ).stdout
        # plain 使用英寸，HTML 表格使用点。给应用边距和 GlobalBus 标题留白。
        width = round(float(plain.splitlines()[0].split()[2]) * 72)
        count = dot_source.count(bus_cell)
        cell_width = max(1, (width - 160) // count)
        dot_source = dot_source.replace(
            bus_cell, f'<TD BGCOLOR="white" WIDTH="{cell_width}">'
        )
        # 留出初始组件的自然宽度，右侧空白由透明单元格吸收。
        setup_count = dot_source.count('TOOLTIP="')
        spacer = max(1, width - 108 - setup_count * 210)
        dot_source = dot_source.replace(
            '<TD BORDER="0" WIDTH="1">', f'<TD BORDER="0" WIDTH="{spacer}">', 1
        )
    engine = []
    if wires:
        dot_source = _wire_layout(dot_source, wires)
        engine = ["-Knop2"]
    subprocess.run(
        ["dot", *engine, "-T" + image_format, "-o", output_path],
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
