"""生成 docs/api/learn 静态页，并按 data-source 注入源码。"""
from __future__ import annotations

import html
import json
import re
from pathlib import Path

from learn_catalog import BY_ID, CATALOG, FAULTS, LABS, LESSONS, OLD_TO_NEW, PROJECTS, SNAPSHOTS
from sync_api_docs import highlight

ROOT = Path(__file__).resolve().parents[1]
API = ROOT / "docs" / "api"
EX = ROOT / "examples" / "learn"
CATALOG_JSON = ROOT / "docs" / "learn" / "catalog.json"

NAMED_CODE_RE = re.compile(
    r'(<pre class="example-code" data-source="([^"]+)"><code class="language-cpp">)(.*?)(</code></pre>)',
    re.S,
)

NAV_CORE = [
    ("index.html", "TACT 文档"),
    ("learn/index.html", "项目教程 2.0"),
    ("README.html", "快速开始"),
    ("Guideline.html", "系统设计手册"),
    ("Diagnostics.html", "诊断与错误码"),
    ("components.html", "组件与装配"),
    ("Changelog.html", "版本日志"),
    ("Migration.html", "迁移指南"),
]


def prefix_for(path: str) -> str:
    return "../" * path.count("/")


def href(prefix: str, target: str) -> str:
    if target.startswith(("http", "#")):
        return target
    return prefix + target


def source_dir(entry: dict) -> Path | None:
    target = entry.get("target") or ""
    if target.startswith("learn_"):
        return EX / target[len("learn_") :]
    if target.startswith("project_"):
        return ROOT / "examples" / "projects" / target[len("project_") :]
    if entry["id"] == "F-e1005":
        return EX / "02_wiring"
    return None


def code_block(name: str) -> str:
    return (
        f'<div class="code-block" data-file="{html.escape(name)}">'
        f'<div class="code-toolbar"><span>{html.escape(name)}</span>'
        f'<button type="button" class="copy-btn" data-copy>复制源码</button></div>'
        f'<pre class="example-code" data-source="{html.escape(name)}">'
        f'<code class="language-cpp"></code></pre>'
        f'<noscript><p>禁用脚本时请从下方文本框手动复制。</p>'
        f'<textarea class="copy-fallback" readonly></textarea></noscript></div>'
    )


def commands(target: str, extra: str = "--fast") -> str:
    return (
        "<pre><code>cmake -S . -B build-learn "
        "-DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF "
        "-DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF\n"
        f"cmake --build build-learn --target {target}\n"
        f"./build-learn/examples/{target} {extra}</code></pre>"
    )


def svg_box(title: str, rows: list[str]) -> str:
    lines = "".join(
        f'<text x="16" y="{36 + 20 * i}" font-size="13">{html.escape(row)}</text>'
        for i, row in enumerate(rows)
    )
    height = 40 + 20 * len(rows)
    return (
        f'<svg viewBox="0 0 520 {height}" width="100%" role="img" '
        f'aria-label="{html.escape(title)}">'
        f'<rect x="1" y="1" width="518" height="{height - 2}" fill="#f6f8fa" '
        f'stroke="#dfe4e9"/>'
        f'<text x="16" y="20" font-size="14" font-weight="700">{html.escape(title)}</text>'
        f"{lines}</svg>"
    )


def timeline(events: list[tuple[str, str]]) -> str:
    items = "".join(
        f'<li class="event-{html.escape(kind)}"><strong>{html.escape(kind)}</strong> '
        f"{html.escape(text)}</li>"
        for kind, text in events
    )
    return (
        '<div class="timeline-controls" hidden>'
        '<button type="button" data-prev>上一事件</button>'
        '<button type="button" data-next>下一事件</button>'
        '<button type="button" data-reset>重置</button></div>'
        f'<ol class="timeline" data-timeline>{items}</ol>'
        "<p class=\"svg-caption\">上表是示意时间线。实测事件以程序日志中的 phase / role 为准。</p>"
    )


def quizzes(pairs: list[tuple[str, str]]) -> str:
    blocks = []
    for question, answer in pairs:
        blocks.append(
            f"<details class=\"answer\"><summary>{question}</summary><p>{answer}</p></details>"
        )
    return "".join(blocks)


def lesson_html(entry: dict, body: dict) -> str:
    src = "".join(code_block(name) for name in entry.get("sources") or [])
    extra = body.get("run_extra", entry.get("run") or "--fast")
    return f"""
<p class="intro">{body.get("intro", "")}</p>
<div class="meta">
  <span>先修 {body.get("prereq_text", "无")}</span>
  <span>约 {body.get("time", "15")} 分钟</span>
  <span>成功标志：{body.get("success", "")}</span>
</div>
<div class="callout success-flag"><strong>第一条命令</strong>
{commands(entry["target"], extra)}
</div>
<h2 id="why">为什么学</h2>
<p>{body.get("why", "")}</p>
<h2 id="run">运行什么</h2>
<p>{body.get("run_text", "在仓库根目录构建并运行。")}</p>
{commands(entry["target"], extra)}
<p>下面是确定项与调度相关变化的区别。线程 ID 和精确拍数会随机器变化。</p>
<pre><code>{html.escape(body.get("output", ""))}</code></pre>
<h2 id="trace">跟踪一帧</h2>
{svg_box("结构：所有权与通信", body.get("structure", []))}
<p class="svg-caption">箭头表示端口或依赖，不是全局执行顺序。</p>
{timeline(body.get("timeline", []))}
<ol>{"".join(f"<li>{item}</li>" for item in body.get("trace", []))}</ol>
<h2 id="change">本课关键变化</h2>
<p>{body.get("change", "")}</p>
<h2 id="code">完整源码</h2>
{src}
<h2 id="lab">对照实验</h2>
<div class="predict"><p><strong>先预测。</strong> {body.get("predict", "")}</p></div>
<p>{body.get("experiment", "")}</p>
<div class="fault-box"><p><strong>可恢复故障。</strong> {body.get("fault", "")}</p></div>
<h2 id="quiz">自测</h2>
{quizzes(body.get("quiz", []))}
<p><button type="button" data-mark-done="{entry["id"]}">标记本课完成</button></p>
"""


