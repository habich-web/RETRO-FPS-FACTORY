from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "drawnTies.size()<4" in s
assert "completeCurvedRib(bossSupportMidpoints[candidate],center" in s
assert "if(cosine>.90)" in s
assert "for(const size_t tie:drawnTies)" in s
print("PASS four-way boss rib source regression")
