from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
a=s.index("// v2.133: Roof transition masonry")
b=s.index("// v2.59.292: bay stations",a)
t=s[a:b]
assert "other.neighbor==static_cast<int>(roomIndex)" in t
assert "if(reciprocalIt==adjacent.walls.end())continue" in t
assert "roomHasVaultCanopy(adjacent)||roomUsesAdaptiveVault(adjacent)" in t
assert "if(adjacent.outdoor" in t
assert "std::isfinite(edgeLengthSquared)" in t
assert t.index("if(reciprocalIt==adjacent.walls.end())continue") < t.index("vaultBlock(edge.a,edge.b")
print("PASS reciprocal vault transition ownership")
