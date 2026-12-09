# Image prompts for Nano Banana (or any image model)

Written for you, to generate pictures of the Aero Mouse for the README, a portfolio or a presentation.

## Read this first

- **Image models do not know your wiring.** They invent pin labels, wires and text. Use these prompts for *how it looks* (hero shots, mood, product renders). For anything that must be correct (pin maps, breadboard layout, schematic) use the diagrams in [img/](img/), which are drawn from the real design.
- **Ask for no text, then add labels yourself.** Generated lettering is usually misspelled. Every prompt below says "no text" except where a short word on the OLED is the point.
- **Attach a reference image when a prompt says so.** The PNGs in [img/png/](img/png/) work well as reference: the model copies the layout but redraws the style.
- **Iterate in small steps.** Generate, then ask for one change at a time ("make the pod smaller", "warmer light"). Keep the style block identical across the set so the images look like one family.
- **Check anatomy and the glove.** Hands and stitched fabric are where models fail. Regenerate until the thumb is on the correct side (left, looking at the back of a right hand) and there are five fingers.

## Style block (paste at the end of every prompt)

> Clean modern product-photography look, soft diffused studio light from the upper left, subtle shadows, shallow depth of field, neutral warm-grey background, muted palette with small accents of teal and orange, crisp detail, 4k, no text, no logos, no watermark.

## Avoid block (paste after the style block, or into the negative-prompt field if there is one)

> Avoid: extra or missing fingers, melted hands, garbled text or letters, brand logos, cluttered background, harsh flash, cartoon style, wires going nowhere, glowing neon, fantasy sci-fi armour.

---

## 1. Hero shot: the glove on a hand
**Aspect ratio:** 3:2 landscape

> A right hand seen from the back, resting on a dark walnut desk, wearing a slim black stretch fabric glove. On the back of the hand sits a small rounded rectangular matte-white pod about the size of a matchbox, held by a thin wrist strap. The pod has a tiny black OLED window on its top face showing two short words in white (a large word on the left and a percentage on the right). Thin conductive-thread seams run along the fingers to small silver-grey fabric patches at each fingertip. The thumb is touching the index fingertip in a gentle pinch. A laptop with a blurred desktop wallpaper is softly out of focus behind. Natural, believable hand with five fingers.

Add the style block and avoid block.

## 2. Exploded view of the pod
**Aspect ratio:** 4:5 portrait
**Reference to attach:** `png/06-pod-stackup.png`

> An exploded technical product render of a small wearable electronics pod, floating components stacked vertically with even gaps. From top to bottom: a translucent white 3D-printed lid with a rectangular window, a thin black 0.91-inch OLED screen module, a tiny dark-grey microcontroller board with a USB-C port on its left edge, a small green perfboard carrying two small breakout boards and a row of header pins, a flat rectangular lithium-polymer battery in a golden wrapper, and a matte white base with a small round coin-shaped vibration motor stuck underneath. Thin faint guide lines connect the layers. Plain light-grey seamless background, soft shadow beneath. No text, no arrows.

## 3. Bench photo: Stage 2, the contact simulator
**Aspect ratio:** 3:2 landscape
**Reference to attach:** `png/03-breadboard-layout.png` (use it only for the general arrangement)

> Top-down photograph of an electronics workbench. A large white breadboard with a small dark microcontroller board plugged into its left end, a bundle of colourful jumper wires (green, red, black, blue, yellow) running neatly across it, five small through-hole resistors lined up in a row, and a second small mini breadboard above it carrying five round red tactile buttons in a row, connected to the main board by five green wires. A USB-C cable leaves the left edge. A digital multimeter and a small pair of side cutters lie at the edge of the frame. Warm desk lamp light, slight shadow, believable real-world clutter but tidy.

## 4. Flat-lay of all the parts
**Aspect ratio:** 1:1 square

> A neatly arranged flat-lay on a pale grey surface, every item evenly spaced with generous margin: one tiny black microcontroller board with a USB-C port, one flat lithium-polymer battery, one small OLED screen strip, two small square breakout boards with header pins, one tiny round vibration motor, a handful of resistors and small black diodes, a spool of thin silver conductive thread, two small squares of silver conductive fabric, a coil of thin coloured wire, a black stretch glove folded in the corner, and a 3D-printed white enclosure shell. Photographed from directly above, soft even light.

