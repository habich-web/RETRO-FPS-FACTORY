# v2.388.0 — Flat portal infill instrumentation correction

Corrects the flat-ceiling infill diagnostic introduced in v2.387, which printed a literal backslash-n instead of a newline. Records the actual infill height alongside its bottom/top elevations. Separately validates the infill height is finite before wall emission, and preserves the shared lower-ceiling opening. No new Gothic vault geometry is added. This does not yet prove that the dark gaps around vaulted rooms 27 and 39 are resolved; those require Windows capture comparison.