PAGE_BODIES = {}


def _fill_bodies() -> None:
    PAGE_BODIES["L01"] = {
        "intro": "从一个周期心跳认识 init、spin 和停机。",
        "prereq_text": "C++20 与 CMake",
        "time": "12",
        "success": "改变停止条件后仍能看到计数并以 0 退出",
        "why": "如果分不清谁在调用 run，后面所有线程图都会画错。main 只负责装配和进入 spin。",
        "output": "phase=main before_init ticks=0\nphase=init component=Heartbeat\nphase=run ticks=1 thread=...\nphase=stop ticks=2\nphase=main after_spin ticks=2",
        "structure": ["Application 持有 Heartbeat", "Heartbeat 使用 Timer<1000>", "没有端口"],
        "timeline": [
            ("wait", "Heartbeat 线程等待 Timer"),
            ("wake", "Timer 到期，框架调用 Heartbeat::run"),
            ("stop", "ticks 到达 limit 后 request_stop，spin 返回"),
        ],
        "trace": [
            "构造 Application 时自动构造 Heartbeat，ticks 仍是 0。",
            "init 只做一次性准备，不会增加 ticks。",
            "spin 给模块开线程；run 由触发器调用，不是 main 循环。",
        ],
        "change": "相对“写一个 while(true)”的差别是：停止条件写在模块里，框架负责回收线程。",
        "predict": "如果只调用 init 不调用 spin，ticks 会是多少？",
        "experiment": "加上 --limit=3 或把 Timer 周期改成 500，比较完成拍数和用时。--fast 只缩短拍数，不改周期。",
        "fault": "若在 init 前调用 spin_once，会得到必须先 Application::init() 的异常。见第 33 课与故障页「启动失败」。",
        "quiz": [
            ("谁调用 Heartbeat::run？", "模块自己的框架线程在 Timer 唤醒后调用 run。main 不会在循环里调用它。"),
            ("怎样证明程序正常退出？", "看到 phase=stop，进程退出码为 0，且 after_spin 的 ticks 等于 limit。"),
        ],
    }
    PAGE_BODIES["L02"] = {
        "intro": "故意把 Receiver 写在 Source 前面，观察同名端口如何自动接线。",
        "prereq_text": "第 01 课",
        "success": "结构导出显示 Source 在先；E1005 修复后 sample=7 通过",
        "why": "新成员常以为声明顺序就是构造顺序。第一次接线就应该看到真实编译诊断。",
        "output": "construct Source order=1\nconstruct Receiver order=2\nstructure=Source-before-Receiver\nsample=7",
        "structure": ["Receiver 声明在前", "Source 因 RawSample 上游被先构造", "OutPort/InPort 同名配对"],
        "timeline": [
            ("construct", "先构造 Source，再构造 Receiver"),
            ("wake", "Source 的 Timer 发布 7"),
            ("wake", "Receiver 的 Listen 被唤醒并打印 sample=7"),
        ],
        "trace": [
            "Application<Receiver, Source> 仍按数据流先构造 Source。",
            "struct_for_view() 的 children 顺序与构造顺序一致。",
            "把接收端改成 double 会在编译期得到 TACT-E1005。",
        ],
        "change": "本课第一次使用 InPort/OutPort/Listen。接线按 Topic 名字，不手写 connect。",
        "predict": "若把 Application 写成 <Receiver, Source>，第一个被构造的是谁？",
        "experiment": "运行后检查 JSON 里 Source 是否出现在 Receiver 之前。再编译 broken.cpp 看 E1005。",
        "fault": "载荷类型不一致是编译失败，不是运行期。把 double 改回 int 后默认目标可通过。",
        "quiz": [
            ("没写 connect，消息怎么到？", "同一 Topic 恰好一对 InPort/OutPort，框架在编译期配对。"),
            ("E1005 的第一条证据是什么？", "编译器 static_assert 文本中的 [TACT-E1005]，而不是“编译失败”四个字。"),
        ],
    }
    PAGE_BODIES["L03"] = {
        "intro": "同一生产者，对比 Timer 接收和 Listen 接收。",
        "prereq_text": "第 02 课",
        "time": "20",
        "success": "A 组暂停期仍运行且不同版本不增加；B 组等待后能恢复",
        "run_extra": "--fast --group=A",
        "why": "02 和 04 看起来都在收数字，但唤醒条件完全不同。暂停相机会把差别变成可观察的日志。",
        "output": "group=A role=camera phase=publish id=1\ngroup=A role=camera phase=pause\ngroup=A role=detector run=... last=1 distinct=1\ngroup=A role=camera phase=resume\ngroup=A published=2 detector_runs=... distinct=2 pause_runs=>0 pause_distinct=0",
        "structure": ["Camera Timer<200> 发布 RawFrame", "A: Detector Timer<50> 读最新值", "B: Detector Listen 等待输入", "Watchdog Timer<50> 负责停机"],
        "timeline": [
            ("publish", "生产者发出帧 1"),
            ("wait", "A 组继续按 50 ms 醒来；B 组处理完后等待"),
            ("pause", "生产者停发约 1 秒，排除在途事件后再统计"),
            ("resume", "双方都能读到新帧"),
        ],
        "trace": [
            "两组共享生产节奏、载荷和 Watchdog 停止条件。唯一变量是接收触发器。",
            "A 组 pause_runs>0 且 pause_distinct 接近 0：执行不等于消费新版本。",
            "B 组处理完已有事件后保持等待，恢复后 distinct 再增加。",
            "若开启 TACT_RUNTIME_STATS，日志中的 framework_consume 才是框架版本统计。业务编号 last/distinct 有局限，不能冒称框架版本。",
        ],
        "change": "不要用固定次数做跨机器断言。看暂停窗口内 run 与 distinct 的相对关系。",
        "predict": "暂停期间 A 组的 run 次数会不会继续增加？B 组呢？",
        "experiment": "先运行 --group=A，再运行 --group=B。比较 pause_runs 与 pause_distinct。--fast 仍包含一次发布、完整暂停和恢复。",
        "fault": "若程序卡死，通常是用最后一帧当停止条件。本课用 Watchdog，避免最后一帧未到导致无法退出。",
        "quiz": [
            ("执行次数和不同版本消费有什么差别？", "Timer 接收端会反复 run 并读到同一帧；Listen 在没有新 generation 时不会被唤醒。"),
            ("断流时如何继续输出健康状态？", "检测仍用 Listen；另加独立 Timer 监视器读取线程安全的最后进度。运行 --health 查看参考实现。"),
        ],
    }
    PAGE_BODIES["L04"] = {
        "intro": "把同一计算分别放进 Module 和 Process，比较线程与等待点。",
        "prereq_text": "第 03 课 / 快照 1",
        "success": "两种设计输出相同 offset=7，并能指出多出来的等待点",
        "why": "多一个处理步骤不等于多一条线程。同步 Process 在所属模块的 run 里直接调用。",
        "output": "mode=module offset=7 received=2\nmode=process offset=7 received=2",
        "structure": ["Module 方案：Source / Calibrator / Sink 三条模块线程", "Process 方案：Replay 与 Detector+Process，Calibrator 不再占线程"],
        "timeline": [
            ("wake", "Source/Replay 发布帧 42"),
            ("sync", "Process 方案在同一 Detector 线程内计算 offset"),
            ("cover", "模块之间的普通端口仍可能覆盖"),
        ],
        "trace": ["运行默认模式，再加 --process。", "对比日志中的 thread= 是否相同。"],
        "change": "Process 没有自己的框架线程，也不能声明与 Module 平级。",
        "predict": "若把校准做成第三个 Module，会多出哪个等待点？",
        "experiment": "只改 --process，保持输入像素 327。",
        "fault": "若 Sink 收不到，检查 Listen 的 Topic 是否与上游 OutPort 一致。",
        "quiz": [
            ("为什么输出一致仍可能架构不同？", "业务公式相同，但等待、覆盖和停机边界不同。"),
            ("何时值得新增 Module？", "当该步骤需要独立等待条件或独立节奏时。"),
        ],
    }
    PAGE_BODIES["L05"] = {
        "intro": "反向声明三级流水线，观察 Depends、缺失依赖和实例隔离。",
        "prereq_text": "第 04 课",
        "success": "init_source=1，隔离实例输出不同，反馈环可以运行",
        "why": "构造顺序、初始化顺序和线程执行顺序是三件不同的事。",
        "output": "init Source order=1\ninit Mid order=2\ninit Sink order=3\ncalibrated=5",
        "structure": ["声明顺序 Sink, Mid, Source", "Depends<Source> 强制 Mid 在 Source 之后", "端口上游优先于声明顺序"],
        "timeline": [
            ("construct", "Source → Mid → Sink"),
            ("init", "同一顺序调用 init"),
            ("run", "各模块按自己的触发器运行，不能从构造顺序推断"),
        ],
        "trace": ["查看 struct_for_view JSON。", "再运行 --isolate 与 --feedback。"],
        "change": "数据反馈环不等于 Depends 循环。后者会拒绝编译。",
        "predict": "把 Mid 的 Depends 删掉会在什么阶段失败？",
        "experiment": "编译 examples/learn/05_assembly/broken.cpp，应看到缺少 Depends。",
        "fault": "从构造函数里 getComponent 会失败，因为依赖在全部 Slot 构造完后才绑定。",
        "quiz": [
            ("为什么 Sink 声明在最前仍最后初始化？", "它依赖校准样本，属于下游。"),
            ("两个 Application 实例为何互不影响？", "PortBank 和组件状态按实例隔离。"),
        ],
    }
    PAGE_BODIES["L06"] = {
        "intro": "Timer 驱动模拟回放，Device 发布帧，Detector 被唤醒。",
        "prereq_text": "第 05 课",
        "success": "一条带帧号和线程标识的时间线，能指出谁调用设备回调",
        "why": "Device 自己没有框架线程。回调跑在调用 replay 的那条线程上。",
        "output": "role=replay id=42 thread=...\nrole=device_callback id=42 thread=...\nrole=detector id=42 thread=...",
        "structure": ["Replay Timer 线程调用 Camera.replay", "Camera 是 Device，不 spin", "Detector Listen RawFrame"],
        "timeline": [
            ("wake", "Replay 线程到期"),
            ("callback", "同一线程进入 Camera::replay 并 send"),
            ("wake", "Detector 线程被 Listen 唤醒"),
        ],
        "trace": ["比较 replay 与 device_callback 的 thread 是否相同。"],
        "change": "取得组件引用不会自动解决并发安全。谁写、谁读、对象寿命都要写明。",
        "predict": "Device 的 send 发生在哪条线程？",
        "experiment": "把 Replay 周期改短，观察 Detector 是否跟得上。",
        "fault": "若 Detector 无输出，先确认 Listen 名字与 OutPort 一致，再看 Replay 是否真正调用了 replay。",
        "quiz": [
            ("Application::spin 会不会给 Device 开线程？", "不会。Device 被跳过。"),
            ("SDK 回调如果来自外部线程意味着什么？", "下游仍可能在 Detector 线程消费，跨线程只通过端口。"),
        ],
    }
    PAGE_BODIES["L07"] = {
        "intro": "同一编号重复输入时，处理端只产生一次新结果。",
        "prereq_text": "快照 2",
        "success": "produced=3 且出现 dedup id=44",
        "why": "末端少一条日志不能证明去重发生在处理端。要把去重证据打在 Detector。",
        "output": "result id=42 produced=1\nresult id=43 produced=2\nresult id=44 produced=3\ndedup id=44 produced=3",
        "structure": ["先用成员 last_member", "再用 LocalBus ProcessedFrame 让同步过程共享"],
        "timeline": [
            ("publish", "42、43、44"),
            ("dedup", "第二次 44 在 Detector 被丢弃"),
        ],
        "trace": ["默认用成员状态。加 --bus 改用 LocalBus。"],
        "change": "只有同步过程需要共享同一槽时才引入 LocalBus。",
        "predict": "重复 44 时 UART 少一条记录，是否足以证明 Detector 去重？",
        "experiment": "对照 produced 与 duplicates，不要只看下游条数。",
        "fault": "若 duplicates=0，检查停止条件是否在第四拍之前就退出。",
        "quiz": [
            ("何时不必用总线？", "状态只被一个模块的 run 使用时，成员变量就够。"),
            ("take 能证明去重吗？", "不能。take 只表示接收确认。"),
        ],
    }
    PAGE_BODIES["L08"] = {
        "intro": "对比 Initial、已绑定空槽和未绑定句柄。",
        "prereq_text": "第 07 课",
        "success": "初值可读取；空槽可恢复；未绑定报 E4009 而不是 E4007",
        "why": "“还没有数据”和“句柄根本没绑上”修复方式不同。E4007 目前没有独立检测，不能拿来讲空槽。",
        "output": "initial=8 missing=0\nmissing=1 recovered=15\nunbound=...TACT-E4009...",
        "structure": ["Home 在 init 写入 GimbalYaw", "Aim 只读；未 InitBus 则未绑定"],
        "timeline": [
            ("init", "Initial 写入安全初值"),
            ("empty", "无 Home 时 latest() 为空"),
            ("write", "写入后恢复"),
        ],
        "trace": ["默认 --fast 走 Initial。", "--empty 复现空槽。", "--unbound 复现 E4009。"],
        "change": "空槽 latest() 为空；value() 对空槽抛普通异常。未绑定才是 E4009。",
        "predict": "不写 InitBus 就调用 value()，会看到哪个编号？",
        "experiment": "三种模式各跑一次，记录第一条证据。",
        "fault": "不要把缺 Initial 说成 E4007。覆盖矩阵写明该编号尚无独立检测。",
        "quiz": [
            ("已绑定空槽如何恢复？", "补上合法写入后再读 latest()。"),
            ("为什么不讲 E4007？", "它还不是现有实现能力。"),
        ],
    }
    PAGE_BODIES["L09"] = {
        "intro": "写入时间键 10、20，分别处理帧 10、11。",
        "prereq_text": "第 08 课",
        "success": "帧 10 命中 yaw=12，帧 11 无效，不用样本 20",
        "why": "最新姿态不一定适合这张图。at(t) 默认精确匹配。",
        "output": "frame=10 yaw=12 misses=0\nframe=11 yaw=invalid misses=1",
        "structure": ["Camera 写 GlobalWrite", "Fusion at(Timestamp{frame.id})", "键 20 是未来样本"],
        "timeline": [
            ("write", "先写 10→12 与 20→20"),
            ("hit", "帧 10 精确命中 12"),
            ("miss", "帧 11 没有键，不能借用 20"),
        ],
        "trace": ["不要用 latest() 代替 at(frame.id)。"],
        "change": "时间键来自采集时刻，不是“当前墙上时钟”。",
        "predict": "帧 11 能否使用姿态 20？",
        "experiment": "把 at(11) 改成 latest()，观察错误结果，再改回来。",
        "fault": "若两帧都命中，说明用了 latest 或写错了键。",
        "quiz": [
            ("为什么 20 不能用于 11？", "那是未来样本，精确匹配要求键相等。"),
            ("缺失时输出什么？", "无效标志，而不是沿用上一帧。"),
        ],
    }
    PAGE_BODIES["L10"] = {
        "intro": "比较预览允许覆盖和控制指令要求确认。",
        "prereq_text": "快照 3",
        "success": "预览出现 skipped>0；指令模式 confirmed 与 limit 相等",
        "why": "预览要最新帧，控制要每条指令被确认接收。两种交付不能混用同一套假设。",
        "output": "preview latest=... skipped=...\nconfirmed=4",
        "structure": ["普通 OutPort/InPort 覆盖", "deliver/take 等待确认"],
        "timeline": [
            ("cover", "快生产者覆盖未读版本"),
            ("wait", "deliver 阻塞直到 take"),
        ],
        "trace": ["默认预览。--command 切换可靠交付。"],
        "change": "take 表示接收确认，不能证明电机已经执行完毕。",
        "predict": "预览路径的 reads 会不会等于 published？",
        "experiment": "比较 skipped 与 confirmed。需要统计时单独开启 TACT_RUNTIME_STATS 看 W2004。",
        "fault": "把预览改成 deliver 会让显示卡住。这是业务取舍，不是框架缺陷。",
        "quiz": [
            ("何时需要回复？", "当丢失一条输入会破坏安全或状态机时。"),
            ("跳过量说明什么？", "消费者跟不上，中间版本被覆盖。"),
        ],
    }
    PAGE_BODIES["L11"] = {
        "intro": "正常和慢路径分别复测执行时间与可靠交付。",
        "prereq_text": "第 10 课",
        "success": "慢 run 出现 W2002，慢 take 出现 W2005，恢复后消失",
        "why": "超时可能慢在计算，也可能慢在等待确认。编号不同，修法不同。",
        "output": "processed=4\n[TACT-W2002] ...\nconfirmed=4\n[TACT-W2005] ...",
        "structure": ["run_budget 观察 Detector::run", "delivery_budget 观察 deliver 等待 take"],
        "timeline": [
            ("slow-run", "连续三次超过 run_budget → W2002"),
            ("slow-take", "deliver 等待超时 → W2005"),
        ],
        "trace": ["默认正常路径不应出现告警。", "--slow 打 W2002。", "--delivery --slow 打 W2005。"],
        "change": "预算数值是教学参数 40 ms，不是现场性能结论。保持阈值不变，去掉 --slow 后告警应消失。",
        "predict": "只把消费者改慢，会先看到哪一个编号？",
        "experiment": "不要靠关闭诊断来“消除”告警。记录开关 TACT_DIAGNOSTICS=DEBUG。",
        "fault": "W2004 需要 TACT_RUNTIME_STATS=ON，本课不靠禁用统计来宣称通过。",
        "quiz": [
            ("W2002 和 W2005 差在哪？", "前者是 run 本身超时，后者是可靠交付在等 take。"),
            ("如何证明恢复？", "同一阈值下不加速路径，日志不再出现对应编号。"),
        ],
    }
    PAGE_BODIES["L12"] = {
        "intro": "给定输入、验收程序和变化数据，独立完成处理链。",
        "prereq_text": "第 11 课",
        "time": "35",
        "success": "42 有效修正 10；43/44 无效；重复 44 在处理端去重",
        "why": "这是首页那个问题的完整答案：有效一条、无效两条，最后一次 44 停在 Detector。",
        "output": "id=42 correction=10 valid=1\nid=43 correction=0 valid=0\nid=44 ... invalid=2\ndedup id=44 processed=4",
        "structure": ["Home 初值", "Camera Device 写姿态并发布帧", "Detector + Solver/Aimer", "UartSink 统计", "Replay Timer"],
        "timeline": [
            ("42", "可见 + 姿态 3 → 327-320+3=10"),
            ("43", "可见但缺姿态 → 无效，不套用 42"),
            ("44", "不可见即使有姿态 5 → 无效"),
            ("44'", "处理端 dedup，不新增结果"),
        ],
        "trace": ["先读 exercise.hpp 的任务，再对照 application.hpp。", "加 --variant 换一组帧号。", "--cut 验证输入中断仍退出。"],
        "change": "去重证据必须来自 Detector 的 dedup 日志，不能只看 UART 少一条。",
        "predict": "再送一次 44，produced 会不会变成 4？",
        "experiment": "--load 统计 published/processed/received。未完成的练习文件不加入默认构建。",
        "fault": "误用无效帧或无法退出时必须先修复。评分建议 80 分为试行线，与真人试学分开记录。",
        "quiz": [
            ("最后一次 44 去了哪里？", "Detector 见到 id<=last 后打印 dedup 并 return，不再 send。"),
            ("为什么 43 不能用 42 的姿态？", "姿态按帧号精确查询，缺失就是无效。"),
        ],
    }


