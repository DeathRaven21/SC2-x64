"""The Surface Tension route checks the orders sent to each surviving gunship."""
import unittest
from check_stockoperations import verify_surface_orders


def assault(size):
    return "\n".join([
        f"surface group uca0103 {size} selected tick 42",
        f"surface wing move selected {size} live {size} orders {size}",
        "surface attack uil0001 at 604 432 tick 96",
        "surface wing attack selected 29 live 29 orders 29",
        "surface attack uil0001 at 606 433 tick 176",
        "surface wing attack selected 28 live 27 orders 27",
    ])


class SurfaceOrders(unittest.TestCase):
    def test_campaign_wings(self):
        for size in (34, 39):
            verify_surface_orders(assault(size))

    def test_invalid_selection_or_order(self):
        for before, after in (
            ("39 selected", "38 selected"),
            ("selected 29", "selected 40"),
            ("orders 29", "orders 28"),
            ("live 27 orders 27", "live 0 orders 0"),
            ("selected 28 live 27", "selected 26 live 27"),
            ("wing move", "wing attack"),
            ("wing attack selected 28", "unknown"),
            ("attack uil0001", "attack ucs0901"),
        ):
            with self.subTest(before=before):
                with self.assertRaises(RuntimeError):
                    verify_surface_orders(assault(39).replace(before, after))


if __name__ == "__main__":
    unittest.main()
