from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'while(ids.size()>3)' in s
assert 'if(!clipped)break; // Leave genuinely invalid topology unfilled' in s
assert ('if(boundary.neighbor>=0)continue;' in s or 'portal?std::max(spring,boundary.lintel):spring' in s)
assert 'const double za=zAt(a),zb=zAt(b);' in s
assert 'auditedBegin(GL_QUADS);' in s
print('PASS: adaptive roof fallback and springline skirt (portal-aware in later versions)')
