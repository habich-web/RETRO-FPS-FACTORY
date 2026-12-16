from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
checks={
 'bevel_width_bounded':'std::min(halfWidth*.16,.035)',
 'bevel_face':'const double bevelDrop=.018;',
 'joint_frequency':'courseIndex%4==0',
 'joint_length_bounded':'std::min(.016,length*.055)',
 'side_face_offset':'double(side)*1.008',
 'soffit_highlight':'courseIndex%2==0',
 'highlight_inset':'a+n*.53',
 'original_voussoir':'v2.191: carved voussoir joints',
 'original_soffit':'v2.196: subtle transverse mortar seams',
 'geometry_guard':'std::abs(h1-h0)>length*3.0',
}
for name, token in checks.items():
 assert token in s,name
 print('PASS',name)