_fill_bodies()


def snapshot_body(entry: dict, text: str) -> str:
    return f"""
<p class="intro">{text}</p>
<p>本快照可从干净构建目录启动，不必先完成上一章或复制源文件。</p>
{commands(entry["target"])}
{"".join(code_block(name) for name in entry.get("sources") or [])}
"""


def lab_body(entry: dict, text: str, extra: str = "--fast") -> str:
    return f"""
<p class="intro">{text}</p>
<div class="meta"><span>先修 {", ".join(entry.get("prereq") or ["无"])}</span></div>
{commands(entry["target"], extra)}
{"".join(code_block(name) for name in entry.get("sources") or [])}
"""


def project_body(entry: dict, domain: str, contrast: str) -> str:
    extra = entry.get("run") or "--fast"
    flags = "、".join(f"<code>{html.escape(flag)}</code>" for flag in entry.get("flags") or [])
    return f"""
<p class="intro">{html.escape(domain)} 这是系统示例，不是主课续篇。</p>
<p>{contrast}</p>
<div class="meta"><span>目标 {html.escape(entry.get("target") or "")}</span>
<span>场景 {flags or "默认"}</span></div>
{commands(entry["target"], extra)}
{"".join(code_block(name) for name in entry.get("sources") or [])}
"""


def fault_body(title: str, stage: str, evidence: str, steps: str, recover: str, counter: str) -> str:
    return f"""
<p class="intro">{html.escape(title)}</p>
<table>
<tr><th>现象</th><td>{html.escape(title)}</td></tr>
<tr><th>阶段</th><td>{html.escape(stage)}</td></tr>
<tr><th>第一条有效证据</th><td>{html.escape(evidence)}</td></tr>
<tr><th>排查顺序</th><td>{html.escape(steps)}</td></tr>
<tr><th>恢复</th><td>{html.escape(recover)}</td></tr>
<tr><th>相邻合法反例</th><td>{html.escape(counter)}</td></tr>
</table>
"""


