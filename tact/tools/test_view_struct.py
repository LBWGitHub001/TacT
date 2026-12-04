#!/usr/bin/env python3
# -*- coding: utf-8 -*-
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
        self.assertIn('"0.0" -> "0.1" [label="GenToLpf"];', self.dot)
        self.assertIn('"0.1" -> "0.2" [label="LpfToConv"];', self.dot)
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
        self.assertIn("cap port trigger thread memory.local bus.global bus.local", self.dot)

    def test_port_and_bus_edges(self) -> None:
        self.assertIn('"0.0" -> "0.1" [label="CamToDet"];', self.dot)
        self.assertIn(
            '"0.1" -> "0" [style=dashed, label="GlobalBus GimbalFrame"];',
            self.dot,
        )
        self.assertIn(
            '"0.1" -> "0.1" [style=dashed, label="LocalBus DetectFsm"];',
            self.dot,
        )
        self.assertIn(
            '"0.1.0" -> "0.1" [style=dashed, label="LocalBus DetectFsm"];',
            self.dot,
        )

    def test_process_fillcolor(self) -> None:
        self.assertIn("fillcolor=lightgrey", self.dot)


class FanoutDotTest(unittest.TestCase):
    """Tracker 三条 Port 出边，Camera 一条 GlobalBus。"""

    def setUp(self) -> None:
        self.dot = to_dot(_load("fanout.json"))

    def test_three_port_fanout_from_tracker(self) -> None:
        self.assertIn('"0.2" -> "0.3" [label="TrackToPlan"];', self.dot)
        self.assertIn('"0.2" -> "0.5" [label="TrackToInfo"];', self.dot)
        self.assertIn('"0.2" -> "0.6" [label="TrackToDebug"];', self.dot)

    def test_camera_global_bus(self) -> None:
        self.assertIn(
            '"0.0" -> "0" [style=dashed, label="GlobalBus ImageByTime"];',
            self.dot,
        )
        self.assertIn("TrackFsm", self.dot)


class ParamAppDotTest(unittest.TestCase):
    """param_app：Initial Server 填色，SourceCfg 虚线从 Server 指到 App。"""

    def setUp(self) -> None:
        self.dot = to_dot(_load("param_app.json"))

    def test_initial_fillcolor(self) -> None:
        self.assertIn("Initial Server", self.dot)
        self.assertIn("fillcolor=palegreen", self.dot)

    def test_source_cfg_bus_from_server(self) -> None:
        self.assertIn(
            '"0.0" -> "0" [style=dashed, label="GlobalBus SourceCfg"];',
            self.dot,
        )


class DeviceAppDotTest(unittest.TestCase):
    """device_app：Device 填色、Camera 到 Sink 的 Port 实线，无 cap thread。"""

    def setUp(self) -> None:
        self.dot = to_dot(_load("device_app.json"))

    def test_device_fillcolor_and_port(self) -> None:
        self.assertIn("fillcolor=lightpink", self.dot)
        self.assertIn('"0.0" -> "0.1" [label="Cam"];', self.dot)
        self.assertIn(
            '"0.0" [label="Device CameraDevice\\ncap port memory.local bus.global bus.local\\nout Cam", fillcolor=lightpink];',
            self.dot,
        )
        self.assertNotIn("style=dashed", self.dot)


class RouterAppDotTest(unittest.TestCase):
    """router_app：Router 填色，Fanout / Selector 端口 1-1 实线。"""

    def setUp(self) -> None:
        self.dot = to_dot(_load("router_app.json"))

    def test_router_fillcolor_and_ports(self) -> None:
        self.assertIn("fillcolor=lightcyan", self.dot)
        self.assertIn('"0.4" [label="Router ', self.dot)
        self.assertIn('"0.5" [label="Router ', self.dot)
        self.assertIn('"0.4" -> "0.6" [label="ToA"];', self.dot)
        self.assertIn('"0.5" -> "0.8" [label="Picked"];', self.dot)
        self.assertNotIn("style=dashed", self.dot)


class UnknownLayerFillTest(unittest.TestCase):
    """未知 layer 仍白。"""

    def test_unknown_layer_is_white(self) -> None:
        dot = to_dot({"id": "0", "layer": "Unknown", "name": "X", "children": [], "links": []})
        self.assertIn("fillcolor=white", dot)


if __name__ == "__main__":
    unittest.main()
