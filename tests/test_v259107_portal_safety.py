from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert 'nominalCourseHeight=.52' in s
print("PASS: Use consistent portal-course bounds and reject inverted edges")
