"""Freeze cathedral skirting/portal trim geometry, shading, UVs and order."""
from pathlib import Path
import hashlib
import re

source = Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
regions = [
    (
        ' // v2.59.224: cathedral floor-to-wall transition',
        ' // v2.59.333:',
        '0578a1f4c5a384fa7b1f040d17641acdb815a309b236836da1bfdb070f4eadda',
    ),
    (
        '    const int count=std::clamp(int(std::ceil(edgeLen*8.0)),16,96);',
        '    // v2.320:',
        'deef9eb6bd1c331d7b3511612be7d96c5f7ce5b78ee99ee755665a0cae527748',
    ),
]
for start, end, expected in regions:
    region = source.split(start, 1)[1].split(end, 1)[0]
    if "trimBatch" in region:
        assert region.index("glBindTexture") < region.index("OrderedArchitectureBatch trimBatch;")
        assert region.count("glBindTexture") == 1
        region = region.replace("{ // One ordered run; close before the springer texture bindings below.", "", 1)
        region = region.rstrip()
        assert region.endswith("}")
        region = region[:-1]
    else:
        assert region.index("OrderedArchitectureBatch skirtingBatch;") < region.index("const auto course=")
        assert region.index("course(.58") < region.index("glEnable(GL_TEXTURE_2D)")
    region = re.sub(r"//[^\n]*", "", region)
    region = re.sub(r"OrderedArchitectureBatch (?:skirtingBatch|trimBatch);|(?:skirtingBatch|trimBatch).begin\(GL_QUADS\);", "", region)
    region = re.sub(r"\s+", "", region)
    assert hashlib.sha256(region.encode()).hexdigest() == expected, start
print("PASS cathedral wall batch geometry, shading, UV and state boundaries")
