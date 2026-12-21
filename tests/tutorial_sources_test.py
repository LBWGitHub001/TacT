"""Verify the offline tutorials against the actual public example files."""
import html
import json
from pathlib import Path
import re
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from sync_api_docs import API, CODE_RE, LESSONS, lesson_sources


class OfflineDocs(unittest.TestCase):
    def test_lessons(self):
        index = (API / "Tutorials.html").read_text()
        for n, folder in enumerate(LESSONS, 1):
            name = f"Tutorial{n:02d}.html"
            with self.subTest(page=name):
                self.assertIn(f'href="{name}"', index)
                page = (API / name).read_text()
                blocks = CODE_RE.findall(page)
                files = lesson_sources(folder)
                self.assertGreaterEqual(len(files), 2)
                self.assertEqual(len(blocks), len(files))
                self.assertRegex(files[1].read_text(), r"tact::Application<[^>]")
                self.assertIn("getComponent<", files[0].read_text())
                for (_, markup, _), path in zip(blocks, files):
                    self.assertNotIn("check_application<", path.read_text())
                    self.assertIn('class="hljs-', markup)
                    code = html.unescape(re.sub("<[^>]*>", "", markup))
                    self.assertEqual(code, path.read_text().rstrip() + "\n", str(path))

    def test_diagnostic_links(self):
        page = (API / "Diagnostics.html").read_text()
        search = (API / "search-index.js").read_text()
        for item in json.loads((ROOT / "tact/tools/diag_catalog.json").read_text()):
            code = item["code"]
            self.assertIn(f'id="{code}"', page)
            self.assertIn(f"Diagnostics.html#{code}", search)


if __name__ == "__main__":
    unittest.main()
