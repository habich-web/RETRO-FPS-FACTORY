from pathlib import Path
import unittest
SRC=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
class PortalState(unittest.TestCase):
 def test_portal_state_isolation(self):
  p=SRC.split("void drawDoorPortal(",1)[1].split("void drawWindowSector(",1)[0]
  for token in ("glIsEnabled(GL_TEXTURE_2D)","glGetIntegerv(GL_TEXTURE_BINDING_2D", "glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(previousTexture))", "if(textureWasEnabled)glEnable(GL_TEXTURE_2D);else glDisable(GL_TEXTURE_2D);"):
   self.assertIn(token,p)
 def test_version(self):
  self.assertEqual((Path(__file__).resolve().parents[1]/"VERSION.txt").read_text().strip(),"0.53.0")
