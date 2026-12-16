from pathlib import Path
import unittest

SOURCE=Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp'

class VaultRoomAttribution(unittest.TestCase):
    def test_both_vault_paths_filtered(self):
        s=SOURCE.read_text(encoding='utf-8')
        self.assertIn('RETRO_FPS_VAULT_ROOM',s)
        self.assertIn('!vaultRoomFilter ||',s)
        self.assertIn('std::to_string(index)',s)
        for name in ('roomUsesAdaptiveVault(r)', 'roomHasVaultCanopy(r)'):
            self.assertTrue(any(name in line and '&& vaultRoomAllowed)' in line for line in s.splitlines()))
        self.assertEqual(s.count('&& vaultRoomAllowed)'),2)
    def test_preserves_existing_pass_filter(self):
        s=SOURCE.read_text(encoding='utf-8')
        self.assertEqual(s.count('"vault_roof")==0) && vaultRoomAllowed'),2)

if __name__=='__main__': unittest.main()