def home_article() -> str:
    lesson_cards = "".join(
        f'<a class="card" data-progress-id="{e["id"]}" href="{Path(e["path"]).name}">'
        f'<strong>{html.escape(e["title"])}</strong><span>{e["id"]}</span></a>'
        for e in LESSONS
    )
    snap_cards = "".join(
        f'<a class="card" href="{e["path"].split("/", 1)[1]}">'
        f'<strong>{html.escape(e["title"])}</strong></a>'
        for e in SNAPSHOTS
    )
    return f"""
<p class="intro">主线是搭建一套可回放的视觉处理系统。</p>
<div class="callout"><p>相机回放了 42、43、44、44 四次。为什么处理端只生成一条有效结果、两条无效结果？最后一次 44 去了哪里？</p></div>
<div class="gates">
  <a class="card" href="01-first-run.html"><strong>第一次运行</strong><span>从心跳认识 init 与 spin。</span></a>
  <a class="card" href="#continue"><strong>继续项目</strong><span>四个阶段快照。</span></a>
  <a class="card" href="projects/01-infantry.html"><strong>系统示例</strong><span>五个不同领域的完整项目。</span></a>
  <a class="card" href="faults/index.html"><strong>按现象排错</strong><span>编译失败、无输出、超时。</span></a>
  <a class="card" href="../index.html#api"><strong>查 API</strong><span>签名与重载在参考页。</span></a>
</div>
<h2 id="start">零硬件快速路线</h2>
<p>只需 C++20 与 CMake。不要真实相机、GPU 或 YAML。</p>
{commands("learn_01_first_run")}
<p>成功标志：看到 <code>ticks=</code> 并以 0 退出。</p>
<h2 id="jump">已有项目的读者</h2>
<p>可跳到 <a href="02-wiring.html">02 连线</a>、<a href="04-threads.html">04 线程</a>、<a href="05-assembly.html">05 装配</a>、<a href="06-device.html">06 设备</a>、<a href="09-sync.html">09 同步</a>，以及实验 <a href="labs/b-params.html">B</a>、<a href="labs/e-signal.html">E</a>。</p>
<h2 id="continue">四个阶段</h2>
<div class="cards">{snap_cards}</div>
<button type="button" data-reset-progress>重置本机进度</button>
<h2 id="lessons">12 节主课</h2>
<div class="cards">{lesson_cards}</div>
<h2 id="labs">选修实验</h2>
<div class="cards">
{"".join('<a class="card" href="%s"><strong>%s</strong></a>' % (e["path"].split("/",1)[1], html.escape(e["title"])) for e in LABS)}
</div>
<h2 id="projects">系统示例</h2>
<p>这不是第 13–17 课。五个项目覆盖不同比赛领域，体量大于单课，用来看完整装配。</p>
<div class="cards">
{"".join('<a class="card" href="%s"><strong>%s</strong><span>%s</span></a>' % (e["path"].split("/",1)[1], html.escape(e["title"]), e["id"]) for e in PROJECTS)}
</div>
"""


