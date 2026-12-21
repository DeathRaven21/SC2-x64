"""Check half-open ranges and missing rows without touching the project's ledger."""
import contextlib
import io
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import ledger


class LedgerTests(unittest.TestCase):
    def test_regions(self):
        ranges = [(20, 42), (55, 75), (26, 34), (15, 23), (75, 90)]
        self.assertEqual(ledger.merged_spans(ranges), [(15, 42), (55, 90)])
        st = [(x, "C", 1) for x in (14, 15, 24, 27, 41, 42, 54, 55, 75, 90)]
        self.assertEqual([a for a, _, _ in ledger.covered_starts(st, ranges)],
                         [15, 24, 27, 41, 55, 75])
        with self.assertRaises(ValueError):
            ledger.merged_spans([(75, 10)])

    def test_check(self):
        st = [(32, "D", 2), (34, "P", 2), (36, "V", 2), (38, "J", 2)]
        with tempfile.TemporaryDirectory() as d:
            path = Path(d, "test.tsv")
            head = "#span 0x20 0x26\n20\tported\tfirst\n"
            with patch.object(ledger, "LEDGER", path), patch.object(ledger, "starts", return_value=st), \
                    patch.object(sys, "argv", ["ledger.py", "--check"]), \
                    contextlib.redirect_stdout(io.StringIO()) as output:
                path.write_text(head)
                with self.assertRaises(SystemExit):
                    ledger.main()
                self.assertIn("completed span: 24", output.getvalue())
                path.write_text(head + "24\tinline\tsecond\n")
                ledger.main()
                path.write_text(head + "20\tinline\tagain\n")
                with self.assertRaises(ValueError):
                    ledger.main()


if __name__ == "__main__":
    unittest.main()
