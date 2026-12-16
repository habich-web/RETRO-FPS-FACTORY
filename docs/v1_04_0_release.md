# v1.04.0 — Cathedral lighting contrast

The existing two cathedral luminaire positions now drive a smooth finite-radius color falloff rather than an unbounded inverse-distance glow. Base cathedral wall illumination is lowered to 47% to improve contrast between dark stone and cyan/amber pools. The falloff is deterministic, bounded and tested for monotonicity, radius cutoff and nonfinite inputs. This is **vertex-color lighting**, not real-time shadow casting. Non-cathedral rooms use the existing rendering path, though `litWallVertex` is also used by some decorative walls and receives the same ambient adjustment where invoked. No gameplay or map collision changes were intended.

Full Windows MSVC compilation and actual rendering have not been verified in this environment.
