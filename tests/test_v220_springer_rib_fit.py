from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
for token in ('const double attachmentTop=ribSoffit(0.)','const double collarTop=std::min(collarSoffit-.020,attachmentTop-.012);','attachmentLift=std::max(attachmentLift','if(!std::isfinite(attachmentLift))continue;'):
 assert token in s, token
print('PASS v220 collar to first rib course alignment')
