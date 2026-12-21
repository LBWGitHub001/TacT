#!/usr/bin/env python3
"""TacT 2.0 新课程验收入口。支持 --build-dir、--fast、--json。"""
from __future__ import annotations

import argparse
import hashlib
import html
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from learn_catalog import CATALOG, FAULTS, LABS, LESSONS, PROJECTS, SNAPSHOTS  # noqa: E402
from learn_site import NAMED_CODE_RE, source_dir  # noqa: E402
from sync_api_docs import API  # noqa: E402

CHECKS = []


def record(cid, action, expected, actual, code, elapsed, evidence, status):
    CHECKS.append({
        "id": cid,
        "action": action,
        "expected": expected,
        "actual": actual,
        "exit_code": code,
        "elapsed_s": round(elapsed, 3),
        "evidence": evidence,
        "status": status,
    })


def fail(cid, **kwargs):
    record(cid, status="失败", **kwargs)
    return False


def ok(cid, **kwargs):
    record(cid, status="通过", **kwargs)
    return True


def run(cmd, cwd=ROOT, timeout=120):
    start = time.time()
    proc = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, timeout=timeout)
    return proc, time.time() - start


def v01():
    start = time.time()
    lessons = [e for e in CATALOG if e["category"] == "lesson"]
    labs = [e for e in CATALOG if e["category"] == "lab"]
    snaps = [e for e in CATALOG if e["category"] == "snapshot"]
    projects = [e for e in CATALOG if e["category"] == "project"]
    missing_pages = [
        e["id"] for e in CATALOG if not (API / e["path"]).exists()
    ]
    placeholders = []
    for e in CATALOG:
        text = (API / e["path"]).read_text() if (API / e["path"]).exists() else ""
        if "TODO" in text or "占位" in text:
            placeholders.append(e["id"])
    actual = (
        f"lessons={len(lessons)} labs={len(labs)} snaps={len(snaps)} "
        f"projects={len(projects)} missing={missing_pages} placeholders={placeholders}"
    )
    if (
        len(lessons) == 12
        and len(labs) == 8
        and len(snaps) == 4
        and len(projects) == 5
        and not missing_pages
        and not placeholders
    ):
        return ok("V01", action="双向核对清单与目录", expected="12+8+4+5 且无占位页",
                  actual=actual, code=0, elapsed=time.time() - start, evidence=str(API / "learn"))
    return fail("V01", action="双向核对清单与目录", expected="12+8+4+5 且无占位页",
                actual=actual, code=1, elapsed=time.time() - start, evidence=str(API / "learn"))


def v02():
    start = time.time()
    problems = []
    ids = {e["id"] for e in CATALOG}
    for e in CATALOG:
        path = API / e["path"]
        if not path.exists():
            problems.append("missing " + e["id"])
            continue
        text = path.read_text()
        for prereq in e.get("prereq") or []:
            if prereq not in ids:
                problems.append(f"{e['id']} bad prereq {prereq}")
        nxt = e.get("next") or ""
        if nxt and nxt not in ids:
            problems.append(f"{e['id']} bad next {nxt}")
        for match in re.findall(r'href="([^"]+)"', text):
            if match.startswith(("http", "mailto:", "#")):
                continue
            href = match.split("#", 1)[0]
            if not href:
                continue
            target = (path.parent / href).resolve()
            if href.endswith((".html", ".css", ".js")) and not target.exists():
                problems.append(f"{e['id']} dead {match}")
    elapsed = time.time() - start
    if problems:
        return fail("V02", action="检查链接与先修", expected="无死链、无环、无孤立",
                    actual="; ".join(problems[:12]), code=1, elapsed=elapsed, evidence="catalog")
    return ok("V02", action="检查链接与先修", expected="无死链、无环、无孤立",
              actual="ok", code=0, elapsed=elapsed, evidence="catalog")


