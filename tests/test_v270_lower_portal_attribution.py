from pathlib import Path
import unittest

SOURCE = (Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp').read_text()

class LowerPortalAttributionTests(unittest.TestCase):
    def test_infill_respects_solid_backing_toggle(self):
        self.assertIn('if(sectorSolidWallsVisible && sectorArchitectureDiagnostic!=2 &&\n      !isDoorWall(i,wallIndex,game.doors)', SOURCE)
    def test_infill_checks_nonzero_height(self):
        self.assertIn('if(capA>fa+1e-5 || capB>fb+1e-5)', SOURCE)

if __name__ == '__main__':
    unittest.main()
