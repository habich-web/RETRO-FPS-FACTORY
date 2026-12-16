import json,sys,tempfile,unittest
from pathlib import Path
from unittest.mock import patch
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
import capture_quick_surface_ownership as c
class ManifestJson(unittest.TestCase):
 def test_actual_capture_writes_parseable_json(self):
  with tempfile.TemporaryDirectory() as td:
   root=Path(td);folder=root/'reports'/'cathedral_visual';folder.mkdir(parents=True)
   exe=root/'dist'/'RetroFPS'/'retro_fps_sector_demo.exe';exe.parent.mkdir(parents=True)
   exe.write_bytes(b'test stub')
   for stem,*_ in c.CAMERAS:(folder/(stem+'.bmp')).write_bytes(b'normal')
   def fake_run(cmd,**kw):
    Path(cmd[cmd.index('--capture')+1]).write_bytes(b'owner')
    class Result:returncode=0;stderr='SURFACE_OWNER_PROBE: stencil_bits=8';stdout=''
    return Result()
   with patch.object(c,'valid_bmp',return_value=True),patch.object(c.subprocess,'run',side_effect=fake_run),patch.object(c,'run',return_value=0):
    self.assertEqual(c.capture(root),0)
   raw=(folder/'cathedral_multiview_manifest.json').read_text()
   manifest=json.loads(raw)
   self.assertEqual(len(manifest['surface_owner_probes']),4)
   self.assertEqual(manifest['surface_owner_status'],'CAPTURED')
   self.assertTrue(raw.endswith('\n'))
   self.assertFalse(raw.endswith('\\n'))
