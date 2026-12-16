from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const sector::V leftEnd=edge.a+span*.19;' in s
assert 'const sector::V rightStart=edge.a+span*.81;' in s
assert 'const sector::V leftEnd=edge.a+span*.39;' not in s
assert 'const sector::V rightStart=edge.a+span*.61;' not in s
assert 'edgeLengthSquared>=4.0 &&' in s
assert 'ribs+=unsigned(upperLeft)+unsigned(upperRight);' in s
print('PASS portal cap geometry')
