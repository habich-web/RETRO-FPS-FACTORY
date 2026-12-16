import pathlib, unittest
SRC=pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp'
class SpandrelClamp(unittest.TestCase):
 def test_endpoint_clamp_before_gpu_submission(self):
  s=SRC.read_text(); start=s.index('void wallQuad('); end=s.index('// Architectural details are generated',start); body=s[start:end]
  self.assertIn('hiA=std::max(hiA,lowA);',body)
  self.assertIn('hiB=std::max(hiB,lowB);',body)
  self.assertLess(body.index('hiA=std::max(hiA,lowA);'),body.index('glEnable(GL_TEXTURE_2D);'))
  self.assertLess(body.index('hiB=std::max(hiB,lowB);'),body.index('wallAudit().emit('))
if __name__=='__main__': unittest.main()
