#!/usr/bin/env python3
"""用 examples/ 源码更新 docs/api 教程页中的 C++ 代码块，并刷新搜索索引关键词。

重复执行不会叠加代码块。依赖：仅标准库。
"""

from __future__ import annotations

import html
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
API = ROOT / "docs" / "api"
EX = ROOT / "examples"

LESSONS = [
    "beginner/01_hello",
    "beginner/02_ports",
    "beginner/03_timer",
    "beginner/04_input_trigger",
    "beginner/05_pipeline",
    "beginner/06_structure",
    "intermediate/07_process",
    "intermediate/08_local_bus",
    "intermediate/09_global_bus",
    "intermediate/10_initial",
    "intermediate/11_timestamp",
    "intermediate/12_parameter",
    "intermediate/13_configuration",
    "advanced/14_outputs",
    "advanced/15_fanout",
    "advanced/16_selector",
    "advanced/17_service",
    "advanced/18_device",
    "advanced/19_signal",
    "advanced/20_custom_trigger",
    "advanced/21_plugin",
    "advanced/22_live_parameters",
    "systems/23_camera",
    "systems/24_fusion",
    "systems/25_tracking",
    "systems/26_mode_switch",
    "systems/27_stereo",
    "systems/28_auto_aim",
    "debugging/29_payload",
    "debugging/30_duplicate",
    "debugging/31_slow_consumer",
    "debugging/32_missing",
    "debugging/33_init_order",
    "debugging/34_shutdown",
    "debugging/35_isolation",
    "debugging/36_run_budget",
    "debugging/37_delivery",
]

KEYWORDS = [
    "alignas", "alignof", "auto", "bool", "break", "case", "catch", "char", "class",
    "const", "consteval", "constexpr", "continue", "decltype", "default", "delete",
    "do", "double", "else", "enum", "explicit", "extern", "false", "float", "for",
    "friend", "goto", "if", "inline", "int", "long", "namespace", "new", "noexcept",
    "nullptr", "operator", "override", "private", "protected", "public", "return",
    "short", "signed", "sizeof", "static", "static_assert", "struct", "switch",
    "template", "this", "throw", "true", "try", "typedef", "typename", "union",
    "unsigned", "using", "virtual", "void", "volatile", "while",
]


def highlight(source: str) -> str:
    out = []
    i = 0
    n = len(source)
    while i < n:
        if source.startswith("//", i):
            j = source.find("\n", i)
            if j < 0:
                j = n
            out.append('<span class="hljs-comment">' + html.escape(source[i:j]) + "</span>")
            i = j
            continue
        if source.startswith("/*", i):
            j = source.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append('<span class="hljs-comment">' + html.escape(source[i:j]) + "</span>")
            i = j
            continue
        if source[i] in "\"'":
            q = source[i]
            j = i + 1
            while j < n and source[j] != q:
                if source[j] == "\\":
                    j += 2
                    continue
                j += 1
            j = min(j + 1, n)
            cls = "hljs-meta" if source.startswith("#include", max(0, i - 40)) else "hljs-string"
            out.append(f'<span class="{cls}">' + html.escape(source[i:j]) + "</span>")
            i = j
            continue
        if source.startswith("#", i):
            j = source.find("\n", i)
            if j < 0:
                j = n
            out.append('<span class="hljs-meta">' + html.escape(source[i:j]) + "</span>")
            i = j
            continue
        m = re.match(r"[A-Za-z_]\w*", source[i:])
        if m:
            tok = m.group(0)
            esc = html.escape(tok)
            if tok in KEYWORDS:
                out.append(f'<span class="hljs-keyword">{esc}</span>')
            else:
                out.append(esc)
            i += len(tok)
            continue
        out.append(html.escape(source[i]))
        i += 1
    return "".join(out)


CODE_RE = re.compile(
    r'(<pre class="example-code"><code class="language-cpp">)(.*?)(</code></pre>)',
    re.S,
)


