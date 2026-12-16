# v2.59.297 fixed packaging: integrity-gate compatibility

Windows build stopped before compiling because `roof_anchor_culling_preserved` checked for the obsolete `roofRange` condition removed by v2.59.295. The renderer uses `roofFootprintVisible` to guard both backing and mesh. Updated only the static gate and added 3 negative/positive regression checks. No renderer/gameplay code changed. Native Windows build and A/B still require verification.
