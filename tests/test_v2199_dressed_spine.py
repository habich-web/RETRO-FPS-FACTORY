from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
for name,token in {"central spine":"v2.199: dressed central spine", "bounded spine":"std::min(halfWidth*.23,.075)","spine side cheeks":"for(int side=-1;side<=1;side+=2)","course accents":"courseIndex%2==1", "accent length":"std::min(.07,.014/length)","spring taper":"springWeight=1.0-.14", "old rib detail":"v2.198: carved", "portal safe":"without adding bay-spanning roof slabs"}.items():
 assert token in s,name
 print("PASS",name)
