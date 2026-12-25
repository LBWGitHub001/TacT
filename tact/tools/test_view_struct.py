"""锁定 ``view_struct`` 对节点 id、Port 实线和 Bus 虚线的处理。"""

from __future__ import annotations

import json
import shutil
import tempfile
import unittest
from pathlib import Path

from view_struct import extract_json, render_dot, to_dot

_DIR = Path(__file__).resolve().parent
_DATA = _DIR / "testdata"


def _load(name: str) -> dict:
    """读取 testdata 里的一份 JSON。"""
    with (_DATA / name).open(encoding="utf-8") as handle:
        return json.load(handle)


class ExtractJsonTest(unittest.TestCase):
    """夹杂 struct_info 的 stdout 仍能取出 JSON 对象。"""

    def test_skips_prefix_and_trailing_text(self) -> None:
        blob = (
            "struct_info:\nApplication x\nstruct_for_view:\n"
            '{"id": "0", "children": []}\n'
            "n=0 y=0.0000\n"
        )
        view = extract_json(blob)
        self.assertEqual(view["id"], "0")


class PortLineDotTest(unittest.TestCase):
    """纯 Port 链：有节点和实线，没有 Bus 虚线。"""

    def setUp(self) -> None:
        self.dot = to_dot(_load("port_line.json"))

    def test_contains_module_ids(self) -> None:
        self.assertIn('"0.0"', self.dot)
        self.assertIn('"0.1"', self.dot)
        self.assertIn('"0.2"', self.dot)
        self.assertIn("cluster_0", self.dot)
        self.assertIn("GenerateModule", self.dot)

    def test_port_edges_are_solid(self) -> None:
        self.assertIn('label="SineSample"', self.dot)
        self.assertIn('label="LowPassSample"', self.dot)
        self.assertNotIn("style=dashed", self.dot)
        self.assertNotIn("kind=bus", self.dot)


class MinAppDotTest(unittest.TestCase):
    """min_app：Port 实线、GlobalBus 虚线和 LocalBus 槽位。"""

    def setUp(self) -> None:
        self.dot = to_dot(_load("min_app.json"))

    def test_process_nested_in_detector_cluster(self) -> None:
        self.assertIn("cluster_0_1", self.dot)
        self.assertIn("Detect", self.dot)
        self.assertNotIn("YoloDetect", self.dot)
        self.assertIn("port · trigger · thread", self.dot)

    def test_port_and_bus_edges(self) -> None:
        self.assertIn('label="RawImage"', self.dot)
        self.assertIn("G1 GimbalPose", self.dot)
        self.assertEqual(self.dot.count("DetectionState"), 1)
        self.assertIn("<B>GlobalBus</B>", self.dot)
        self.assertNotIn('-> "0.1":mem0', self.dot)

    def test_process_fillcolor(self) -> None:
        self.assertIn('fillcolor="#FFFFFF"', self.dot)
        self.assertIn("PROCESS", self.dot)


class FanoutDotTest(unittest.TestCase):
    """Tracker 三条 Port 出边，Camera 一条 GlobalBus。"""

    def setUp(self) -> None:
        self.dot = to_dot(_load("fanout.json"))

    def test_three_port_fanout_from_tracker(self) -> None:
        self.assertIn('label="TrackedTarget"', self.dot)
        self.assertIn('label="TelemetryTarget"', self.dot)
        self.assertIn('label="DebugTarget"', self.dot)

    def test_camera_global_bus(self) -> None:
        self.assertIn("G1 ImageHistory", self.dot)
        self.assertIn("TrackerState", self.dot)


class ParamAppDotTest(unittest.TestCase):
    """param_app：Parameter Module 与各读者共用 ParamTopic。"""

    def setUp(self) -> None:
        self.dot = to_dot(_load("param_app.json"))

    def test_parameter_is_module(self) -> None:
        self.assertIn("<B>Parameter</B>", self.dot)
        self.assertIn("tact::Parameter&lt;param_app::Application&gt;", self.dot)

    def test_param_topic_bus(self) -> None:
        self.assertIn("G1 ParamTopic", self.dot)
        self.assertIn("<B>ParamTopic</B>", self.dot)


class DeviceAppDotTest(unittest.TestCase):
    """device_app：Device 填色、Camera 到 Sink 的 Port 实线，无 Bus 虚线。"""

    def setUp(self) -> None:
        self.dot = to_dot(_load("device_app.json"))

    def test_device_fillcolor_and_port(self) -> None:
        self.assertIn('fillcolor="#DCF5EE"', self.dot)
        self.assertIn('label="RawImage"', self.dot)
        self.assertIn("DEVICE", self.dot)
        self.assertIn("CameraDevice", self.dot)
        self.assertNotIn("style=dashed", self.dot)


