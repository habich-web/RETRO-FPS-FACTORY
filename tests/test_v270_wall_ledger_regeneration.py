import pathlib
import unittest

SRC = pathlib.Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp'

class WallLedgerRegenerationTest(unittest.TestCase):
    def test_world_change_resets_deduplication(self):
        src = SRC.read_text()
        start = src.index('if(const char* ledger=std::getenv("RETRO_FPS_WALL_LEDGER")')
        end = src.index('WallAuditScope auditScope', start)
        block = src[start:end]
        for required in ('ledgerSeed!=game.factorySeed', 'ledgerWorld!=&w',
                         'wallLedger.close()', 'loggedWalls.clear()',
                         'ledgerReady=false', 'ledgerSeed=game.factorySeed',
                         'ledgerWorld=&w'):
            self.assertIn(required, block)

if __name__ == '__main__':
    unittest.main()
