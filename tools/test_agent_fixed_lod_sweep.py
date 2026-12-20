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

class VariantTests(unittest.TestCase):
    def test_exact_flags_and_clean_baseline(self):
        from fixed_lod_sweep import rotation_environment
        expected = {
            'all': {'RETRO_FPS_DETAIL_LOD','RETRO_FPS_VAULT_LOD','RETRO_FPS_ARCH_FAR_CULL'},
            'detail': {'RETRO_FPS_DETAIL_LOD'},
            'vault': {'RETRO_FPS_VAULT_LOD'},
            'far': {'RETRO_FPS_ARCH_FAR_CULL'},
            'combined': {'RETRO_FPS_DETAIL_LOD','RETRO_FPS_VAULT_LOD','RETRO_FPS_ARCH_FAR_CULL','RETRO_FPS_CACHED_WALL_ARRAYS'},
        }
        source = {'PATH':'example','retro_fps_debug':'1','RETRO_FPS_CACHED_WALL_ARRAYS':'1'}
        for variant, flags in expected.items():
            with self.subTest(variant=variant):
                self.assertEqual(rotation_environment(source,variant,False), {'PATH':'example'})
                self.assertEqual(rotation_environment(source,variant,True), {'PATH':'example', **dict.fromkeys(flags,'1')})
        self.assertEqual(source['retro_fps_debug'],'1')

if __name__ == "__main__":
    unittest.main()
