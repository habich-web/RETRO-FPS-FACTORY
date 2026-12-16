from pathlib import Path
import re
src=Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp"
s=src.read_text()
start=s.index("auto completeCurvedRib=")
end=s.index("auto curvedVaultRib=",start)
body=s[start:end]
assert "vaultRoom" not in re.sub(r"//[^\n]*", "", body), "room-local identifier used outside room scope"
assert "h0>apex+.01||h1>apex+.01" in body
assert s.index("const auto& vaultRoom=w.rooms[roomIndex]")>end
print("PASS v280_arch_preflight_compilation_scope")
