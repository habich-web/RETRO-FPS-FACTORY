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

    def test_rotation_distributions_preserve_slow_frames(self):
        runs=self.runs()
        runs[1][1][-20:]=[100]*20
        result=compare(runs)
        metrics=result["rotation_metrics"]
        self.assertEqual([x["setting"] for x in metrics], ["off","on","on","off"])
        self.assertEqual(metrics[1]["median_ms"],40)
        self.assertEqual(metrics[1]["p95_ms"],100)
        self.assertAlmostEqual(metrics[1]["mean_ms"],(340*40+20*100)/360)
        self.assertEqual(metrics[2]["p95_ms"],40)
        self.assertEqual(metrics[0]["p95_ms"],50)

    def test_p95_nearest_rank_boundary(self):
        runs=self.runs()
        runs[1][1][-18:]=[100]*18
        self.assertEqual(compare(runs)["rotation_metrics"][1]["p95_ms"],40)
        runs[1][1][-19:]=[100]*19
        self.assertEqual(compare(runs)["rotation_metrics"][1]["p95_ms"],100)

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
            'vbo': {'RETRO_FPS_CACHED_WALL_ARRAYS','RETRO_FPS_WALL_VBO'},
            'combined_vbo': {'RETRO_FPS_DETAIL_LOD','RETRO_FPS_VAULT_LOD','RETRO_FPS_ARCH_FAR_CULL','RETRO_FPS_CACHED_WALL_ARRAYS','RETRO_FPS_WALL_VBO'},
            'combined': {'RETRO_FPS_DETAIL_LOD','RETRO_FPS_VAULT_LOD','RETRO_FPS_ARCH_FAR_CULL','RETRO_FPS_CACHED_WALL_ARRAYS'},
        }
        source = {'PATH':'example','retro_fps_debug':'1','RETRO_FPS_CACHED_WALL_ARRAYS':'1'}
        for variant, flags in expected.items():
            with self.subTest(variant=variant):
                self.assertEqual(rotation_environment(source,variant,False), {'PATH':'example'})
                self.assertEqual(rotation_environment(source,variant,True), {'PATH':'example', **dict.fromkeys(flags,'1')})
        self.assertEqual(source['retro_fps_debug'],'1')

class VboEvidenceTests(unittest.TestCase):
    def test_verified_activity(self):
        from fixed_lod_sweep import verify_vbo
        good = "WALL_VBO_MEASURED: batches=20 hits=19 uploaded_bytes=0 buffers=2 fallbacks=0"
        verify_vbo(good, True)
        verify_vbo("", False)
        for log in ("", good.replace("hits=19","hits=0"), good.replace("fallbacks=0","fallbacks=1"), good+"\n"+good):
            with self.assertRaises(ValueError):
                verify_vbo(log, True)
        with self.assertRaises(ValueError):
            verify_vbo(good, False)

if __name__ == "__main__":
    unittest.main()
