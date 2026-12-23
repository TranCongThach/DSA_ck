"""Kiểm tra giao tiếp với Engine trong một kho tạm, không mở cổng HTTP."""
import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import web


class WebBridgeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.exe = web.build()

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        for folder in ("data/mau", "data/run/web"):
            shutil.copytree(web.ROOT / "data/mau", self.root / folder)
        self.start()

    def start(self):
        self.engine = subprocess.Popen([self.exe], cwd=self.root, stdin=subprocess.PIPE,
                                       stdout=subprocess.PIPE, text=True, encoding="utf-8")
        self.addCleanup(self.engine.__exit__, None, None, None)
        self.assertEqual(self.engine.stdout.readline().strip(), "READY")

    def request(self, *fields):
        self.engine.stdin.write("\t".join(fields) + "\n")
        self.engine.stdin.flush()
        return json.loads(self.engine.stdout.readline())

    def test_priority_and_persistence(self):
        self.assertEqual(self.request("lookup", "DH005"), {"product": False, "order": True})
        self.assertEqual(self.request("state")["next"], "DH005")
        self.assertEqual(self.request("priority", "DH005", "1")["next"], "DH003")
        state = self.request("cancel", "DH003")
        self.assertEqual(state["next"], "DH002")
        self.assertEqual(state["products"][1]["reserved"], 2)
        self.assertIn("error", self.request("cancel", "DH003"))
        self.engine.stdin.close()
        self.engine.wait(timeout=5)
        self.start()
        self.assertEqual(state, self.request("state"))
        original = self.request("reset")
        self.assertEqual(original["queue"], ["DH005", "DH003", "DH002", "DH004", "DH001"])
        for order in original["queue"]:
            snapshot = self.request("state")
            self.assertEqual(snapshot["next"], order)
            self.assertEqual(snapshot["queue"][0], order)
            self.request("ship", order, "202612231530")
        self.assertEqual(self.request("state")["next"], "")
        self.assertEqual(self.request("state")["queue"], [])

    def test_stock_and_order(self):
        now = "202612231530"
        self.assertIn("error", self.request("retry", "DH006"))
        name = 'Chuột "USB" \\ đen'
        self.assertEqual(self.request("add", "SP9", name)["products"][-1]["name"], name)
        self.request("limit", "2")
        self.assertIn("error", self.request("restock", "SP9", "0", now))
        self.request("restock", "SP9", "8", now)
        state = self.request("place", "DH9", now, now, "2", "SP9", "5", "SP9", "4")
        self.assertEqual(state["orders"][-1]["state"], 0)
        self.assertEqual(state["products"][-1]["reserved"], 0)
        self.request("restock", "SP9", "1", now)
        state = self.request("retry", "DH9")
        self.assertEqual(state["products"][-1]["reserved"], 9)
        self.assertEqual(state["recent"], ["SP9", "SP002"])


if __name__ == "__main__":
    unittest.main()