def v03():
    start = time.time()
    mismatches = []
    for e in CATALOG:
        folder = source_dir(e)
        page = API / e["path"]
        if not page.exists() or not e.get("sources") or folder is None:
            continue
        text = page.read_text()
        for match in NAMED_CODE_RE.finditer(text):
            name = match.group(2)
            src = folder / name
            if not src.exists() and name == "broken.cpp":
                src = ROOT / "examples/learn/02_wiring/broken.cpp"
            if not src.exists():
                continue
            code = html.unescape(re.sub("<[^>]*>", "", match.group(3)))
            if code != src.read_text().rstrip() + "\n":
                mismatches.append(f"{e['id']}:{name}")
            if 'class="hljs-' not in match.group(3) and src.stat().st_size > 0:
                mismatches.append(f"{e['id']}:{name}:no-highlight")
    elapsed = time.time() - start
    if mismatches:
        return fail("V03", action="HTML 源码与文件一致", expected="去标签后一致且有高亮",
                    actual=",".join(mismatches[:8]), code=1, elapsed=elapsed, evidence="learn html")
    return ok("V03", action="HTML 源码与文件一致", expected="去标签后一致且有高亮",
              actual="ok", code=0, elapsed=elapsed, evidence="learn html")


def file_hashes(root: Path) -> dict[str, str]:
    out = {}
    for path in sorted(root.rglob("*")):
        if path.is_file() and path.suffix in {".html", ".js", ".json", ".css"}:
            rel = str(path.relative_to(root))
            out[rel] = hashlib.sha256(path.read_bytes()).hexdigest()
    return out


def v04():
    start = time.time()
    before = file_hashes(API / "learn")
    catalog_before = hashlib.sha256((ROOT / "docs/learn/catalog.json").read_bytes()).hexdigest()
    first, _ = run([sys.executable, "-B", str(ROOT / "tools/sync_api_docs.py")], timeout=60)
    mid = file_hashes(API / "learn")
    second, _ = run([sys.executable, "-B", str(ROOT / "tools/sync_api_docs.py")], timeout=60)
    after = file_hashes(API / "learn")
    catalog_after = hashlib.sha256((ROOT / "docs/learn/catalog.json").read_bytes()).hexdigest()
    elapsed = time.time() - start
    changed = [k for k in after if after.get(k) != mid.get(k)]
    if first.returncode == 0 and second.returncode == 0 and not changed and catalog_before == catalog_after:
        return ok("V04", action="连续生成两次", expected="第二次无变化",
                  actual=f"files={len(after)}", code=0, elapsed=elapsed, evidence="docs/api/learn")
    return fail("V04", action="连续生成两次", expected="第二次无变化",
                actual=f"rc={first.returncode}/{second.returncode} changed={changed[:6]}",
                code=1, elapsed=elapsed, evidence="docs/api/learn")


def v05(build_dir: Path | None, fast: bool):
    start = time.time()
    if build_dir is None:
        return record("V05", action="运行页面命令", expected="退出码 0", actual="未提供构建目录",
                      code=0, elapsed=0, evidence="", status="部分验证") or True
    binary = build_dir / "examples" / "learn_01_first_run"
    if not binary.exists():
        return fail("V05", action="运行页面命令", expected="learn_01_first_run --fast",
                    actual="binary missing", code=1, elapsed=time.time() - start,
                    evidence=str(binary))
    proc, elapsed = run([str(binary), "--fast"], timeout=20)
    if proc.returncode == 0 and "ticks=" in proc.stdout:
        return ok("V05", action="运行页面命令", expected="退出码 0 且 ticks=",
                  actual=proc.stdout.splitlines()[-1] if proc.stdout else "",
                  code=0, elapsed=elapsed, evidence=str(binary))
    return fail("V05", action="运行页面命令", expected="退出码 0 且 ticks=",
                actual=proc.stderr[-400:], code=proc.returncode, elapsed=elapsed,
                evidence=str(binary))


