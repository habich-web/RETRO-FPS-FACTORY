from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
assert "moving?(std::sin(e.phase*11.0)>0?1:3):0" in s
assert "pickupLayer=0" in s
assert "towardCamera=0.0015*double(++pickupLayer)" in s
assert "item.x+px+rx*left" in s
print("Pickup layer and enemy-animation regression checks passed")