class RouterAppDotTest(unittest.TestCase):
    """router_app：Router 填色，Fanout / Selector 端口 1-1 实线。"""

    def setUp(self) -> None:
        self.dot = to_dot(_load("router_app.json"))

    def test_router_fillcolor_and_ports(self) -> None:
        self.assertIn('fillcolor="#F2ECFF"', self.dot)
        self.assertNotIn("ROUTER<BR", self.dot)
        self.assertIn("<B>DataFanout</B>", self.dot)
        self.assertIn("<B>DataSelector</B>", self.dot)
        self.assertIn("<B>SourceModule</B>", self.dot)
        self.assertNotIn("RawImageFrameRouteMask", self.dot)
        self.assertIn('label="PreviewFrame"', self.dot)
        self.assertIn('label="SelectedFrame"', self.dot)
        self.assertNotIn("style=dashed", self.dot)


class ComponentRoleTest(unittest.TestCase):
    """专用角色只影响显示，不能改变容器、层级和接线。"""

    def test_derived_server_and_ordinary_module(self) -> None:
        """业务子类无需以 Server 结尾，名字含 Server 的普通模块也不误判。"""
        root = {
            "id": "0",
            "layer": "Application",
            "children": [
                {
                    "id": "0.0",
                    "layer": "Module",
                    "role": "Server",
                    "name": "demo::Echo",
                },
                {"id": "0.1", "layer": "Module", "name": "demo::ServerMonitor"},
            ],
            "links": [{"kind": "port", "from": "0.1", "to": "0.0", "topic": "Query"}],
        }
        for direction in ("LR", "TB"):
            with self.subTest(direction=direction):
                dot = to_dot(root, direction)
                self.assertIn(">Server   </FONT>", dot)
                self.assertNotIn("MODULE · SERVER", dot)
                self.assertIn("<B>Echo</B>", dot)
                self.assertIn('tooltip="demo::Echo"', dot)
                self.assertIn('fillcolor="#FFE7EF"', dot)
                self.assertIn('fillcolor="#E4EEFF"', dot)
                self.assertIn("shape=component", dot)
                self.assertIn('"0.1" -> "0.0"', dot)
                self.assertIn("■  Server", dot)
                self.assertNotIn("■  Parameter", dot)

    def test_role_and_legacy_type(self) -> None:
        """旧 JSON 可识别框架原型，未知或层级不匹配的角色安全回退。"""
        node = {"id": "0", "layer": "Module", "name": "tact::Parameter<demo::App>"}
        self.assertIn("shape=tab", to_dot(node))
        self.assertNotIn("MODULE", to_dot(node))
        self.assertIn("<B>Parameter</B>", to_dot(node))
        for role in ("Unknown", "Initial"):
            self.assertIn('fillcolor="#E4EEFF"', to_dot(dict(node, role=role)))
        self.assertNotIn("shape=tab", to_dot(dict(node, name="demo::Parameter")))

    def test_exported_specializations(self) -> None:
        """实际导出的专用节点与兄弟节点使用不同的角色图例。"""
        for fixture, roles in [
            ("param_app.json", ("Module", "Parameter")),
            ("router_app.json", ("DataFanout", "DataSelector")),
            ("min_app.json", ("Process", "Module")),
        ]:
            dot = to_dot(_load(fixture))
            for role in roles:
                self.assertIn("■  " + role, dot)