def toc_from(article: str) -> str:
    found = re.findall(r'<h2 id="([^"]+)">(.*?)</h2>', article)
    if not found:
        return '<a class="h2" href="#why">本页</a>'
    return "".join(f'<a class="h2" href="#{i}">{t}</a>' for i, t in found)


def route_nav(prefix: str, current: str) -> str:
    chunks = ['<h4>项目路线</h4>']
    for group, items in (
        ("主课", LESSONS),
        ("快照", SNAPSHOTS),
        ("实验", LABS),
        ("系统示例", PROJECTS),
        ("排错", FAULTS[:4] + [BY_ID["faults"], BY_ID["mapping"]]),
    ):
        chunks.append(f"<h4>{group}</h4>")
        for e in items:
            cur = ' aria-current="page"' if e["path"] == current else ""
            rel = Path(e["path"]).name if Path(current).parent == Path(e["path"]).parent else href(prefix, e["path"])
            if Path(current).parent != Path(e["path"]).parent:
                rel = href(prefix, e["path"])
            else:
                rel = Path(e["path"]).name
            chunks.append(f'<a href="{rel}"{cur}>{html.escape(e["title"])}</a>')
    return "\n".join(chunks)


def render_shell(path: str, title: str, article: str, next_id: str = "") -> str:
    prefix = prefix_for(path)
    next_link = ""
    if next_id and next_id in BY_ID:
        nxt = BY_ID[next_id]
        next_link = (
            f'<a href="{href(prefix, nxt["path"])}"><small>下一课 →</small>'
            f'{html.escape(nxt["title"])}</a>'
        )
    site_nav_parts = []
    for url, label in NAV_CORE:
        current = ' aria-current="page"' if url == path else ""
        site_nav_parts.append(f'<a href="{href(prefix, url)}"{current}>{label}</a>')
    site_nav = "\n".join(site_nav_parts)
    return f"""<!doctype html>
<html lang="zh-CN">
  <head>
    <meta charset="utf-8" />
    <meta name="viewport" content="width=device-width, initial-scale=1" />
    <title>{html.escape(title)} · TacT</title>
    <link rel="stylesheet" href="{prefix}style.css" />
    <link rel="stylesheet" href="{prefix}learn.css" />
    <script defer src="{prefix}search-index.js"></script>
    <script defer src="{prefix}docs.js"></script>
    <script defer src="{prefix}learn.js"></script>
  </head>
  <body>
    <header>
      <a class="brand" href="{prefix}index.html"><i></i>TACT<span>文档</span></a>
      <a href="{prefix}README.html">指南</a>
      <a href="{prefix}index.html#api">API 参考</a>
      <button id="menu" aria-expanded="false">目录</button>
      <input type="search" aria-label="搜索文档" placeholder="搜索文档或 API　 /" />
      <div id="results" hidden></div>
    </header>
    <div class="layout">
      <nav>
        {site_nav}
        {route_nav(prefix, path)}
      </nav>
      <main>
        <div class="crumb">
          <a href="{prefix}index.html">TacT</a>
          　/　
          <a href="{href(prefix, "learn/index.html")}">项目教程</a>
        </div>
        <h1>{html.escape(title)}</h1>
        <article>
        {article}
        </article>
        <footer>
          <a href="{href(prefix, "learn/index.html")}"><small>← 目录</small>项目教程</a>
          {next_link}
        </footer>
      </main>
      <aside>
        <h4>本页目录</h4>
        {toc_from(article)}
      </aside>
    </div>
  </body>
</html>
"""


