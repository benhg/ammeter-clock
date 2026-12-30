# First enclosure concept

Open `clock-box.scad` in OpenSCAD. Dimensions are millimeters. Set `part` to
`front`, `shell`, or `rear`, render with F6, then export each STL separately.
`assembly` is an inspection view, not a printable assembled STL.

The outside envelope is 180 × 104 × 130 mm (7.09 × 4.09 × 5.12 inches).
The front and rear are 3 mm thick. The cavity depth is 124 mm: about 48 mm
remains behind a 76.2 mm meter body, before terminal and wiring allowances.
Electronics placement and USB access still require a physical layout check.
The shell has no board mounting posts yet. Do not operate with a loose board.

Confirmed dimensions:

- Voltmeter bezel diameter 88.9 mm; mounting body diameter 69.85 mm.
- Ammeter bezel 63.5 × 57.15 mm; mounting body diameter 25.4 mm.
- Both meters approximately 76.2 mm behind the panel.

The meters' bezel centers align at mid-height, with 3.8 mm between bezels.
The ammeter mounting circle is provisionally 12.7 mm above its bezel bottom.
Measure that dimension and set `amp_circle_from_bottom` before final printing.
Screw positions are deliberately omitted because the supplied estimates do not
uniquely locate the holes. Transfer the actual holes to the test panel or add
measured positions to the model. Verify screw-head and bezel clearances.

Print `fit_panel` first: it is the full front panel, requiring much less material
than the shell. Holes have 0.5 mm added diametral clearance. Check body fit,
mounting hardware reach through the 3 mm panel, and circle position. Adjust the
clearance to suit your printer. This is a provisional concept, not a verified fit.

The ammeter rear body measures 38 mm across its protrusions. The opening is
38.5 mm including the standard 0.5 mm diametral clearance, using a 12.6 mm
`amp_protrusion_allowance` above the nominal 25.4 mm circle. Verify fit and
mounting-screw clearance on the test panel before final assembly.

Print covers flat. Print the shell with its open end on the bed; its straight
walls and corner rails need no designed support. Suggested starting settings:
0.2 mm layers, four perimeters, and 15–20% infill. The 180 × 104 mm footprint
needs bed margin for a brim. Use eight M3 × 10 mm screws with suitable heads;
the 2.5 mm pilot holes are provisional for screws threading directly into plastic.
Do not overtighten. Confirm pilot sizing in scrap material.

The rear has a rounded 16 × 10 mm USB-C cable pass-through, centered horizontally
and 20 mm above the bottom. Check the actual molded cable plug fits before
printing; adjust `usb_w` and `usb_h` if needed. This is a cable opening, not a
panel-mounted USB socket or strain relief. External setting-button holes,
board posts, and any ventilation should follow the internal hardware arrangement.

## AIO Zeus print layout

The manufacturer specifies a 204 × 153 × 145 mm build volume. Print one part
at a time, with the 180 mm side along the 204 mm bed direction. Covers print
flat (180 × 104 × 3 mm); the shell prints open end down (180 × 104 × 124 mm).
A 5 mm brim fits within the nominal bed envelope. Import STLs at 100% in mm;
do not scale the parts, because the meter openings must retain their sizes.
The smaller enclosure still needs a physical check of the electronics and cable
bend space. The rear USB opening remains provisional pending selection of a
flush panel socket and its mounting dimensions.

For the current three-gauge enclosure, see [three-gauge/README.md](three-gauge/README.md).
