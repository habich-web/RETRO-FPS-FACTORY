from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
for token in ('ROOF_RAY_SCREEN_TRIANGLE:', 'triangleProbe(', 'triangles_hit=%d', 'facing_positive=%d', 'closestTriangleT'):
 assert token in s,token
print('PASS v2.59.318 screen triangle ray coverage contract')
