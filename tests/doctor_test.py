"""Black-box checks for Doctor, including negative cases that used to pass."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
DOCTOR = ROOT / "tact/tools/doctor.py"


class DoctorTest(unittest.TestCase):
    def invoke(self, *args):
        result = subprocess.run([sys.executable, "-B", str(DOCTOR), *args],
                                text=True, capture_output=True, timeout=10)
        self.assertNotIn("Traceback", result.stderr)
        return result

    def test_reports(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "report.json"
            source = self.invoke("fingerprint").stdout.strip()
            row = dict(code="TACT-E1001", case="trigger", status="passed",
                       test="missing_out", observed=["TACT-E1001"])
            for rows in ([], [row], [row, row], [dict(row, status="failed")],
                         [dict(row, observed=["TACT-E1002"])]):
                path.write_text(json.dumps(dict(source=source, results=rows)))
                self.assertNotEqual(self.invoke("verify", "--report", path).returncode, 0)
            self.assertNotEqual(self.invoke("verify").returncode, 0)

    def test_inputs(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "input.json"
            for cmd, value in (("graph", {"nodes": "bad"}), ("runtime", {"codes": None}),
                               ("runtime", {"codes": ["TACT-W9999"]}), ("graph", [])):
                path.write_text(json.dumps(value))
                result = self.invoke(cmd, path, "--format", "json")
                self.assertNotEqual(result.returncode, 0)
                self.assertEqual(json.loads(result.stdout)["status"], "invalid")
            nodes = [dict(id="a", ports=[dict(dir="out", topic="X")])]
            path.write_text(json.dumps(dict(nodes=nodes)))
            self.assertIn("TACT-E1002", self.invoke("graph", path).stdout)
            strict_nodes = [dict(id="a", ports=[dict(dir="out", topic="X", strict=True)])]
            path.write_text(json.dumps(dict(nodes=strict_nodes)))
            self.assertIn("TACT-E1002", self.invoke("graph", path).stdout)
            opt_nodes = [dict(id="a", ports=[dict(dir="out", topic="X", strict=False)])]
            path.write_text(json.dumps(dict(nodes=opt_nodes)))
            opt_res = self.invoke("graph", path)
            self.assertIn("TACT-W1011", opt_res.stdout)
            self.assertEqual(opt_res.returncode, 0)
            nodes.append(dict(id="b", ports=[dict(dir="in", topic="X")]))
            path.write_text(json.dumps(dict(nodes=nodes)))
            self.assertEqual(self.invoke("graph", path).returncode, 0)
            path.write_text('{"codes":["TACT-W2005"]}')
            self.assertIn("warning", self.invoke("runtime", path).stdout)
            path.write_text('x.cpp:1:1: error: static assertion failed: [TACT-E1005]')
            result = self.invoke("build", "--log", path)
            self.assertIn("TACT-E1005", result.stdout)
            self.assertNotEqual(result.returncode, 0)
            path.write_text('// [TACT-E1005]')
            self.assertIn("unknown", self.invoke("build", path).stdout)


if __name__ == "__main__":
    unittest.main()
