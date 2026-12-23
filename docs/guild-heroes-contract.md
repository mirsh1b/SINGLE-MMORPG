# Guild heroes • screen-space art contract

The game uses an original, optically downsampled and palette-locked sheet of nine
character studies. The knight carries a blue heraldic shield, the ranger has a
green hood and a real quiver; the sorcerer carries a cyan crystal on a wood staff.
North is a separate **rear drawing**, not a vertically flipped face. West mirrors
the east-facing profile. Art consumes no game or simulation state.

* Art: `res://art/guild_heroes.png`, 480×144, hard alpha, transparent gutter.
* Cell: 40×48, foot pivot at (20,45). Target about one local terrain tile wide.
  Use nearest texture filtering. Avoid stretching the width and height independently.
* Three rows: warrior, ranger, mage. Four directional triples: south, east, north, west.
* Within each triple: idle, left step, right step; walk cycle 0→1→0→2.
  Front/rear boots alternate vertically, the profile uses a separately lit rear boot.
* Portraits can use each row's south idle frame. Name, level and HP remain game UI;
  no labels or shadows are baked into the sheet.

Rebuild: `python3 tools/guild_hero_art.py` (Pillow).
Original working master: `source/hero_masters.png`. Source cells are 40×48 (S/E/N).
