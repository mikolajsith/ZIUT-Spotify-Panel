# R1 enclosure assembly

## Before printing

The [fit template](../hardware/enclosure/fit-template.pdf) has two A4 sheets. Print at actual size, 100%, without fit-to-page. Check the 100 mm ruler with a physical ruler. Compare the screen opening, mounting hole centers, connector location, cable bend and board support areas against your parts.

Nominal assembly: 168 mm wide, 113.2 mm deep, 88.8 mm tall without feet. With 9 mm feet, height is approximately 97.8 mm. The front tilt is 25° from vertical. Allow extra space for the USB plug and cable behind the unit.

## Print list

Print one of each STL in the supplied orientation. Dimensions below describe the print-coordinate bounding box, which can differ from installed dimensions.

| Part | Size (mm) | Recommended material | Layer height |
| --- | --- | --- | --- |
| 01 Body | 168 × 126.98 × 99.69 | Black PETG | 0.2 mm |
| 02 Back | 168 × 88.82 × 49.2 | Black PETG | 0.2 mm |
| 03 Clamp | 14 × 36.5 × 4.4 | Black PETG | 0.2 mm |
| 04 Clamp | 14 × 36.5 × 4.4 | Black PETG | 0.2 mm |
| 05 RGB Bridge | 20 × 56 × 15.2 | Black PETG | 0.2 mm |
| 06 Diffuser | 46 × 58 × 1 | Translucent PETG | 0.2 mm |
| 07 Knob | 35.97 × 35.97 × 18 | Black PETG | 0.1 mm |

Four perimeters and about 25% infill are the reference print settings. Use solid material around fastener holes. Inspect supports for the RGB opening, rear PCB stops and knob nut pocket. Keep the nut pocket and screw access clear. For the diffuser, use solid translucent layers. A cut 46 × 58 × 1 mm translucent sheet with two Ø4 mm holes spaced 46 mm along the long axis is an alternative.

Do not print the entire STEP assembly as a single piece; it is for CAD inspection. The STEP coordinates describe the assembled position, while STLs are positioned for printing. Do not scale the enclosure to fix one misaligned feature.

## Fasteners and tools

| Qty | Item | Use |
| ---: | --- | --- |
| 4 | M3 × 6 socket button-head screws | LCD PCB |
| 8 | M3 × 12 socket button-head screws | Four PCB clamp screws, four cover screws |
| 2 | M3 × 10 socket button-head screws | RGB bridge and diffuser |
| 1 | M3 × 12 flat-point set screw | Knob |
| 1 | M3 hex nut, approx. 5.5 × 2.4 mm | Knob nut pocket |
| 4 | Adhesive rubber feet, Ø16 × 9 mm | Bottom clearance |
| 1 | Insulating double-sided foam tape, 18 × 16 × 1.5 mm | RGB board |

Use ISO 7380-1 or similar button heads where appropriate, the original encoder washer and nut, a short 2 mm hex key and an M3 × 0.5 finishing tap. The enclosure has 14 pilot holes for M3 threads. Do not use longer screws in the LCD bosses.

## Assembly sequence

1. **Prepare the threads.** With USB disconnected, remove supports, burrs and swarf. Tap the Ø2.7 mm pilot holes carefully by hand. LCD bosses are only about 5.2 mm deep. A 6 mm screw through the approximately 2 mm PCB engages about 4 mm of thread.
2. **Fit the display and encoder.** Orient the LCD connector to the right as seen from the front. Seat its PCB on four bosses and lightly tighten four M3 × 6 screws diagonally. Avoid pressure on the glass. Insert the EC11 from behind, then fit its washer and nut from the front while holding its body.
3. **Mount underglow.** Attach the flat back of the LED board to part 05 using the insulating foam tape. LEDs face the desk. Route soldered wires to the side. Insert the bridge from inside, attach part 06 from below with two M3 × 10 screws. Place feet roughly 17 mm from each side, and 18 and 94 mm from the front lower edge of the body.
4. **Mount the electronics.** Place the short edges of the 60 × 40 perfboard on the four pads in the rear cover. Its connector faces the rear slot. Position clamps 03 and 04 with cutouts inward and stepped sides outward/downward. Start four M3 × 12 screws loosely. Align USB with an unplugged connector; tighten gently without trapping solder joints or wires.
5. **Install the knob.** Slide the nut into the rectangular pocket underneath part 07, align its flats, and insert the set screw from the side. Retract its tip before sliding the knob over the 6 mm split shaft. Leave a 2 mm front gap and tighten against a solid side of the shaft, away from the split. Confirm full switch travel and free rotation.
6. **Close and test.** Remove USB, route LCD wires in a broad bend and slide the cover straight into place without pulling it in with screws. If it resists, remove it and reroute wires. When flush, install four M3 × 12 cover screws. Verify USB fit, screen readability, switch travel and RGB diffusion. If the knob rubs during a press, increase the resting gap by 0.5 mm.

| Internal mounting | Knob |
| --- | --- |
| ![Board mount](../assets/board-mount.png) | ![Knob assembly](../assets/knob.png) |

## Digital verification and assumptions

The original R1 CAD was checked for seven closed, connected, consistently oriented STL meshes and seven valid component solids. The STEP assembly contains seven solids. The nominal clearance checks were:

| Pair | Nominal gap |
| --- | --- |
| LCD glass to inner bezel | 0.8 mm normal to front |
| LCD cable envelope to back support | 1.54 mm |
| PCB solder joints to support | 1.1 mm |
| Side PCB cable passage | 1.34 mm |
| RGB bridge to rear support | 6 mm |
| 12 × 6 mm USB plug to rear opening | 3 mm minimum |
| Knob to front | 2 mm at rest, 0.5 mm after modeled 1.5 mm press |

Thirteen cover positions over the last 48 mm of closure were checked against simplified component envelopes. These checks are digital. The design assumes a 14 mm-wide LCD cable bundle, USB center 22.5 mm from the perfboard's left edge and 5 mm above its surface, 91 × 49 mm LCD hole spacing, 75.4 × 50.4 mm inner opening, and flat tape space on the LED board. FDM tolerances, actual cable stiffness, connector bodies, solder peaks and button travel are hardware-specific.

## Regenerating CAD

Use Python 3.12 with CadQuery 2.7.0, NumPy and SciPy. Copy the files `source/model.py` and `source/quality.py` to an empty working directory. Run `python model.py`, followed by `python quality.py`. Output is written to `EC11_R1/STL` and `EC11_R1/STEP`. Part names in exported geometries may retain the original CAD naming. Geometry is unchanged from the supplied R1 files.

The optional diagram and fit-template generators use ReportLab and the Inter Regular/Bold font files. Set the environment variable `ZIUT_FONT_DIR` to a directory containing `Inter_400Regular.ttf` and `Inter_700Bold.ttf`. Run each generator from the appropriate output directory; the finished PDFs are already supplied.