def inject_sources(markup: str, folder: Path | None) -> str:
    if folder is None:
        return markup

    def repl(match: re.Match[str]) -> str:
        name = match.group(2)
        path = folder / name
        if not path.exists():
            return match.group(0)
        raw = path.read_text().rstrip() + "\n"
        highlighted = highlight(raw)
        start, _name, _old, end = match.group(1), match.group(2), match.group(3), match.group(4)
        block = start + highlighted + end
        escaped = html.escape(raw)
        block += (
            f'<textarea class="copy-fallback" hidden readonly>{escaped}</textarea>'
        )
        return block

    markup = NAMED_CODE_RE.sub(repl, markup)
    # keep noscript textarea in sync
    for path in folder.glob("*"):
        if path.suffix in {".cpp", ".hpp"}:
            raw = html.escape(path.read_text().rstrip() + "\n")
            markup = markup.replace(
                f'data-source="{path.name}"><code class="language-cpp"></code></pre>'
                f'<noscript><p>禁用脚本时请从下方文本框手动复制。</p>'
                f'<textarea class="copy-fallback" readonly></textarea>',
                f'data-source="{path.name}"><code class="language-cpp"></code></pre>'
                f'<noscript><p>禁用脚本时请从下方文本框手动复制。</p>'
                f'<textarea class="copy-fallback" readonly>{raw}</textarea>',
            )
    return markup


