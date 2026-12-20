"""验证 StructView 的嵌套边界和跨模块接线，运行时无需 Graphviz。"""

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tact.tools import view_struct


class StructViewTest(unittest.TestCase):
    """同时覆盖含过程的模块、空模块和模板参数中的命名空间。"""

    def test_memory_rows(self):
        """同名主题使用不同载荷时，虚线必须分别落在正确的存储行。"""
        memories = [
            {"topic": "demo::State", "type": payload, "scope": "global"}
            for payload in ("Pose", "Velocity")
        ]
        root = {
            "id": "0",
            "layer": "Application",
            "name": "demo::Application",
            "memories": memories,
            "children": [{"id": "0.1", "layer": "Module", "name": "Reader"}],
            "links": [
                dict(item, kind="bus", host="0", clients=["0.1"])
                for item in reversed(memories)
            ],
        }
        dot = view_struct.to_dot(root, "TB")
        self.assertEqual(dot.count("<TABLE "), 1)
        self.assertLess(dot.index('PORT="mem0"'), dot.index('PORT="mem1"'))
        edges = [line for line in dot.splitlines() if " -> " in line]
        self.assertIn('"0.1" -> "0":mem1 [style=dashed', edges[0])
        self.assertIn('"0.1" -> "0":mem0 [style=dashed', edges[1])

    def test_horizontal_flow(self):
        """两个模块读同一存储，不应强制把两个模块对齐到同一列。"""
        memory = {"topic": "Camera", "scope": "global", "type": "Params"}
        root = {
            "id": "0",
            "layer": "Application",
            "name": "demo::Application",
            "memories": [memory],
            "children": [
                {
                    "id": "0.1",
                    "layer": "Module",
                    "name": "Reader",
                    "children": [{"id": "0.1.0", "layer": "Process", "name": "Read"}],
                },
                {"id": "0.2", "layer": "Module", "name": "Sink"},
            ],
            "links": [
                {"kind": "port", "from": "0.1", "to": "0.2", "topic": "Frame"},
                dict(memory, kind="bus", host="0", clients=["0.1", "0.1.0", "0.2"]),
            ],
        }
        dot = view_struct.to_dot(root)
        self.assertIn("rankdir=LR", dot)
        self.assertIn("subgraph cluster_0_memory", dot)
        self.assertIn('{rank=same; "0.1"; "0:mem0";}', dot)
        self.assertNotIn('{rank=same; "0.2"; "0:mem0";}', dot)
        self.assertEqual(dot.count('-> "0:mem0" [style=dashed'), 2)
        self.assertIn('"0.1" -> "0.2"', dot)

    def test_nested_components(self):
        """组件的 DOT 所属范围必须与 JSON 的 children 树一致。"""
        root = {
            "id": "0",
            "layer": "Application",
            "name": "demo::Application",
            "children": [
                {
                    "id": "0.0",
                    "layer": "Module",
                    "name": "Source<demo::Application>",
                    "children": [{"id": "0.0.0", "layer": "Process", "name": "Read"}],
                },
                {"id": "0.1", "layer": "Module", "name": "Sink"},
            ],
            "links": [
                {"kind": "port", "from": "0.0", "to": "0.1", "topic": "Frame"},
                {"kind": "bus", "host": "0", "clients": ["0.0.0"], "topic": "Params"},
            ],
        }
        for direction in ("LR", "TB"):
            dot = view_struct.to_dot(root, direction)
            stack = []
            owners = {}
            for line in dot.splitlines():
                line = line.strip()
                if line.startswith("subgraph "):
                    stack.append(line.split()[1])
                elif line == "}" and stack:
                    stack.pop()
                elif line.startswith('"') and " -> " not in line:
                    owners[line.split('"')[1]] = list(stack)
            self.assertEqual(owners["0"], ["cluster_0"])
            self.assertEqual(owners["0.0.0"], ["cluster_0", "cluster_0_0"])
            self.assertEqual(owners["0.1"], ["cluster_0", "cluster_0_1"])
            self.assertIn("<B>demo</B>", dot)
            self.assertIn("<B>Source</B>", dot)
            self.assertIn('"0.0" -> "0.1"', dot)
            self.assertIn('"0.0.0" -> "0" [style=dashed', dot)


if __name__ == "__main__":
    unittest.main()
