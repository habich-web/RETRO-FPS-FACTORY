from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
for phrase in ("const double overlap=std::min(.003,segmentLength*.05);", "const double end0=(sub==0)?0.:overlap;", "const double end1=(sub==kSubsteps-1)?0.:overlap;", "const double startX=q0x-ux*end0", "const double finishX=q1x+ux*end1", "stoneDiagonalRib(cx+startX,cy+startZ,cx+finishX,cy+finishZ"):
 assert phrase in s,phrase
print("PASS lierne joint continuity")
