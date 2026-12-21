"""Verify the offline tutorials against the actual public example files."""
import html
import json
from pathlib import Path
import re
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from learn_catalog import CATALOG  # noqa: E402
from learn_site import NAMED_CODE_RE, source_dir  # noqa: E402
from sync_api_docs import API  # noqa: E402


class OfflineDocs(unittest.TestCase):
    def test_no_old_tutorials(self):
        self.assertFalse((API / "Tutorials.html").exists())
        self.assertEqual(list(API.glob("Tutorial*.html")), [])

    def test_learn_sources(self):
        for entry in CATALOG:
            sources = entry.get("sources") or []
            folder = source_dir(entry)
            if not sources or folder is None:
                continue
            with self.subTest(page=entry["path"]):
                page = API / entry["path"]
                self.assertTrue(page.exists(), entry["path"])
                text = page.read_text()
                blocks = {match.group(2): match.group(3) for match in NAMED_CODE_RE.finditer(text)}
                if not blocks:
                    continue
                for name in sources:
                    path = folder / name
                    self.assertTrue(path.exists(), str(path))
                    self.assertIn(name, blocks)
                    markup = blocks[name]
                    self.assertIn('class="hljs-', markup)
                    code = html.unescape(re.sub("<[^>]*>", "", markup))
                    self.assertEqual(code, path.read_text().rstrip() + "\n", str(path))
                    self.assertNotIn("check_application<", path.read_text())

    def test_diagnostic_links(self):
        page = (API / "Diagnostics.html").read_text()
        search = (API / "search-index.js").read_text()
        for item in json.loads((ROOT / "tact/tools/diag_catalog.json").read_text()):
            code = item["code"]
            self.assertIn(f'id="{code}"', page)
            self.assertIn(f"Diagnostics.html#{code}", search)


if __name__ == "__main__":
    unittest.main()
