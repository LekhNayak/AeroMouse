# Image prompts for Nano Banana (or any image model)

Written for you, to generate pictures of the Aero Mouse that show **your actual parts**, for the README, a portfolio or a presentation.

Prompt numbers are unchanged from the first version: **#2 is the exploded pod and #3 is the bench photo**. Both are now written around the exact parts in the [Exact parts table](BUILD_GUIDE.md), with part counts, positions and wire colours taken from [Diagram 3](img/03-breadboard-layout.svg) and [Diagram 6](img/06-pod-stackup.svg).

---

## 1. How to get your exact parts, not generic ones

An image model draws "a microcontroller board" from its imagination unless you show it the real thing. Two layers, use both:

1. **Reference photos (the strongest).** Photograph each real part once and attach the photos to the prompt. Nano Banana accepts several reference images per prompt (the limit depends on the version, so attach the ones that matter most). Tell it: *"Match the attached photos exactly for every part. Where the text and a photo disagree, the photo wins."*
2. **A parts lock in the text.** Each prompt below lists the real parts with size, count and key features, so the model has the facts even where a photo is blurry.

### Photo checklist (phone, plain background, parts flat, soft light)
| # | Photo | Why |
|---|---|---|
| 1 | XIAO nRF52840 Sense, top and bottom | colour, shield can, reset button, LEDs, pin pads |
| 2 | MAX17048 breakout, top | JST ports, header pads, LED, colour |
| 3 | DRV2605L breakout, top | same |
| 4 | OLED module, off and lit (run the firmware) | size, pin order, bezel, pixel colour |
| 5 | LiPo 503040 with plug and the protection board | pouch colour, plug type, wire colours |
| 6 | LRA motor | size, lead colour |
| 7 | Slide switch, tactile button, one 1 kΩ resistor, one TVS diode | the small parts |
| 8 | Your breadboards (830-point and mini) | colour and rail markings |
| 9 | The glove and the conductive fabric | texture and colour |
| 10 | [img/png/03-breadboard-layout.png](img/png/03-breadboard-layout.png) | layout reference for #3 |
| 11 | [img/png/06-pod-stackup.png](img/png/06-pod-stackup.png) | stack reference for #2 |

Keep the same set of photos attached for the whole series so every image uses the same parts.

> **Assumption to check.** For the two breakouts I used the **Adafruit** MAX17048 and DRV2605L boards because they are documented. If you bought another brand, change the cards below to match your photos.

---

## 2. Parts lock (paste into any prompt that shows hardware)

> **PARTS LOCK. Draw these exact parts and nothing else. Match the attached reference photos exactly; where the text and a photo disagree, the photo wins.**
>
> **A. Microcontroller:** one Seeed Studio XIAO nRF52840 Sense, a tiny board 21 mm × 17.8 mm (about the size of a thumbnail). One short end carries a silver USB-C port; both long edges carry a row of 7 small gold pads (14 in total). The board shows a small reset button and tiny LEDs near the USB-C end. Colour and details as in the photo.
>
> **B. Fuel gauge:** one MAX17048 breakout (Adafruit type), 25.7 mm × 20.3 mm, and the tallest part in the whole stack at about 7 mm because of **two white JST-PH battery sockets** on it; plus **two small white STEMMA QT sockets**, one green "on" LED, and a row of solder pads or header pins labelled VIN, Bat, GND, SCL, SDA, INT, QStart.
>
> **C. Haptic driver:** one DRV2605L breakout (Adafruit type), 25.8 mm × 17.8 mm, about 4.6 mm tall, with **two small white STEMMA QT sockets**, one green "on" LED, a row of header pins (VIN, GND, SCL, SDA, INT) and two solder pads for the motor (+ and −).
>
> **D. OLED:** one 0.91-inch 128 × 32 pixel OLED module, a long thin PCB about 38 mm × 12 mm with a black glass screen, a four-pin header on one short end, white pixels.
>
> **E. LRA motor:** one flat round coin-type linear resonant actuator, about 10 mm across and 3.5 mm thick, with two thin insulated leads.
>
> **F. Battery:** one flat 3.7 V 600 mAh lithium-polymer pouch cell, type 503040, about 5 mm × 30 mm × 42 mm, with a small protection board at the lead end, two thin wires (red and black) and a small white JST plug.
>
> **G. Small parts:** one small black SPDT slide switch; five 1 kΩ axial resistors (beige body, bands brown-black-red-gold); five small black TVS diodes; one 8-pin 2.54 mm header.
>
> **H. Test parts (bench shots only):** one 830-point white breadboard with red and blue rail stripes; one mini breadboard; five 6 mm tactile buttons (black base, round red cap); solid-core jumper wires in red, black, blue, yellow, green and orange.

