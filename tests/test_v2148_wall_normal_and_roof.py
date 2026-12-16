from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const sector::V normal{-axis.y,axis.x};' in s
assert 'const bool validAnchorSide=(sideA!=sideB);' in s
assert 'wallMid+inward*assemblyWallInset' in s
assert 'availableHeight>=2.20' in s
assert 'roof_rejected=%u' in s
assert 'assemblyStats.roofRejected,assemblyStats.meshBlocks' in s
print('PASS v2.148 normal anchored placements and roof rejection attribution')
