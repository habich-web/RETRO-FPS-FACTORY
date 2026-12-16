from pathlib import Path
import unittest

SOURCE = (Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp").read_text()

class ThresholdGLState(unittest.TestCase):
    def test_restore_is_outside_clearance_gate(self):
        start = SOURCE.index('if(std::isfinite(safeDepth) && safeDepth>=.25){')
        end = SOURCE.index('// v2.70 wall ownership ledger:', start)
        body = SOURCE[start:end]
        gate_end = body.index('} // v2.297: sufficient corridor clearance')
        restore = body.index('glColor4fv(previousColor);')
        self.assertGreater(gate_end, restore)
        for marker in ('glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(oldTexture));',
                       'if(!textureEnabled)glDisable(GL_TEXTURE_2D);',
                       'if(cullEnabled)glEnable(GL_CULL_FACE);'):
            self.assertLess(body.index(marker), gate_end)
    def test_gate_still_suppresses_draw(self):
        start = SOURCE.index('if(std::isfinite(safeDepth) && safeDepth>=.25){')
        end = SOURCE.index('} // v2.297: sufficient corridor clearance',start)
        self.assertIn('auditedBegin(GL_QUADS);', SOURCE[start:end])

if __name__ == '__main__': unittest.main()
