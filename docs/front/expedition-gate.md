# Front gate • one actual local world

Godot 4.8 Control, isolated from simulation. Add it on a CanvasLayer, then call
setup(slots, population). Exactly 5 rows: occupied, name, job, level. The
existing save layer is the source of truth. No save files/online accounts
created by these controls. Button "Выбрать мир" reveals the selection; no second
fictional world. Selecting an empty slot shows real form with three classes,
1–20 Unicode-character names and case-insensitive duplicate rejection.
create_requested(slot,name,job) signals U. When U confirms creation, call
apply_slots(rows): the created slot remains selected; entering is a distinct
enter_requested(slot) action. show_error(text) retains fields and resumes
button. Population displays actual value supplied by U; no invented online
statistic.

Runtime art: original in-game canopy/characters/landmarks used for the menu
illustration, not a purported gameplay scene. Background generator
tools/front/gate_landscape.py (Pillow authoring only). Controls, text, focus,
errors and states are real runtime UI; no text/buttons baked into an image.
Responsive fit of a 1280×720 design canvas.

Verification in Godot 4.8: headless and actual OpenGL GUI harness, 3 separate
viewports visibly reviewed. Duplicate name, preserved form after failure,
real class/create signal, applied slot state, explicit entry, error retry.
The test data are not an actual saved game. Main persistence/integration is
validated separately by U. Add game/tests/front_gate_test.gd alongside the
front scripts and run Godot with --script res://tests/front_gate_test.gd.
