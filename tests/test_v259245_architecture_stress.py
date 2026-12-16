"""Deterministic adversarial tests for planning and AABB clearance; not a native render test."""
import sys, unittest, random
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(ROOT/'generator'),str(ROOT/'tools')]
from architecture_clearance import plan,validate_plan
from validate_decoration_clearance import validate

class Stress(unittest.TestCase):
    def test_seed_matrix_repeatable_and_clear(self):
        for theme in ('industrial','crypt','reactor','bunker'):
            for seed in range(64):
                rows=[list('#'*32)]+[list('#'+'.'*30+'#') for _ in range(22)]+[list('#'*32)]
                rows[11][16]='W'
                level='\n'.join(''.join(row) for row in rows)
                a=plan(level,seed,theme)
                self.assertEqual(a,plan(level,seed,theme))
                self.assertFalse(validate_plan(a),(theme,seed))
    def test_crowded_grid_rejected(self):
        objects=[{'id':str(i),'bounds':[i*.1,0,0,i*.1+1,1,1]} for i in range(30)]
        report=validate({'decorations':objects})
        self.assertGreater(report['candidate_count'],100)
    def test_doorway_blocking_rejected(self):
        report=validate({'decorations':[{'id':'ornament','bounds':[0,0,0,1,1,2]}], 'doorways':[{'id':'door','bounds':[.3,.3,0,1.3,1.3,2]}]})
        self.assertEqual(report['candidates'][0]['kind'],'doorway_obstruction')
    def test_intentional_connections(self):
        a={'id':'support','bounds':[0,0,0,1,1,2], 'connects_to':['arch']}
        b={'id':'arch','bounds':[.5,0,1,1.5,1,3]}
        self.assertEqual(validate({'decorations':[a,b]})['candidate_count'],0)
        del a['connects_to']
        self.assertEqual(validate({'decorations':[a,b]})['candidate_count'],1)
    def test_vertical_separation(self):
        a={'id':'lower','bounds':[0,0,0,1,1,1]}
        b={'id':'upper','bounds':[0,0,2,1,1,3]}
        self.assertEqual(validate({'decorations':[a,b]})['candidate_count'],0)
    def test_near_clearance_boundary(self):
        a={'id':'a','bounds':[0,0,0,1,1,1],'clearance':.2}
        b={'id':'b','bounds':[1.1,0,0,2,1,1]}
        self.assertEqual(validate({'decorations':[a,b]})['candidate_count'],1)
        b['bounds']=[1.3,0,0,2.3,1,1]
        self.assertEqual(validate({'decorations':[a,b]})['candidate_count'],0)

if __name__=='__main__': unittest.main()