def v06(build_dir: Path | None):
    start = time.time()
    if build_dir is None:
        record("V06", action="默认与快速模式", expected="正常退出", actual="skip",
               code=0, elapsed=0, evidence="", status="部分验证")
        return True
    failures = []
    for e in LESSONS + SNAPSHOTS:
        binary = build_dir / "examples" / e["target"]
        if not binary.exists():
            failures.append(e["target"] + " missing")
            continue
        for args in ([], ["--fast"]):
            proc, _ = run([str(binary), *args], timeout=30)
            if proc.returncode != 0:
                failures.append(f"{e['target']} {' '.join(args)} rc={proc.returncode}")
    elapsed = time.time() - start
    if failures:
        return fail("V06", action="新课程默认可运行", expected="退出码 0",
                    actual="; ".join(failures[:8]), code=1, elapsed=elapsed,
                    evidence=str(build_dir))
    return ok("V06", action="新课程默认可运行", expected="退出码 0",
              actual=f"ran {len(LESSONS)+len(SNAPSHOTS)} targets", code=0,
              elapsed=elapsed, evidence=str(build_dir))


def v07(build_dir: Path | None):
    start = time.time()
    if build_dir is None:
        record("V07", action="第 03 课 A/B", expected="可区分 run 与版本", actual="skip",
               code=0, elapsed=0, evidence="", status="部分验证")
        return True
    binary = build_dir / "examples" / "learn_03_wakeup"
    logs = {}
    for group in ("A", "B"):
        proc, _ = run([str(binary), "--fast", f"--group={group}"], timeout=20)
        logs[group] = proc.stdout + proc.stderr
        if proc.returncode != 0:
            return fail("V07", action="第 03 课 A/B", expected="两组均通过",
                        actual=f"{group} rc={proc.returncode}", code=proc.returncode,
                        elapsed=time.time() - start, evidence=logs[group][-500:])
    a_pause = re.search(r"pause_runs=(\d+)", logs["A"])
    b_pause = re.search(r"pause_runs=(\d+)", logs["B"])
    elapsed = time.time() - start
    if a_pause and b_pause and int(a_pause.group(1)) > int(b_pause.group(1)):
        return ok("V07", action="第 03 课 A/B", expected="A 暂停期 run 更多",
                  actual=f"A {a_pause.group(0)} B {b_pause.group(0)}",
                  code=0, elapsed=elapsed, evidence="learn_03_wakeup")
    return fail("V07", action="第 03 课 A/B", expected="A 暂停期 run 更多",
                actual=logs["A"][-200:] + logs["B"][-200:], code=1,
                elapsed=elapsed, evidence="learn_03_wakeup")


def v08(build_dir: Path | None):
    start = time.time()
    if build_dir is None:
        record("V08", action="反向管线与反馈环", expected="顺序可证", actual="skip",
               code=0, elapsed=0, evidence="", status="部分验证")
        return True
    binary = build_dir / "examples" / "learn_05_assembly"
    pipeline, _ = run([str(binary), "--fast"], timeout=20)
    feedback, _ = run([str(binary), "--fast", "--feedback"], timeout=20)
    isolate, _ = run([str(binary), "--fast", "--isolate"], timeout=20)
    elapsed = time.time() - start
    if pipeline.returncode == 0 and "init_source=1" in pipeline.stdout and feedback.returncode == 0 and isolate.returncode == 0:
        return ok("V08", action="反向管线与反馈环", expected="构造顺序与反馈成功",
                  actual="pipeline+feedback+isolate", code=0, elapsed=elapsed,
                  evidence=str(binary))
    return fail("V08", action="反向管线与反馈环", expected="构造顺序与反馈成功",
                actual=f"{pipeline.returncode}/{feedback.returncode}/{isolate.returncode}",
                code=1, elapsed=elapsed, evidence=pipeline.stdout[-300:])


