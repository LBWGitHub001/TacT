"""锁定 ``view_struct`` 对节点 id、Port 实线和 Bus 虚线的处理。"""

from __future__ import annotations

import json
import unittest
from pathlib import Path

from view_struct import extract_json, to_dot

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
    """min_app：Port 实线加上 GlobalBus / LocalBus 虚线。"""

    def setUp(self) -> None:
        self.dot = to_dot(_load("min_app.json"))

    def test_process_nested_in_detector_cluster(self) -> None:
        self.assertIn("cluster_0_1", self.dot)
        self.assertIn("Detect", self.dot)
        self.assertIn("YoloDetect", self.dot)
        self.assertIn("port · trigger · thread", self.dot)

    def test_port_and_bus_edges(self) -> None:
        self.assertIn('label="RawImage"', self.dot)
        self.assertIn("GlobalBus GimbalPose", self.dot)
        self.assertIn("LocalBus DetectionState", self.dot)
        self.assertIn('"0.1" -> "0:mem0"', self.dot)
        self.assertIn('"0.1.0" -> "0.1":mem0', self.dot)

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
        self.assertIn("GlobalBus ImageHistory", self.dot)
        self.assertIn("TrackerState", self.dot)


class ParamAppDotTest(unittest.TestCase):
    """param_app：Parameter Module 与各读者共用 ParamTopic。"""

    def setUp(self) -> None:
        self.dot = to_dot(_load("param_app.json"))

    def test_parameter_is_module(self) -> None:
        self.assertIn("<B>Parameter</B>", self.dot)
        self.assertIn("tact::Parameter<param_app::Application>", self.dot)

    def test_param_topic_bus(self) -> None:
        self.assertIn("GlobalBus ParamTopic", self.dot)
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
        self.assertIn("ROUTER", self.dot)
        self.assertIn('label="PreviewFrame"', self.dot)
        self.assertIn('label="SelectedFrame"', self.dot)
        self.assertNotIn("style=dashed", self.dot)


class UnknownLayerFillTest(unittest.TestCase):
    """未知 layer 仍白。"""

    def test_unknown_layer_is_white(self) -> None:
        dot = to_dot(
            {"id": "0", "layer": "Unknown", "name": "X", "children": [], "links": []}
        )
        self.assertIn('fillcolor="#FFFFFF"', dot)


if __name__ == "__main__":
    unittest.main()
