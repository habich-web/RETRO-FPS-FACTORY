import unittest
from fixed_lod_sweep import compare, FRAMES

class LodSweepTests(unittest.TestCase):
    def runs(self):
        return [(("device","context",[count]*FRAMES),[ms]*FRAMES)
                for count,ms in ((100,50),(70,40),(70,40),(100,50))]

    def test_geometry_reduction_allowed(self):
        result=compare(self.runs())
        self.assertAlmostEqual(result["frame_time_change_percent"],-20)
        self.assertEqual(result["architecture_primitives_per_rotation"],[100*FRAMES,70*FRAMES,70*FRAMES,100*FRAMES])

    def test_inconsistent_geometry_rejected(self):
        runs=self.runs()
        runs[2]=(("device","context",[71]*FRAMES),[40]*FRAMES)
        with self.assertRaises(ValueError):
            compare(runs)

    def test_device_mismatch_rejected(self):
        runs=self.runs()
        runs[2]=(("other","context",[70]*FRAMES),[40]*FRAMES)
        with self.assertRaises(ValueError):
            compare(runs)

    def test_invalid_time_rejected(self):
        runs=self.runs()
        runs[1][1][0]=float("nan")
        with self.assertRaises(ValueError):
            compare(runs)

if __name__ == "__main__":
    unittest.main()