class ApplicationBandTest(unittest.TestCase):
    """验证表头各行的顺序及客户端使用的编号。"""

    def test_setup_and_global_bus_rows(self) -> None:
        """初始化组件同排，两个不同的存储紧邻，之后才是主链。"""
        root = _load("param_app.json")
        root["children"].insert(0, {"id": "0.9", "layer": "Initial", "name": "Seed"})
        root["memories"].append(
            {"scope": "global", "type": "Pose", "topic": "GimbalPose"}
        )
        dot = to_dot(root)
        header = next(line for line in dot.splitlines() if "<HR/>" in line)
        app, setup, bus, flow = header.split("<HR/>")
        self.assertIn("param_app", app)
        self.assertIn("Initial · Seed", setup)
        self.assertIn("<B>Parameter</B>", setup)
        self.assertIn("GlobalBus", bus)
        self.assertLess(bus.index("ParamTopic"), bus.index("GimbalPose"))
        self.assertEqual(bus.count("<TR>"), 2)
        self.assertIn("DATA FLOW", flow)
        self.assertNotIn("cluster_0_9", dot)
        self.assertNotIn('BGCOLOR="#193956"', dot)

    @unittest.skipUnless(shutil.which("dot"), "需要 Graphviz")
    def test_setup_writes(self) -> None:
        """写入箭头只来自显式标记，同一槽位的普通绑定不产生箭头。"""
        root = _load("param_app.json")
        slot = dict(root["memories"][0], topic="InitialState")
        root["memories"].append(slot)
        root["children"].insert(
            0,
            {
                "id": "0.9",
                "name": "Seed",
                "layer": "Initial",
                "buses": [dict(slot, writes=True), root["memories"][0]],
            },
        )
        dot = to_dot(root)
        self.assertIn("WRITE G2 InitialState", dot)
        self.assertIn("WRITE G1 ParamTopic", dot)
        self.assertIn('tooltip="WRITE ParamTopic"', to_dot(root, "TB"))
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "setup.svg"
            render_dot(dot, str(path), "svg")
            svg = path.read_text(encoding="utf-8")
        self.assertIn("WRITE G2 · 0.9", svg)
        self.assertIn("WRITE G1 · 0.0", svg)
        self.assertNotIn("WRITE G1 · 0.9", svg)
        del root["children"][1]["buses"][0]["writes"]
        self.assertNotIn("WRITE G1", to_dot(root))

    def test_module_bus_boundary(self) -> None:
        """父子访问同一全局槽只画一条线，局部存储只显示一次。"""
        root = _load("min_app.json")
        module = root["children"][1]
        process = module["children"][0]
        process["buses"].append(root["memories"][0])
        link = next(edge for edge in root["links"] if edge.get("scope") == "global")
        link["clients"].append(process["id"])
        for direction in ("LR", "TB"):
            dot = to_dot(root, direction)
            self.assertNotIn('"0.1.0" -> "0:mem0"', dot)
            self.assertEqual(dot.count('ltail=cluster_0_1, color="#007368"'), 1)
        dot = to_dot(root)
        self.assertIn("LocalBus · FsmState", dot)
        self.assertNotIn('BGCOLOR="#193956"', dot)

    @unittest.skipUnless(shutil.which("dot"), "需要 Graphviz")
    def test_process_only_global_access(self) -> None:
        """只有过程访问时，导出图片依然接到所属模块。"""
        root = _load("min_app.json")
        module = root["children"][1]
        module["buses"] = [bus for bus in module["buses"] if bus["scope"] != "global"]
        link = next(edge for edge in root["links"] if edge.get("scope") == "global")
        link["clients"] = ["0.1.0"]
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "view.svg"
            render_dot(to_dot(root), str(path), "svg")
            svg = path.read_text(encoding="utf-8")
        self.assertIn("GlobalBus G1 · 0.1", svg)
        self.assertNotIn("GlobalBus G1 · 0.1.0", svg)
        self.assertNotIn("0:mem0", svg)


    @unittest.skipUnless(shutil.which("dot"), "需要 Graphviz")
    def test_global_bus_flow_directions(self) -> None:
        """写入 GSM 标为 IN 指向总线，读取标为 OUT 指向组件，读写双向箭头。"""
        slot = {"scope": "global", "type": "int", "topic": 'tact::Topic<"Yaw">'}
        root = {
            "id": "0",
            "layer": "Application",
            "name": "demo::Application",
            "memories": [slot],
            "children": [
                {
                    "id": "0.0",
                    "layer": "Device",
                    "name": "Imu",
                    "buses": [dict(slot, writes=True)],
                },
                {
                    "id": "0.1",
                    "layer": "Module",
                    "name": "Tracker",
                    "buses": [dict(slot, reads=True)],
                },
                {
                    "id": "0.2",
                    "layer": "Module",
                    "name": "Calib",
                    "buses": [dict(slot, reads=True, writes=True)],
                },
            ],
            "links": [
                dict(slot, kind="bus", host="0", clients=["0.0", "0.1", "0.2"]),
            ],
        }
        dot = to_dot(root)
        self.assertIn("W G1 Yaw", dot)
        self.assertIn("R G1 Yaw", dot)
        self.assertIn("RW G1 Yaw", dot)
        self.assertIn('dir=forward, penwidth=1.2, fontsize=9, tooltip="GlobalBus Yaw (W)"', dot)
        self.assertIn('dir=back, penwidth=1.2, fontsize=9, tooltip="GlobalBus Yaw (R)"', dot)
        self.assertIn('dir=both, penwidth=1.2, fontsize=9, tooltip="GlobalBus Yaw (RW)"', dot)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "flow.svg"
            render_dot(dot, str(path), "svg")
            svg = path.read_text(encoding="utf-8")
        self.assertIn("GlobalBus G1 · 0.0 (W)", svg)
        self.assertIn("GlobalBus G1 · 0.1 (R)", svg)
        self.assertIn("GlobalBus G1 · 0.2 (RW)", svg)
        # 三个连线共 4 个箭头多边形（1 + 1 + 2）。
        self.assertGreaterEqual(svg.count("<polygon "), 4)

    def test_transforms_bottom_bar_and_param_table_cell(self):
        """ParamTable 显示独立橙色格 P，顶层 transforms[] 渲染为底部横向 TF 栏及读写箭头。"""
        root = {
            "id": "0",
            "layer": "Application",
            "type": "AutoAimApp",
            "capabilities": ["memory.global"],
            "memories": [
                {"scope": "global", "type": "tact::ParamTable", "topic": 'tact::Topic<"ParamTopic">'},
                {"scope": "global", "type": "int", "topic": 'tact::Topic<"Score">'},
            ],
            "children": [
                {"id": "0.0", "layer": "Device", "type": "UartDev", "capabilities": ["bus.global"]},
                {"id": "0.1", "layer": "Module", "type": "VisionMod", "capabilities": ["bus.global"]},
            ],
            "links": [],
            "transforms": [
                {
                    "topic": "DynamicEdge<Odom, Gimbal, 64>",
                    "static": False,
                    "capacity": 64,
                    "clients": [
                        {"id": "0.0", "reads": False, "writes": True},
                        {"id": "0.1", "reads": True, "writes": False},
                    ],
                },
                {
                    "topic": "StaticEdge<Gimbal, Camera>",
                    "static": True,
                    "capacity": 1,
                    "clients": [
                        {"id": "0.1", "reads": True, "writes": False},
                    ],
                },
            ],
        }
        dot = to_dot(root)
        # ParamTable 独立橙色格 P
        self.assertIn('BGCOLOR="#FFE7C7"', dot)
        self.assertIn("<B>P</B>", dot)
        # 底部横向 TF 栏
        self.assertIn("cluster_tf", dot)
        self.assertIn("Dynamic(64)", dot)
        self.assertIn("Static", dot)
        self.assertIn('label="W"', dot)
        self.assertIn('label="R"', dot)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "tf_view.svg"
            render_dot(dot, str(path), "svg")
            svg = path.read_text(encoding="utf-8")
        self.assertIn("TF1", svg)
        self.assertIn("TF2", svg)

    def test_hides_disconnected_ports_and_empty_transforms(self) -> None:
        """无连接的端口、残缺 Port 边和无客户端的 TF 条目均不作显示。"""
        root = {
            "id": "0",
            "layer": "Application",
            "name": "demo::App",
            "children": [
                {
                    "id": "0.0",
                    "layer": "Module",
                    "name": "Producer",
                    "ports": [
                        {"dir": "out", "topic": 'tact::Topic<"Live">', "strict": True},
                        {"dir": "out", "topic": 'tact::Topic<"OrphanDebug">', "strict": False},
                    ],
                },
                {
                    "id": "0.1",
                    "layer": "Module",
                    "name": "Consumer",
                    "ports": [{"dir": "in", "topic": 'tact::Topic<"Live">'}],
                },
            ],
            "links": [
                {"kind": "port", "topic": 'tact::Topic<"Live">', "from": "0.0", "to": "0.1"},
                {"kind": "port", "topic": 'tact::Topic<"OrphanDebug">', "from": "0.0", "to": "?"},
            ],
            "transforms": [
                {"topic": "StaticEdge<A, B>", "static": True, "capacity": 1, "clients": []},
            ],
        }
        for direction in ("LR", "TB"):
            dot = to_dot(root, direction)
            self.assertIn("Live", dot)
            self.assertNotIn("OrphanDebug", dot)
            self.assertNotIn("cluster_tf", dot)


class UnknownLayerFillTest(unittest.TestCase):
    """未知 layer 仍白。"""

    def test_unknown_layer_is_white(self) -> None:
        dot = to_dot(
            {"id": "0", "layer": "Unknown", "name": "X", "children": [], "links": []}
        )
        self.assertIn('fillcolor="#FFFFFF"', dot)


if __name__ == "__main__":
    unittest.main()
