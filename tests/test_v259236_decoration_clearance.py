import sys
import unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from validate_decoration_clearance import validate

class DecorationClearance(unittest.TestCase):
    def test_unwanted_overlap(self):
        report = validate({'decorations':[{'id':'a','bounds':[0,0,0,2,2,2]},{'id':'b','bounds':[1,1,1,3,3,3]}]})
        self.assertEqual(report['candidate_count'],1)
    def test_intentional_connection(self):
        report = validate({'decorations':[{'id':'pillar','bounds':[0,0,0,2,2,2],'connects_to':['arch']},{'id':'arch','bounds':[1,1,1,3,3,3]}]})
        self.assertEqual(report['candidate_count'],0)
    def test_doorway_protection(self):
        report = validate({'decorations':[{'id':'trim','bounds':[0,0,0,2,2,2]}], 'doorways':[{'id':'door','bounds':[1,1,0,3,3,2]}]})
        self.assertEqual(report['candidates'][0]['kind'],'doorway_obstruction')
    def test_clearance(self):
        report = validate({'decorations':[{'id':'a','bounds':[0,0,0,1,1,1],'clearance':0.2},{'id':'b','bounds':[1.1,0,0,2,1,1]}]})
        self.assertEqual(report['candidate_count'],1)
    def test_invalid(self):
        with self.assertRaises(ValueError):
            validate({'decorations':[{'id':'x','bounds':[1,0,0,0,1,1]}]})

if __name__ == '__main__': unittest.main()
