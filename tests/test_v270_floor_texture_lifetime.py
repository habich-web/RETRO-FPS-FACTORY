from pathlib import Path
import unittest

SOURCE = Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp'

class FloorTextureLifetime(unittest.TestCase):
    def test_dedicated_gothic_atlases_not_duplicated_in_generic_slots(self):
        src = SOURCE.read_text(encoding='utf-8')
        creation = src[src.index('Art createArt()'):src.index('void billboard(',src.index('Art createArt()'))]
        self.assertEqual(creation.count('cathedralFloorTexture(false)'),1)
        self.assertEqual(creation.count('cathedralFloorTexture(true)'),1)
        self.assertNotIn('a.floor=cathedralFloorTexture',creation)
        self.assertNotIn('a.floorAlt=cathedralFloorTexture',creation)
        self.assertIn('GLuint* targets[]={&a.wall,&a.floor,&a.ceiling}',creation)
    def test_gothic_floor_uses_dedicated_handles(self):
        src = SOURCE.read_text(encoding='utf-8')
        surface = src[src.index('void surface('):src.index('void surface(')+7000]
        self.assertIn('art.cathedralFloorAlt:art.cathedralFloor',surface)

if __name__ == '__main__': unittest.main()