---

## 3. Style blocks

**STYLE-PHOTO** (paste at the end of photographic prompts)
> Professional product photography, soft diffused studio light from the upper left with a faint rim light from behind, gentle shadows, shallow depth of field, accurate colour, sharp focus on the parts, neutral warm-grey background, muted palette with small accents of teal and orange, 4k, high detail, no text, no logos, no watermark.

**STYLE-TECH** (for renders and illustrations)
> Clean modern technical illustration, flat colours with subtle gradients, thin dark outlines, soft drop shadows, white or very light grey background, consistent line weight, no text, no logos, no watermark.

**AVOID** (paste after the style block, or in the negative-prompt field)
> Avoid: extra or missing fingers, melted hands, garbled text or letters, invented brand logos, generic Arduino or Raspberry Pi boards, wrong parts, extra components, duplicated parts, wires going nowhere, cluttered background, harsh flash, cartoon look, neon glow, fantasy sci-fi armour.

---

## 4. The prompts

### 1. Hero shot: the glove on a hand
**Aspect ratio:** 3:2 landscape. **Attach:** photos of the glove, XIAO, OLED. **Style:** STYLE-PHOTO.

> A photorealistic close-up of a right hand seen from the back, resting on a dark walnut desk, wearing a slim black stretch-fabric glove. On the back of the hand sits a compact rounded-rectangle pod in matte white 3D-printed plastic with fine visible layer lines, about 58 mm by 44 mm and about 22 mm thick (slightly larger than a matchbox), held by a thin dark hook-and-loop wrist strap. The pod's top face has a small rectangular window with a black 0.91-inch OLED showing, in crisp white pixel letters, a large word on the left and a percentage on the right, with a small battery icon at the bottom right. On one end facing the wrist there is a small USB-C opening. Hair-thin conductive-thread seams run from the pod along each finger to small silver-grey fabric patches on the fingertips, and one larger silver-grey patch on the thumb tip. The thumb is gently pinching the index fingertip. Behind, a laptop with a blurred bright screen is softly out of focus. Anatomically correct hand with five fingers, the thumb on the left side of the frame, natural skin tone and relaxed pose. Camera: 85 mm lens look, f/2.8, eye-level, slightly from the wrist side.

### 2. Exploded view of the pod (exact parts)
**Aspect ratio:** 4:5 portrait. **Attach:** photos 1 to 7 and [img/png/06-pod-stackup.png](img/png/06-pod-stackup.png). **Style:** STYLE-PHOTO (or STYLE-TECH for a cleaner look). **Paste:** PARTS LOCK cards A to G.

