import sys
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from building_blueprint import apply_monumental_landmarks

class LandmarkTests(unittest.TestCase):
    def test_repeatable_and_seeded(self):
        a=[['.']*35 for _ in range(35)]
        b=[r[:] for r in a]
        self.assertEqual(apply_monumental_landmarks(a,22),apply_monumental_landmarks(b,22))
        self.assertEqual(a,b)
        self.assertTrue(any('#' in r for r in a))
    def test_no_overwrite_specials(self):
        a=[['.']*35 for _ in range(35)]
        for i,c in enumerate('OWErRsSC'):
            a[12][i+12]=c
        apply_monumental_landmarks(a,10)
        self.assertEqual(''.join(a[12][12:20]),'OWErRsSC')
    def test_clearance(self):
        a=[['.']*35 for _ in range(35)]
        landmarks=apply_monumental_landmarks(a,5)
        for site in landmarks:
            x,y,_,_=site['bounds']
            for k in range(11):
                for dx,dy in ((k,0),(k,1),(k,9),(k,10),(0,k),(1,k),(9,k),(10,k)):
                    self.assertEqual(a[y+dy][x+dx],'.')
    def test_small_map(self):
        a=[['.']*12 for _ in range(12)]
        self.assertEqual(apply_monumental_landmarks(a,1),[])
if __name__=='__main__':unittest.main()
