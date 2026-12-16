from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class StateScope(unittest.TestCase):
 def test_state_is_only_modified_after_clearance_check(self):
  start=S.index("if(std::isfinite(safeDepth) && safeDepth>=.25){")
  end=S.index("} // v2.297: sufficient corridor clearance",start)
  body=S[start:end]
  for token in ("PrimitivePassScope thresholdPass", "glDisable(GL_CULL_FACE)","glEnable(GL_TEXTURE_2D)","glColor4fv(previousColor)","glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(oldTexture))"):
   self.assertIn(token,body)
  self.assertLess(body.index("glDisable(GL_CULL_FACE)"),body.index("auditedBegin(GL_QUADS)"))
  self.assertGreater(body.index("glColor4fv(previousColor)"),body.index("auditedEnd()"))
 def test_no_state_mutation_before_gate(self):
  start=S.index("// v2.98: Three separate stone courses")
  end=S.index("if(std::isfinite(safeDepth) && safeDepth>=.25){",start)
  body=S[start:end]
  for token in ("glDisable(GL_CULL_FACE)","glEnable(GL_TEXTURE_2D)","glBindTexture(GL_TEXTURE_2D"):
   self.assertNotIn(token,body)
if __name__=="__main__": unittest.main()
