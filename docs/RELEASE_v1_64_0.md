# v1.64.0 — Localized stained-glass color bounce

The cathedral's amber/cyan stained-glass windows now tint the adjacent recessed reveal, pointed tracery and stone sill. The new `windowLitStone` helper blends a bounded warm/cool tint with each deterministic ashlar material and preserves directional face shading. Strongest tint is applied to the sill, weaker tint to the frame and recess. This is baked-style color modulation, **not** a physically simulated light or dynamic shadow. Collision, enemies, doors, and procedural maps are unchanged.

Validation: focused source contract and ZIP integrity. Windows compilation, real gameplay appearance, frame rate, and full historical regression suite are not verified.
