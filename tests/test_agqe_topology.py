import sys
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"generator"))
from generate import generate
from agqe_topology import snapshot

class AGQETopologyTests(unittest.TestCase):
    def test_generated(self):
        for seed in range(10):
            level, goal, _ = generate(seed,25)
            result = snapshot(level,goal,seed,"a"*40)
            self.assertTrue(result["topology"]["goal_reachable"])
            self.assertEqual(result["status"],"NOT_VERIFIED")
            self.assertFalse(result["promotion_authorized"])
            self.assertEqual(result,snapshot(level,goal,seed,"a"*40))
    def test_disconnected(self):
        result = snapshot("#####\n#.###\n###.#\n#####",(3,2),1,"a"*40)
        self.assertFalse(result["topology"]["goal_reachable"])
    def test_invalid(self):
        with self.assertRaises(ValueError):
            snapshot("###\n#.#",(1,1),1,"main")

    def test_architecture_tiles(self):
        result=snapshot("#########\n#.OrRsSCE\n#########",(8,1),1,"a"*40)
        self.assertTrue(result["topology"]["goal_reachable"])
        self.assertEqual(result["topology"]["reachable_count"],8)
        blocked=snapshot("#####\n#.WE#\n#####",(3,1),1,"a"*40)
        self.assertFalse(blocked["topology"]["goal_reachable"])
        with self.assertRaises(ValueError):
            snapshot("#####\n#.XE#\n#####",(3,1),1,"a"*40)

if __name__=="__main__":
    unittest.main()
