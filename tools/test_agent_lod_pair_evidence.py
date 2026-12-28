"""Regression coverage for advisory adjacent-pair evidence in LOD sweeps."""
import unittest
from fixed_lod_sweep import compare
from fixed_cache_sweep import FRAMES


class AdjacentPairEvidenceTests(unittest.TestCase):
    def compare_times(self, values):
        key = ("device", "camera", [1] * FRAMES)
        return compare([(key, [value] * FRAMES) for value in values])

    def test_pooled_gain_can_hide_disagreement(self):
        result = self.compare_times([10, 7, 11, 10])
        self.assertAlmostEqual(result["frame_time_change_percent"], -10)
        self.assertEqual(result["adjacent_pair_direction"], "mixed_or_tied")
        self.assertAlmostEqual(result["adjacent_pair_change_percent"][0], -30)
        self.assertAlmostEqual(result["adjacent_pair_change_percent"][1], 10)

    def test_both_directions_and_tie(self):
        for values, expected in [
            ([10, 8, 9, 10], "faster"),
            ([10, 11, 12, 10], "slower"),
            ([10, 10, 9, 10], "mixed_or_tied"),
        ]:
            with self.subTest(values=values):
                self.assertEqual(self.compare_times(values)["adjacent_pair_direction"], expected)

    def test_second_pair_uses_final_baseline(self):
        result = self.compare_times([12, 9, 8, 10])
        self.assertAlmostEqual(result["adjacent_pair_change_percent"][0], -25)
        self.assertAlmostEqual(result["adjacent_pair_change_percent"][1], -20)


if __name__ == "__main__":
    unittest.main()
