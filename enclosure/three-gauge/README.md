# Three-gauge clock enclosure

The gauge face, top, bottom, and two sides print together as one shell.
The screw-on back leaves the full cavity accessible for gauge installation
and wiring. For the first print, use the fit panel or the shell alone.

| Layout | Shell and cover footprint | Gauge arrangement |
| --- | --- | --- |
| [Horizontal](row/) | 242 × 104 mm | Hours, minutes, seconds from left to right |
| [Stacked](stacked/) | 174 × 134 mm | Hours left, minutes above seconds on the right |

The enclosure is 130 mm deep with the back installed. The shell is
127 mm tall in print orientation. Allow an additional 10 mm in both bed
directions for a 5 mm brim. The stacked layout fits the nominal
204 × 153 × 145 mm Zeus build volume with that brim.

## Bambu Lab X1 Carbon

Use the horizontal layout for the X1C. The 242 × 104 × 127 mm shell
fits the stock 256 mm bed profile at 100% scale. With a 5 mm brim,
reserve about 252 × 114 mm. Center the shell left to right and place
it clear of the front-left cutter exclusion zone. Leave space in front
of or behind the shell for the prime tower if using an AMS. Check the
brim and tower positions in Bambu Studio's sliced preview.
[Bambu Studio X1 Carbon 0.4 mm profile](https://github.com/bambulab/BambuStudio/blob/master/resources/profiles/BBL/machine/Bambu%20Lab%20X1%20Carbon%200.4%20nozzle.json)

With the 0.4 mm nozzle, start with the X1C 0.20 mm Standard preset and
four wall loops. Load the horizontal Call Me Trimtab fit panel and its
matching message insert as one multipart object. Assign the text to
the second filament and check the first three layers in Preview.
Use the same settings for the full shell once the gauges and lettering
check out. Print the rear cover on a separate plate when needed.

## Fit panel and mounting

Print the selected layout's `fit_panel.stl` first, at actual size.

- **Baomain 65C5, 0–15 V.** The manufacturer's opening is Ø68.5 mm and
  listed overall depth is 46 mm. The model adds 1.0 mm of diametral
  print clearance (including the later physical-fit allowance) for a Ø69.5 mm opening. The 88.9 mm bezel outline is
  a layout allowance from the prior prototype. Transfer and drill the
  actual voltmeter mounting pattern on the fit panel before committing
  to the shell. [Baomain product specifications](https://baomain.com/products/65c5-dc-0-15-v)
- **TOMZN 85C1 microammeters.** The starting geometry uses a 64 × 56 mm
  bezel, a centered Ø50.5 mm printed opening, and two Ø3.4 mm fastener
  holes 52 mm apart and 14.5 mm below the opening center. These come from
  published 85C1-family geometry with print clearance. Check both TOMZN
  units against the panel because the reference drawings come from other
  manufacturers. [People Electric 85-series drawing](https://www.people-electric.com/uploads/Installation-Type-Panel-Meter.pdf#page=3)
  · [Tengen 85-series installation drawing](https://www.tengenglobal.com/public/uploads/files/20231127/7beb8005acd54c26f8b6a9e844f41f16.pdf#page=1)

Measure any voltmeter fastener centers from the lower-left of the face
as viewed while reading the clock. Add them to `meter_screws` in
`clock.scad` and re-export, or transfer and drill them on the shell.

## Printing and assembly

1. Print the shell gauge-face down. When ready to close the enclosure,
   print the back flat. Start with 0.2 mm layers and four perimeters.
   The shell walls and rails are designed to print without supports.
2. Install the gauges from the front. Secure the electronics to an internal
   mount after checking the actual board, terminal, and cable clearances.
   The prototype has a 16 × 10 mm USB cable pass-through. Board mounts and
   cable strain relief depend on the hardware arrangement.
3. Fit the rear cover with four M3 × 10 mm thread-forming screws suitable
   for printed plastic. Check the 2.5 mm pilots before tightening.

Open `clock.scad` in OpenSCAD and select `layout` and `part` in the
Customizer. Use `shell` for the one-piece body with open gauge cutouts.
Use `assembly` to inspect the shell with the cover in place.
Export individual parts after F6 rendering.

## Custom front message

Set `message` in OpenSCAD to a single line of text. The model centers it
below the gauges and reduces the font size for longer messages. The
standard shell files have a blank face. Short messages preserve thicker
strokes that are easier to print.

For a flush, two-color face, export `shell` and `message_insert` with
identical message and layout settings. Import both STLs into the slicer
as parts of one object, preserving their relative coordinates. Assign
the insert to the second filament. Both start on the bed, with the
default 0.6 mm inlay covering the first three 0.2 mm layers. Check in
the sliced preview that each letter resolves and the parts stay aligned.
You can also export `fit_panel` with the message to test the inlay before
printing the full shell.

## Removable wedge stand (new default)

The enclosure has three sets of recessed underside sockets, each taking
an identical full-depth wedge rail with two locating keys. The two outside
rails are the normal configuration; a third center rail is optional. This
replaces the hinged kickstand with the inverse of the Think sign's wedge
idea: raise the front of the clock rather than the back, using flat-bottomed
interchangeable supports. The case face leans backward while the broad wedge
bases sit flat on the desk. No hinge, pin, fastener or rear foot is needed.

- Set `stand="wedge"` (default) and export `part="shell"`.
  Set `part="wedge"` and choose `wedge_angle` (0°, 7.5°, or 15° prototype
  options). Print two or three identical rails, rather than mixing angles.
- Each rail is 22 mm wide and 107 mm long; its rear height is 5 mm.
  Front heights are approximately 5, 19.1 and 33.7 mm respectively.
  The 7 × 12 × 4 mm locating tabs have 0.4 mm XY and depth clearance.
  Interior bosses enclose the sockets: they do not expose wiring.
- Print `part="wedge_fit"` and a wedge to check key fit before committing
  to a full shell. Rails print flat, and sockets print with the face-down
  shell. Tune `slot_clearance` for the printer. Seat the keys completely.
  Friction fit is provisional; lift the clock by its enclosure, not its wedges.
- Preview with `part="wedge_assembly"` and `wedge_count=2` or `3`.
  Validate rocking, retention, center of gravity, and cable/terminal and board
  clearance with the actual loaded enclosure. These are unqualified prototypes.
- Dot's Dec 29 meter note: matching 64 × 56 mm 85C1-style gauges can
  be modeled with `meter_style="matching_85c1"`. The default remains the
  existing mixed voltmeter/microammeter layout. Confirm every actual meter's
  body and fastener geometry. 85C1-family samples are specified for vertical
  mounting; compare zero and calibrated readings at 0°, 7.5°, and 15° before
  selecting a production angle. Do not assume that tilt preserves accuracy.

The earlier STL/3MF exports below are archived legacy builds without these
sockets. Use the new [wedge exports](wedge/) or regenerate from `clock.scad` instead of pairing the new
rails with the old shell. The existing rear and fit-panel geometry are unchanged
for the mixed-meter layout.

## Legacy underside kickstand

For existing prints, set `stand="legacy_kickstand"` for an unslotted shell. The legacy stand fits both shells and mounts directly under the front. The back
cover can be left off while testing. Choose `kickstand_open` or
`kickstand_folded` to preview it. The printable parts are shared between
layouts.

- Print `kickstand_mount.stl`, `kickstand_leg.stl`, and
  `kickstand_feet.stl` in their exported orientations.
- Center the bracket on the underside with its front edge 9 mm behind
  the gauge face and the leg pointing rearward when folded. Use the
  two Ø3.4 mm bracket holes as a template to drill the bottom wall.
  Use M3 through-bolts with washers and locking nuts. Check gauge and
  wiring clearance before drilling.
- Install a smooth 3 mm hinge pin with retained ends. The lugs span
  58.8 mm end to end. The leg folds underneath and stops against the
  bracket at 42° of rotation. The prototype pivots freely and has no
  folded latch.
- Attach the two rear feet near the rear edge of the shell with thin
  double-sided tape. Set the rear edge of each foot 4 mm forward of the
  open rear rim. They level the shell when the leg is folded and provide
  rear support when it is open. The nominal deployed tilt is about
  13° from vertical. Check for rocking and verify the gauge readings
  with the clock loaded and tilted.

The [Call Me Trimtab](call-me-trimtab/) exports include a shell, fit
panel, and matching text insert for each three-gauge layout. Use the
insert from the same folder as the shell or fit panel. The standard rear
cover from that layout also fits the personalized shell.

### X1C project and print handoff

Open the [Call Me Trimtab X1C project](call-me-trimtab/row/Call%20Me%20Trimtab%20-%20X1C.3mf)
in Bambu Studio. The horizontal shell and its lettering are one object
with two parts. The project uses filament 1 for the shell and filament 2
for the lettering. It starts with the X1C 0.4 mm profile, two PLA Basic
presets, textured PEI, and 0.20 mm layers. Match the plate and filament
presets to the printer before slicing. Check the first layers and prime
tower in Preview. Map filaments 1 and 2 to AMS A1 and A2 in the send
dialog if those are the physical slots holding your colors.

For agent-assisted submission on macOS, export the sliced plate as
`.gcode.3mf` and run the following from the repository root.

```sh
python3 scripts/stage_bambu_print.py "/path/to/Call Me Trimtab.gcode.3mf"
```

The command hands the file to Bambu Connect. Use the app to select the
printer, confirm the bed and AMS mapping, and send the job. Add
`--dry-run` to inspect the handoff without opening the app.
[Bambu Connect documentation](https://wiki.bambulab.com/en/software/bambu-connect)
