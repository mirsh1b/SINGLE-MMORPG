# Original world cartography pictograms
Twelve 40×40 source icons in a 240×80 SVG. Exact source regions in
`game/art/cartography.json`, with center (20,20). Display around 24–40
physical px at a useful map zoom, nearest sampling. Scale selectively when
placing region symbols. Icons depict terrain features, cities, and landmarks;
they do not introduce new locations or gameplay. The map must use the real
native positions and world terrain/roads, not invented markers. In particular
cave/crossing are reserved for genuinely accessible locations and crossings.
Regenerate with `python tools/cartography_art.py`. Same shared pixel_canvas.
