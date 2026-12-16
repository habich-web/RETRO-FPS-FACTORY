from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class SectorBenchmark(unittest.TestCase):
 def test_actual_sector_renderer_instrumented(self):
  self.assertIn("if(fpsBenchmark)fpsDrawBegin=SDL_GetPerformanceCounter();render(game",S)
  self.assertIn("fpsSwapBegin=SDL_GetPerformanceCounter()",S)
  self.assertIn("fpsSwapTotalMs+=",S)
 def test_csv_compatible_columns(self):
  self.assertIn("average_render_submit_ms,average_swap_wait_ms,max_render_submit_ms",S)
  self.assertIn("fpsRenderTotalMs=0.;fpsSwapTotalMs=0.;fpsRenderMaxMs=0.;",S)
 def test_no_gpu_finish(self):
  self.assertNotIn("glFinish();",S)
