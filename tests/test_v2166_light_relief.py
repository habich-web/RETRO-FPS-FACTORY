from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'if(!flatWallProbeActive)for(const auto& light:roomLights)' in s
assert 'relativeHeight=std::clamp(float((z-wallBottom)/localHeight)' in s
assert 'const float baseShadow=1.f-.14f*(1.f-std::clamp(relativeHeight/.24f' in s
assert 'basalt && height>.1?' in s
assert s.count('basalt,flatWallProbe,bottom0,top0,bayPosition(p0));')==2
assert s.count('basalt,flatWallProbe,bottom1,top1,bayPosition(p1));')==2
print('PASS wall light isolation and height-relative relief')
