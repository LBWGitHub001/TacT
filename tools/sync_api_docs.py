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

LESSONS: list[str] = []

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
    sections = [
        row
        for row in sections
        if not row[0].startswith(
            (
                "Tutorial",
                "Diagnostics.html",
                "learn/",
                "Tutorials.html",
                "README.html",
                "Changelog.html",
                "Guideline.html",
                "Encapsulation.html",
            )
        )
    ]
    for name in ("README.html", "Changelog.html", "Guideline.html", "Encapsulation.html"):
        page = API / name
        if not page.exists():
            continue
        markup = page.read_text()
        title_match = re.search(r"<h1>(.*?)</h1>", markup)
        article_match = re.search(r"<article>(.*?)</article>", markup, re.S)
        if not title_match or not article_match:
            continue
        article = re.sub(r"<pre.*?</pre>", " ", article_match.group(1), flags=re.S)
        plain = html.unescape(re.sub(r"<[^>]+>", " ", article))
        sections.append([name, html.unescape(title_match.group(1)), " ".join(plain.split())])
        for hid, htitle in re.findall(r'<h2 id="([^"]+)">(.*?)</h2>', article_match.group(1)):
            sections.append(
                [
                    f"{name}#{hid}",
                    html.unescape(title_match.group(1)) + " / " + html.unescape(htitle),
                    " ".join(plain.split())[:400],
                ]
            )
    for page in sorted((API / "learn").rglob("*.html")):
        markup = page.read_text()
        title_match = re.search(r"<h1>(.*?)</h1>", markup)
        article_match = re.search(r"<article>(.*?)</article>", markup, re.S)
        if not title_match or not article_match:
            continue
        article = re.sub(
            r'<pre class="example-code".*?</pre>',
            " ",
            article_match.group(1),
            flags=re.S,
        )
        plain = html.unescape(re.sub(r"<[^>]+>", " ", article))
        rel = page.relative_to(API).as_posix()
        sections.append([rel, html.unescape(title_match.group(1)), " ".join(plain.split())])
    for item in json.loads((ROOT / "tact/tools/diag_catalog.json").read_text()):
        code = item["code"]
        sections.append(["Diagnostics.html#" + code, code + " " + item["title"], item["hint"]])
    text = header + "const sections = " + json.dumps(sections, ensure_ascii=False, indent=2) + ";\n"
    text = text.replace("35 节中文教程", "项目教程").replace("37 节中文教程", "项目教程")
    index.write_text(text)


def retarget_nav(path: Path) -> None:
    text = path.read_text()
    updated = (
        text.replace('href="Tutorials.html"', 'href="learn/index.html"')
        .replace(">分级教程<", ">项目教程<")
        .replace(">教程目录<", ">项目教程<")
        .replace("lesson_01_hello", "learn_01_first_run")
        .replace("lesson_02_ports", "learn_02_wiring")
        .replace("lesson_28_auto_aim", "project_01_infantry_aim")
        .replace("lesson_37_delivery", "learn_11_timeout")
        .replace("../../examples/systems/28_auto_aim/", "../../examples/learn/12_replay/")
        .replace("../../examples/advanced/14_outputs/", "../../examples/learn/lab_a_fanout/")
        .replace("../../examples/systems/26_mode_switch/", "../../examples/learn/lab_c_selector/")
        .replace("../../examples/advanced/18_device/", "../../examples/learn/06_device/")
        .replace("../../examples/beginner/02_ports/", "../../examples/learn/02_wiring/")
        .replace(
            '        <a href="learn/index.html">项目教程 2.0</a>\n        <a href="learn/index.html">项目教程</a>\n',
            '        <a href="learn/index.html">项目教程 2.0</a>\n',
        )
    )
    from learn_catalog import BY_ID, OLD_TO_NEW

    def replace_tutorial(match: re.Match[str]) -> str:
        number = match.group(1)
        ids = OLD_TO_NEW.get(number, [])
        for item_id in ids:
            entry = BY_ID.get(item_id)
            if entry and entry.get("path"):
                return entry["path"]
        return "learn/index.html"

    updated = re.sub(r"Tutorial(\d{2})\.html", replace_tutorial, updated)
    if updated != text:
        path.write_text(updated)


def main() -> None:
    from learn_site import generate

    generate()
    for html_name in API.glob("*.html"):
        ensure_nav(html_name)
        retarget_nav(html_name)
    write_guide_page("Changelog.html", "版本日志", ROOT / "CHANGELOG.md")
    write_guide_page("Migration.html", "迁移指南", ROOT / "docs" / "Migration.md")
    write_guide_page("Versioning.html", "版本规则", ROOT / "docs" / "Versioning.md")
    for html_name in ("Changelog.html", "Migration.html", "Versioning.html"):
        ensure_nav(API / html_name)
        retarget_nav(API / html_name)
    patch_search()
    print("synced learn docs")


if __name__ == "__main__":
    main()
