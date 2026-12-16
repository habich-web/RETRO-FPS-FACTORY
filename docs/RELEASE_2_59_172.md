# v2.59.172 — build gate repair

Fixes `tools/architectural_integrity_gate.py` parsing of the wall branch: the old implementation stopped at the first nested `}else{` introduced by v2.59.171 geometry probes. The replacement balances braces and inspects the complete wall block. The previous false failures for wireframe, detail calls and depth-bias cleanup are resolved. Adds a regression test. No renderer graphics changes; Windows compile and capture remain unverified until user runs option 9.