> A photorealistic exploded-view render of the Aero Mouse wearable pod: every component floating in the air, stacked on one vertical axis with equal gaps of about one component thickness, parallel to the ground, seen from a three-quarter view from above (camera elevated about 30 degrees, rotated slightly to the left), 85 mm lens look, on a seamless light-grey studio background with a soft floor reflection and a soft contact shadow. Fine dotted vertical guide lines run down through the stack. The USB-C end of every part points to the **right** of the frame. Layers from top to bottom:
>
> 1. **Lid:** a rectangular 3D-printed shell lid in matte white, about 58 mm by 44 mm, rounded corners, fine layer lines, with a rectangular window about 30 mm by 11 mm cut near the centre and a small notch on the right edge for the USB-C port.
> 2. **OLED:** the 0.91-inch 128 × 32 OLED module (card D) with a black glass screen lit white, showing a large word on the left and a percentage on the right, and its four-pin header at one end with four short thin wires (red, black, yellow, blue) trailing downward.
> 3. **The electronics layer, all on one small perfboard** (a tan or green board with a grid of copper-ringed holes), arranged flat side by side: the XIAO nRF52840 Sense (card A) with its USB-C port on the right edge; the MAX17048 board (card B) showing its two white JST-PH sockets and two STEMMA QT sockets; the DRV2605L board (card C) showing its two STEMMA QT sockets; a row of five small beige 1 kΩ resistors beside five small black TVS diodes near the XIAO; one black 8-pin header on the left edge; and the small black slide switch near the lower right. Short coloured jumper wires between them: red for power, black for ground, blue for data, yellow for clock.
> 4. **Battery:** the flat 600 mAh 503040 lithium-polymer cell (card F) with its red and black wires running to the slide switch and a small white JST plug lying beside the gauge board.
> 5. **Base:** a matte white 3D-printed base plate with two small loops for the wrist strap at the sides, and, floating beneath it, the round coin LRA motor (card E) with two thin leads, pressed against the underside.
>
> Exactly one of each part: one XIAO, one MAX17048 board, one DRV2605L board, one OLED, one battery, one LRA, one slide switch, five resistors, five TVS diodes, one 8-pin header. No other components. No text, no arrows, no labels.

### 3. Bench photo: Stage 2, the contact simulator (exact parts)
**Aspect ratio:** 3:2 landscape. **Attach:** photos 1 to 8 and [img/png/03-breadboard-layout.png](img/png/03-breadboard-layout.png). **Style:** STYLE-PHOTO. **Paste:** PARTS LOCK cards A to H.

> A photorealistic photograph of an electronics workbench, shot from above at a tilt of about 55 degrees with a 35 mm lens look, warm desk-lamp light, a matte dark-grey work mat, believable but tidy. Match the attached layout diagram for the arrangement.
>
> **Main breadboard (centre of frame):** a white 830-point breadboard with a red stripe and a blue stripe along each long edge. The XIAO nRF52840 Sense (card A) is plugged in near the **left** end, straddling the centre channel, its USB-C port pointing left and a black USB-C cable leaving the left edge toward the camera's left. From the XIAO, a short **red** wire and a short **black** wire run to the top red and top blue rails. **Five green jumper wires** arch along the lower side of the board from the XIAO's lower pins in nested curves (the longest wire on the outside) to five columns to the right of the XIAO. In those five columns sit **five beige 1 kΩ resistors** (bands brown-black-red-gold) standing upright across the centre channel in a neat row. A short **blue** wire and a short **yellow** wire run from the XIAO's two neighbouring pins down to the bottom two rails.
>
> **Mini breadboard (above the main one):** a small white mini breadboard sitting above it, carrying **five round tactile buttons** (black 6 mm base, red cap) in a neat row. Five green wires rise from the five resistor columns straight up to the mini board, one to each button, and five short black wires connect the buttons' other sides to the mini board's top rail. One longer black wire runs from the main board's ground rail up to the mini board.
>
> **Modules on the desk below the board**, not plugged in but wired with short jumper wires that rise straight up into the main board: the 0.91-inch OLED module (card D) lit and showing a large word and a percentage; the MAX17048 board (card B) with the red-and-black LiPo cell (card F) plugged into one of its white JST-PH sockets; the DRV2605L board (card C) with the round coin LRA (card E) lying beside it on two thin leads. Wire colours: red to the top red rail, black to the top blue rail, blue to the bottom-blue rail, yellow to the bottom-yellow rail. A small black slide switch hangs off the battery lead.
>
> **At the edges:** a digital multimeter with red and black probe leads, a small pair of side cutters, a spool of solder. Nothing else on the table. Exact part counts: one XIAO, five resistors, five buttons, one OLED, one MAX17048 board, one DRV2605L board, one LRA, one battery, one slide switch.