## 5. Macro: sewing a fingertip contact
**Aspect ratio:** 4:3 landscape

> Extreme close-up macro photograph of the fingertip of a black stretch glove. A small rounded square of silver-grey conductive fabric is stitched onto the fingertip with fine metallic thread in neat small stitches. A hair-thin insulated wire runs from the patch along the finger seam. Visible fabric weave, shallow depth of field with the background softly blurred. No hand shown inside the glove, just the glove resting on a table.

## 6. Gesture storyboard (4 panels)
**Aspect ratio:** 16:9 wide

> A clean four-panel storyboard in a single row, flat illustration style with soft shadows and a limited palette of charcoal, teal and orange on a warm off-white background. Each panel shows a right hand in a black glove from the side. Panel one: index and middle fingertips pressed together, a faint motion trail showing the hand sweeping left. Panel two: thumb pinching the index finger, a small click ripple at the fingertip. Panel three: thumb pinching the middle finger, a double ripple. Panel four: thumb tapping the little finger, three small concentric dots suggesting a mode change. Simple consistent line weight, no text.

## 7. The OLED states
**Aspect ratio:** 3:1 wide strip

> Three close-up product shots side by side of the same tiny black rectangular OLED display (wider than tall, ratio 4:1) set in a white plastic frame, each lit in crisp white pixel-font characters. Left screen: a large word at the top left and two dashes with a percent sign at the top right, the words "NO LINK" in small letters at the bottom left, a small empty battery outline at the bottom right. Middle screen: a large word on the left, "87%" on the right, "READY" in small letters at the bottom left, a mostly full battery outline at the bottom right. Right screen: a large word on the left and "12%" on the right in blinking style, "LOW BATTERY" in small letters at the bottom left, a nearly empty battery outline. Pixelated monospace look, a faint reflection on the glass.

Generated screen text is rarely exact. If it is wrong, ask for "blank screens with only the layout" and add the words yourself.

## 8. Isometric technical illustration
**Aspect ratio:** 16:9 wide
**Reference to attach:** `png/02-schematic.png`

> A clean isometric vector-style illustration on a white background of the internal electronics of a wearable pod: a dark microcontroller board in the centre, two small green breakout boards, a thin OLED strip, a coin vibration motor and a flat battery arranged around it, joined by neat orthogonal coloured traces (red, blue, yellow, green) running between them like a circuit-board map. Flat colours, thin dark outlines, subtle drop shadows, labelled with small icons only (no words). Reads like a modern engineering poster.

## 9. README banner
**Aspect ratio:** 3:1 very wide

> A wide minimalist banner. On the left, a soft charcoal-grey silhouette of a gloved hand with a small glowing teal dot on the back of the hand and thin teal arcs radiating out like Bluetooth waves toward the right. On the right, a clean empty space with a subtle faded desktop cursor arrow in orange. Smooth gradient background from deep navy at the left to warm off-white at the right, very subtle grid pattern. Plenty of empty space reserved for a title. No text.

## 10. In use: scrolling a presentation
**Aspect ratio:** 16:9 wide

> A presenter standing beside a large wall screen showing an abstract blurred slide, one arm slightly raised, wearing a slim black glove with a small white pod on the back of the hand. A thin motion blur trails the hand to suggest a swipe. Warm indoor light, modern conference room, the person shown from behind and slightly to the side so the face is not visible. Natural pose, five-fingered hand.

---

## If a result is wrong
| Problem | Fix |
|---|---|
| Fingers or thumb wrong | add "anatomically correct right hand, back of hand toward the camera, thumb on the left" and regenerate |
| Text on screens is garbled | ask for blank screens, add the text yourself |
| Pod looks like a smartwatch | add "a small flat rounded box, not a watch, no strap lugs, no clock face" |
| Wires look random | use the SVG diagrams for anything that must be accurate |
| Style differs between images | reuse the exact style block and the same reference image |