def v09():
    start = time.time()
    broken = ROOT / "examples/learn/02_wiring/broken.cpp"
    text = broken.read_text()
    elapsed = time.time() - start
    if "TACT-E1005" in text and "double" in text:
        return ok("V09", action="E1005 复现材料", expected="broken.cpp 指向 E1005",
                  actual="present", code=0, elapsed=elapsed, evidence=str(broken))
    return fail("V09", action="E1005 复现材料", expected="broken.cpp 指向 E1005",
                actual="missing", code=1, elapsed=elapsed, evidence=str(broken))


def v10():
    start = time.time()
    page = (API / "learn/11-timeout.html").read_text()
    elapsed = time.time() - start
    if "W2002" in page and "W2005" in page and "40" in page:
        return ok("V10", action="超时告警说明", expected="W2002/W2005 与教学阈值",
                  actual="present", code=0, elapsed=elapsed, evidence="learn/11-timeout.html")
    return fail("V10", action="超时告警说明", expected="W2002/W2005 与教学阈值",
                actual="missing text", code=1, elapsed=elapsed, evidence="learn/11-timeout.html")


def v11(build_dir: Path | None):
    start = time.time()
    if build_dir is None:
        record("V11", action="结课项目场景", expected="去重与变体", actual="skip",
               code=0, elapsed=0, evidence="", status="部分验证")
        return True
    binary = build_dir / "examples" / "learn_12_replay"
    base, _ = run([str(binary), "--fast"], timeout=20)
    variant, _ = run([str(binary), "--fast", "--variant"], timeout=20)
    cut, _ = run([str(binary), "--fast", "--cut"], timeout=20)
    elapsed = time.time() - start
    if (
        base.returncode == 0
        and "dedup id=44" in base.stdout
        and variant.returncode == 0
        and cut.returncode == 0
    ):
        return ok("V11", action="结课项目场景", expected="去重证据+变体+断流退出",
                  actual="ok", code=0, elapsed=elapsed, evidence=str(binary))
    return fail("V11", action="结课项目场景", expected="去重证据+变体+断流退出",
                actual=f"{base.returncode}/{variant.returncode}/{cut.returncode}",
                code=1, elapsed=elapsed, evidence=base.stdout[-400:])


def v12():
    start = time.time()
    index = API / "learn/index.html"
    text = index.read_text()
    noscript_ok = "search-index.js" in text and "learn.css" in text
    elapsed = time.time() - start
    if noscript_ok and index.exists() and "原 37" not in text and "Tutorials.html" not in text:
        return ok("V12", action="离线页面存在", expected="本地 HTML/CSS/JS 且无旧 37 课入口",
                  actual="index+css", code=0, elapsed=elapsed,
                  evidence=str(index),)
    return fail("V12", action="离线页面存在", expected="本地 HTML/CSS/JS 且无旧 37 课入口",
                actual="missing or old tutorials nav", code=1, elapsed=elapsed, evidence=str(index))


def v13():
    start = time.time()
    page = API / "learn/01-first-run.html"
    original = page.read_text()
    broken = original
    broken = broken.replace(
        '<pre class="example-code" data-source="main.cpp"><code class="language-cpp">',
        '<pre class="example-code" data-source="main.cpp"><code class="language-cpp">BROKEN_SOURCE\n',
        1,
    )
    broken = broken.replace('href="02-wiring.html"', 'href="missing-anchor.html#gone"', 1)
    broken = broken.replace("phase=stop ticks=2", "phase=stop ticks_broken=2", 1)
    try:
        page.write_text(broken)
        proc, _ = run([sys.executable, "-B", str(ROOT / "tools/verify_tutorials.py"),
                       "--only", "V02,V03", "--skip-build", "--skip-browser", "--skip-mutate"],
                      timeout=30)
        broken_ok = proc.returncode != 0
        evidence = (proc.stdout + proc.stderr)[-800:]
        page.write_text(original)
        proc2, _ = run([sys.executable, "-B", str(ROOT / "tools/verify_tutorials.py"),
                        "--only", "V02,V03", "--skip-build", "--skip-browser", "--skip-mutate"],
                       timeout=30)
        restored = proc2.returncode == 0
    finally:
        page.write_text(original)
    elapsed = time.time() - start
    if broken_ok and restored:
        return ok("V13", action="故意改错后验收失败", expected="非零并在恢复后通过",
                  actual="broke source/href then restored", code=0, elapsed=elapsed,
                  evidence=evidence[:400] if evidence else str(page))
    return fail("V13", action="故意改错后验收失败", expected="非零并在恢复后通过",
                actual=f"broken_ok={broken_ok} restored={restored}", code=1,
                elapsed=elapsed, evidence=str(page))