#### 3b. The same bench, one stage at a time
Use prompt 3 as the base, then keep **only** what the stage includes. Attach the same photos so the parts stay identical across the series.

| Stage | Include | Remove everything else |
|---|---|---|
| 1 | main breadboard, XIAO, USB-C cable, the red and black power wires | resistors, buttons, mini board, all modules |
| 2 | stage 1 + five resistors, five green wires, mini breadboard with five buttons, black wires | modules, battery |
| 3 | stage 2 + OLED with its four wires (red, black, yellow, blue) and the blue and yellow wires from the XIAO to the bottom rails | haptic, gauge, battery |
| 4 | stage 3 + DRV2605L and the LRA | gauge, battery |
| 5 | stage 4 + MAX17048 board, LiPo plugged into it, slide switch | nothing |

Add this line to each: *"This is Stage N of the build. Show exactly the parts listed for this stage and nothing from later stages."*

### 4. Flat-lay of all the parts (exact)
**Aspect ratio:** 1:1 square. **Attach:** photos 1 to 9. **Style:** STYLE-PHOTO.

> A neatly arranged flat-lay photographed straight from above on a pale grey surface, every item evenly spaced with generous margin and its own soft shadow, aligned to an invisible grid. Arranged in three rows. Top row, left to right: the XIAO nRF52840 Sense (a tiny board with a silver USB-C port), the MAX17048 breakout with its two white JST-PH sockets, the DRV2605L breakout, the long thin 0.91-inch OLED module with a lit screen. Middle row: the flat 600 mAh lithium-polymer cell with its red and black wires and white plug, the coin LRA motor with its thin leads, the small black slide switch, a strip of loose header pins, an 8-pin header. Bottom row: a neat line of five beige 1 kΩ resistors, five small black TVS diodes, five 6 mm tactile buttons with red caps, a spool of silver conductive thread, two small squares of silver-grey conductive fabric. At the right edge a folded black stretch glove and the white 3D-printed shell (lid and base side by side). Parts must match the attached photos exactly. Exactly one of each single part. No text.

### 5. Macro: sewing a fingertip contact
**Aspect ratio:** 4:3 landscape. **Attach:** photos 9 and 7. **Style:** STYLE-PHOTO.

> An extreme close-up macro photograph (100 mm macro lens look, f/4) of the index fingertip of a black stretch glove lying on a table. A small rounded rectangle about 12 mm by 12 mm of silver-grey conductive fabric is stitched onto the fingertip with fine metallic conductive thread in small even stitches. A hair-thin silicone-insulated lead in white runs from the patch along the finger seam, held down with tiny zig-zag stitches of the same thread. Visible fabric knit, tiny fibres, slight sheen on the conductive fabric. On the side of the finger a second narrow patch about 3 mm by 12 mm is stitched. Background softly blurred charcoal fabric. No hand inside the glove.

### 6. Gesture storyboard (4 panels)
**Aspect ratio:** 16:9 wide. **Style:** STYLE-TECH.

> A clean four-panel storyboard in one row, flat illustration with soft shadows in a limited palette of charcoal, teal and orange on a warm off-white background. Each panel shows a right hand in a black glove seen from the back, small white pod on the back of the hand. Panel 1: index and middle fingertips pressed together, a faint curved motion trail showing the whole hand sweeping to the left. Panel 2: the thumb pinching the index fingertip, a small teal ripple at the contact. Panel 3: the thumb pinching the middle fingertip, a double teal ripple. Panel 4: the thumb tapping the little finger, three small dots in a row beside the hand. Consistent line weight, the thumb on the left in every panel, five fingers each. No text.

### 7. The OLED states
**Aspect ratio:** 3:1 wide strip. **Attach:** photo 4 (lit). **Style:** STYLE-PHOTO.