def extra_articles() -> dict[str, str]:
    articles = {
        "home": home_article(),
        "S1": snapshot_body(BY_ID["S1"], "交付一个能持续运行、能主动退出的双模块程序。"),
        "S2": snapshot_body(BY_ID["S2"], "交付可替换采集源的回放程序。"),
        "S3": snapshot_body(BY_ID["S3"], "输出包含帧号、有效性和去重证据。"),
        "S4": snapshot_body(BY_ID["S4"], "完整回放应用，输入契约与第 12 课相同。"),
        "preview": """
<p>先看契约，再实现。完整参考在第 12 课，未完成练习不进入默认构建。</p>
<table>
<tr><th>输入</th><th>预期</th></tr>
<tr><td>42，可见，像素 327，姿态 3</td><td>有效，修正量 10</td></tr>
<tr><td>43，可见，缺失姿态</td><td>无效，不套用 42</td></tr>
<tr><td>44，不可见，姿态 5</td><td>无效</td></tr>
<tr><td>再送一次 44</td><td>处理端去重，不新增结果</td></tr>
</table>
<p>评分建议：输出 35、架构 25、诊断 25、停机 15。80 分为试行线。真人试学状态：待真人试学。</p>
""",
        "LA": lab_body(BY_ID["LA"], "关闭录像而预览继续。比较显式多输出和 DataFanout。", "--fast --no-record"),
        "LB": lab_body(BY_ID["LB"], "加载 YAML，验证 gain 更新、缺键和类型错误。需要 TACT_WITH_YAML。"),
        "LC": lab_body(BY_ID["LC"], "切换 DataSelector，检查实际来源和帧号。"),
        "LD": lab_body(BY_ID["LD"], "比较 take 确认与 Server 回复，验证返回值经过限幅。"),
        "LE": lab_body(BY_ID["LE"], "两个脉冲合成一次动作。合并边界是偶数次 pulse 才 notify。"),
        "LF": lab_body(BY_ID["LF"], "扩展启动能力，两套实例计数独立。"),
        "LG": lab_body(BY_ID["LG"], "改变到达顺序或模拟缺帧，不同帧不会误配。", "--fast --swap"),
        "LH": lab_body(BY_ID["LH"], "连续命中、丢失、切换模式后检查旧状态是否失效。", "--fast --switch"),
        "faults": "<p>按编译失败、启动失败、无输出、数据过期、慢消费者、可靠等待、停机超时分类。</p>"
        + "<ul>"
        + "".join('<li><a href="%s">%s</a></li>' % (Path(e["path"]).name, html.escape(e["title"])) for e in FAULTS)
        + "</ul>",
        "F-e1005": fault_body("编译失败，提示类型不匹配", "编译期", "[TACT-E1005]",
                              "看 static_assert → 对 Topic 两端类型 → 改回一致",
                              "InPort 改回 int 后学习目标 learn_02_wiring 通过",
                              "类型一致但声明顺序相反是合法的"),
        "F-duplicate": fault_body("两个 OutPort 抢同一 Topic", "编译期", "[TACT-E1003]",
                                  "搜索重复的 OutPort 名字 → 改成不同 Topic",
                                  "参考原第 30 课 broken.cpp",
                                  "两个应用实例使用相同 Topic 名字是合法隔离"),
        "F-init": fault_body("运行期逻辑错误：必须先 init", "启动", "必须先 Application::init()",
                             "确认 main 先 init 再 spin；负例可调用一次 spin_once",
                             "按第 01 课顺序恢复",
                             "专门验证未初始化的负例可以调用一次 spin_once"),
        "F-silent": fault_body("程序无输出或无法退出", "运行", "缺少 phase=/ticks= 或进程不结束",
                               "检查触发器、request_stop、Listen 是否在等永远不来的帧",
                               "用独立 Watchdog 或有界 limit",
                               "Idle 等待 Signal 时，停机不应触发业务回调"),
        "F-missing": fault_body("读到空槽或未绑定句柄", "运行", "latest()==nullptr 或 [TACT-E4009]",
                                "先看是否 InitBus；再看是否已写入；不要当成 E4007",
                                "--empty 写入后恢复；--unbound 补 InitBus",
                                "Initial 提供的初值不是空槽"),
        "F-slow": fault_body("预览跳帧、latest 远大于 reads", "运行", "skipped>0 或 W2004",
                             "确认这是预览还是控制；预览可覆盖；控制应改 deliver",
                             "放慢生产者或改可靠交付",
                             "W2004 需 TACT_RUNTIME_STATS=ON"),
        "F-delivery": fault_body("可靠交付等待 take", "运行", "[TACT-W2005]",
                                 "看 delivery_budget；对端是否 take；是否把预览误改成 deliver",
                                 "对端及时 take，保持阈值复测",
                                 "正常速度路径不应出现 W2005"),
        "F-budget": fault_body("run 连续超时", "运行", "[TACT-W2002]",
                               "测量 run 内耗时；教学阈值 40 ms；不要关诊断装通过",
                               "去掉 --slow 后告警消失",
                               "正常 Detector 不睡眠"),
        "F-isolate": fault_body("两个实例抢状态", "运行", "first 与 second 结果被写乱",
                                "确认是两个 Application 对象而不是共享静态业务状态",
                                "第 05 课 --isolate 与实验 F",
                                "观测探针的静态变量必须标明不是业务状态"),
        "mapping": """
<p>教程入口只有 learn。下表把公开特性指到主课、实验或系统示例，不再送回旧 Tutorial 页。</p>
<table>
<tr><th>特性</th><th>learn / 系统示例</th></tr>
<tr><td>Device / 回放</td><td>L06、L12、项目 01 步兵自瞄</td></tr>
<tr><td>Process / LocalBus 去重</td><td>L04、L07、项目 01</td></tr>
<tr><td>Initial / at(t)</td><td>L08、L09、项目 01 / 04</td></tr>
<tr><td>DataFanout</td><td>实验 A、项目 01 / 05</td></tr>
<tr><td>Parameter / componentArgs / 在线 set</td><td>实验 B、项目 01 / 05</td></tr>
<tr><td>DataSelector</td><td>实验 C、项目 02 能量机关</td></tr>
<tr><td>自定义 Signal 触发</td><td>实验 E、项目 02</td></tr>
<tr><td>双 Device 时间配对</td><td>实验 G、项目 03 雷达站</td></tr>
<tr><td>实例隔离</td><td>L05、实验 F、项目 03 / 05</td></tr>
<tr><td>Server / deliver / take</td><td>实验 D、L10、项目 04 云台底盘</td></tr>
<tr><td>run_budget / delivery_budget</td><td>L11、项目 04</td></tr>
<tr><td>Plugin / ConfigPath</td><td>实验 F、项目 05 裁判地面站</td></tr>
</table>
<p>系统示例不是第 13–17 课，不要按主课顺序去学它们。</p>
""",
        "P1": project_body(BY_ID["P1"],
                           "单兵视觉打击：回放装甲板可见、缺姿态、不可见和重复帧。",
                           "对照 L12 / 实验 A / 实验 B。场景：<code>--cut</code> 输入中断，<code>--no-record</code> 关掉录像。需要 YAML。"),
        "P2": project_body(BY_ID["P2"],
                           "旋转激活机关：小符与大符切换，预测窗口，两个脉冲合成一次击打。",
                           "对照实验 C / 实验 E。场景：<code>--large</code> 切到大符。"),
        "P3": project_body(BY_ID["P3"],
                           "全场多目标感知：左右相机乱序或缺帧不误配，两套雷达实例互不串状态。",
                           "对照实验 G / L05。场景：<code>--swap</code>、<code>--drop</code>、<code>--isolate</code>。"),
        "P4": project_body(BY_ID["P4"],
                           "运动控制：IMU 姿态、云台设定和底盘速度必须确认；慢环触发预算告警。",
                           "对照实验 D / L11。场景：<code>--slow</code>。"),
        "P5": project_body(BY_ID["P5"],
                           "比赛编排与运维：裁判事件分流到 HUD 与日志，在线改参，双操作席隔离。",
                           "对照实验 A / 实验 B / 实验 F。场景：<code>--isolate</code>。需要 YAML。"),
    }
    for lesson in LESSONS:
        articles[lesson["id"]] = lesson_html(lesson, PAGE_BODIES[lesson["id"]])
    return articles


def write_catalog() -> None:
    CATALOG_JSON.parent.mkdir(parents=True, exist_ok=True)
    CATALOG_JSON.write_text(json.dumps(CATALOG, ensure_ascii=False, indent=2) + "\n")


def generate() -> list[Path]:
    write_catalog()
    articles = extra_articles()
    written = []
    for entry in CATALOG:
        path = API / entry["path"]
        path.parent.mkdir(parents=True, exist_ok=True)
        article = articles.get(entry["id"], f"<p>{html.escape(entry['title'])}</p>")
        page = render_shell(entry["path"], entry["title"], article, entry.get("next") or "")
        page = inject_sources(page, source_dir(entry))
        path.write_text(page)
        written.append(path)
    return written


if __name__ == "__main__":
    paths = generate()
    print("wrote", len(paths), "learn pages")