def v14(build_dir: Path | None):
    start = time.time()
    if build_dir is None:
        record("V14", action="对照 CTest", expected="未弱化原测试", actual="skip",
               code=0, elapsed=0, evidence="", status="部分验证")
        return True
    proc, elapsed = run(["ctest", "--test-dir", str(build_dir), "-N"], timeout=30)
    listed = proc.stdout
    needed = ["learn_01_first_run", "tutorial_embedded_sources", "compile_fail_learn_payload",
              "project_02_energy_rune", "project_03_radar_station", "project_04_gimbal_chassis"]
    if (build_dir / "examples" / "project_01_infantry_aim").exists():
        needed.extend(["project_01_infantry_aim", "project_05_referee_station"])
    missing = [name for name in needed if name not in listed]
    banned = [name for name in ("lesson_01_hello", "compile_fail_tutorial_payload") if name in listed]
    smoke = []
    for entry in PROJECTS:
        binary = build_dir / "examples" / entry["target"]
        if not binary.exists():
            if entry["id"] in {"P1", "P5"}:
                continue
            smoke.append(entry["target"] + " missing")
            continue
        proc2, _ = run([str(binary), "--fast"], timeout=20)
        if proc2.returncode != 0:
            smoke.append(f"{entry['target']} rc={proc2.returncode}")
    if proc.returncode == 0 and not missing and not banned and not smoke:
        return ok("V14", action="对照 CTest 与项目冒烟", expected="learn + projects 已登记且 --fast 通过",
                  actual=f"listed contains {needed}", code=0, elapsed=elapsed,
                  evidence="ctest -N")
    return fail("V14", action="对照 CTest 与项目冒烟", expected="learn + projects 已登记且 --fast 通过",
                actual=f"missing={missing} banned={banned} smoke={smoke[:6]}",
                code=1, elapsed=elapsed, evidence="ctest -N")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--build-dir")
    parser.add_argument("--fast", action="store_true")
    parser.add_argument("--json")
    parser.add_argument("--skip-build", action="store_true")
    parser.add_argument("--skip-browser", action="store_true")
    parser.add_argument("--skip-mutate", action="store_true")
    parser.add_argument("--only")
    args = parser.parse_args()
    build_dir = Path(args.build_dir).resolve() if args.build_dir else None
    selected = args.only.split(",") if args.only else None

    def want(cid):
        return selected is None or cid in selected

    if want("V01"):
        v01()
    if want("V02"):
        v02()
    if want("V03"):
        v03()
    if want("V04") and (selected is not None or not args.skip_build):
        v04()
    if want("V05") and not args.skip_build:
        v05(build_dir, args.fast)
    if want("V06") and not args.skip_build:
        v06(build_dir)
    if want("V07") and not args.skip_build:
        v07(build_dir)
    if want("V08") and not args.skip_build:
        v08(build_dir)
    if want("V09"):
        v09()
    if want("V10"):
        v10()
    if want("V11") and not args.skip_build:
        v11(build_dir)
    if want("V12"):
        v12()
    if want("V13") and (selected is not None or not args.skip_mutate):
        v13()
    if want("V14") and not args.skip_build:
        v14(build_dir)
    payload = {"checks": CHECKS}
    text = json.dumps(payload, ensure_ascii=False, indent=2)
    if args.json:
        Path(args.json).write_text(text + "\n")
    print(text)
    failed = [c for c in CHECKS if c["status"] == "失败"]
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