> Three close-up product shots side by side of the same 0.91-inch 128 × 32 OLED module (a long thin black display with a thin bezel, four pins at one end), each lit in crisp pixelated white characters on black. Left screen: a large word at the top left and two dashes with a percent sign at the top right; "NO LINK" in small letters at the bottom left; an empty battery outline at the bottom right. Middle screen: a large word at the top left, "87%" at the top right, "READY" at the bottom left, a mostly full battery outline at the bottom right. Right screen: a large word at the top left, "12%" at the top right, "LOW BATTERY" at the bottom left, a nearly empty battery outline at the bottom right. Monospace pixel font, a faint reflection on the glass, identical framing in all three.

Generated screen text is often wrong. If it is, ask for blank screens with only the layout and add the words yourself.

### 8. Isometric illustration of the internals (exact)
**Aspect ratio:** 16:9 wide. **Attach:** photos 1 to 6 and [img/png/02-schematic.png](img/png/02-schematic.png). **Style:** STYLE-TECH.

> A clean isometric illustration on a white background of the internal electronics of a wearable pod. In the centre, the tiny XIAO nRF52840 Sense with its silver USB-C port. To its right, the MAX17048 fuel-gauge board with two white JST-PH sockets and the DRV2605L haptic-driver board, both with white STEMMA QT sockets. Above them the long thin OLED strip. Below, the flat 600 mAh lithium-polymer cell with its red and black wires and a small black slide switch in the red wire. Under the pod, the round coin LRA motor. Neat orthogonal traces connect them: red for 3.3 V, black for ground, blue for data, yellow for clock, green for five signal lines running to the left toward a row of five tiny resistors and an 8-pin header. Parts must look like the attached photos. Flat colours, thin dark outlines, subtle drop shadows, reads like a modern engineering poster. Icons only, no words.

### 9. README banner
**Aspect ratio:** 3:1 very wide. **Style:** STYLE-TECH.

> A wide minimalist banner. On the left, a soft charcoal silhouette of a gloved right hand with a small glowing teal dot on the back of the hand and thin teal arcs radiating to the right like wireless waves. On the right, a clean empty area with a faded orange desktop-cursor arrow. Smooth gradient background from deep navy at the left to warm off-white at the right, very subtle dot grid. Large empty space reserved for a title. No text.

### 10. In use: moving through a presentation
**Aspect ratio:** 16:9 wide. **Style:** STYLE-PHOTO.

> A presenter standing beside a large wall screen showing an abstract blurred slide, one arm slightly raised, wearing a slim black glove with a small white pod on the back of the hand. A thin motion blur trails the hand to suggest a swipe. Warm indoor light in a modern conference room, the person shown from behind and slightly to the side so the face is not visible. Natural pose, five-fingered hand, 50 mm lens look.

---

## 5. After you generate: accuracy check

| Check | Fix if wrong |
|---|---|
| Counts match (1 XIAO, 1 gauge, 1 haptic, 1 OLED, 1 battery, 1 LRA, 1 switch, 5 resistors, 5 TVS, 5 buttons) | add "exactly one of each, no extra parts" and regenerate |
| USB-C faces the stated side | say "USB-C on the right edge" again and ask for that one change |
| The gauge looks like a generic board | re-attach photo 2 and say "copy this board exactly, including both white JST sockets" |
| The OLED text is garbled | ask for blank screens and add text yourself |
| Wires look random | the wiring diagrams in [img/](img/) are the accurate ones; use the render only for looks |
| Hands wrong | "anatomically correct right hand, back of hand toward camera, thumb on the left" |
| Style drifts between images | reuse the same style block, same reference photos, same seed or session |

**Edit instead of regenerating.** Nano Banana is good at targeted edits. Once an image is close, upload it and ask for one change: *"Keep everything exactly the same, but move the five resistors one column to the right"* or *"Keep the parts unchanged, make the background a darker grey."*

**Honest limit.** Even with photos, image models will drift on tiny details such as pin labels, silkscreen and wire routing. Use these images for how the project looks. For wiring, use the SVG diagrams.
