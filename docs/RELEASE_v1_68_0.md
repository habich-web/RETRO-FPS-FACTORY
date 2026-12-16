# v1.68.0 — Cathedral integration checkpoint

Fixed overlapping fin/corbel geometry introduced in v1.67: the projecting fin now starts at the top corbel tier rather than intersecting all three tiers. Updated v1.64 test to expect the fourth illumination call introduced in v1.65; the three original calls remain explicitly asserted. No gameplay or collision modifications intended.

The recent historical source audit runs as part of this release. A source-level test pass does not establish a successful Windows build, runtime stability, or graphical appearance. Request one actual game screenshot after the user successfully runs this version.