def lesson_sources(rel: str) -> list[Path]:
    folder = EX / rel
    files = [folder / "main.cpp", folder / "application.hpp"]
    broken = folder / "broken.cpp"
    if broken.exists():
        files.append(broken)
    return [p for p in files if p.exists()]


def sync_tutorial(index: int, rel: str) -> None:
    page = API / f"Tutorial{index:02d}.html"
    text = page.read_text()
    sources = lesson_sources(rel)
    blocks = list(CODE_RE.finditer(text))
    if len(blocks) < len(sources):
        raise SystemExit(f"{page.name}: 代码块 {len(blocks)} < 源文件 {len(sources)}")
    pieces = []
    last = 0
    for i, path in enumerate(sources):
        m = blocks[i]
        pieces.append(text[last:m.start(2)])
        pieces.append(highlight(path.read_text().rstrip() + "\n"))
        last = m.end(2)
    pieces.append(text[last:])
    page.write_text("".join(pieces))


NAV = '''        <a href="Changelog.html">版本日志</a>
        <a href="Migration.html">迁移指南</a>
        <a href="Versioning.html">版本规则</a>
'''


def ensure_nav(path: Path) -> None:
    text = path.read_text()
    if "Changelog.html" in text:
        return
    text = text.replace(
        '        <a href="symbols.html">类型与能力索引</a>\n',
        '        <a href="symbols.html">类型与能力索引</a>\n' + NAV,
        1,
    )
    path.write_text(text)


def write_guide_page(name: str, title: str, md_path: Path) -> None:
    body = html.escape(md_path.read_text())
    tpl = (API / "README.html").read_text()
    tpl = re.sub(r"<title>.*?</title>", f"<title>{title} · TACT</title>", tpl, count=1)
    tpl = re.sub(r"<h1>.*?</h1>", f"<h1>{title}</h1>", tpl, count=1)
    tpl = re.sub(
        r"<article>.*?</article>",
        "<article><pre>" + body + "</pre></article>",
        tpl,
        count=1,
        flags=re.S,
    )
    (API / name).write_text(tpl)


def patch_search() -> None:
    index = API / "search-index.js"
    text = index.read_text()
    header, data = text.split("const sections = ", 1)
    sections = json.loads(data.strip().rstrip(";"))
    sections = [row for row in sections if not row[0].startswith(("Tutorial", "Diagnostics.html"))]
    for page in sorted(API.glob("Tutorial*.html")):
        markup = page.read_text()
        title = re.search(r"<h1>(.*?)</h1>", markup).group(1)
        article = re.search(r"<article>(.*?)</article>", markup, re.S).group(1)
        article = CODE_RE.sub("", article)
        plain = html.unescape(re.sub(r"<[^>]+>", " ", article))
        sections.append([page.name, title, " ".join(plain.split())])
    for item in json.loads((ROOT / "tact/tools/diag_catalog.json").read_text()):
        code = item["code"]
        sections.append(["Diagnostics.html#" + code, code + " " + item["title"], item["hint"]])
    text = header + "const sections = " + json.dumps(sections, ensure_ascii=False, indent=2) + ";\n"
    text = text.replace("35 节中文教程", "37 节中文教程").replace("29–35", "29–37")
    index.write_text(text)


def main() -> None:
    for i, rel in enumerate(LESSONS, 1):
        sync_tutorial(i, rel)
    for html_name in API.glob("*.html"):
        ensure_nav(html_name)
    write_guide_page("Changelog.html", "版本日志", ROOT / "CHANGELOG.md")
    write_guide_page("Migration.html", "迁移指南", ROOT / "docs" / "Migration.md")
    write_guide_page("Versioning.html", "版本规则", ROOT / "docs" / "Versioning.md")
    for html_name in ("Changelog.html", "Migration.html", "Versioning.html"):
        ensure_nav(API / html_name)
    patch_search()
    print("synced", len(LESSONS), "tutorials")


if __name__ == "__main__":
    main()
