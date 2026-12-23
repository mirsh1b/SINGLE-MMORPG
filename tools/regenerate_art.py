#!/usr/bin/env python3
"""Regenerate all original source SVG atlases. Pillow is authoring-only."""
from pathlib import Path
from pixel_canvas import svg
from terrain_art import terrain_atlas
from prop_art import prop_atlas
from character_art import character_atlas
p=Path(__file__).resolve().parents[1]/"game"/"art"
p.mkdir(exist_ok=True)
for name, fn in (("terrain",terrain_atlas),("props",prop_atlas),("characters",character_atlas)):
    svg(fn(),p/(name+".svg"))
