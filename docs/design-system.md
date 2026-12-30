# Glacier Aqua design system

See the [installed gallery and test record](phase-3-review.md).

Use the [reference index](../assets/references/README.md) for the 10.6 era. Treat these dimensions as initial design targets.
Use logical pixels. Begin with 13 px Noto Sans, a 4 px spacing unit, 8 px margins, a 22 px menu and 22 px controls.
Use compact silver chrome, fine texture, a defined lower edge and restrained shadows. Keep saturated color for actions and selection.
Keep the colored window controls on the left. Use tooltips and distinct symbols for close, minimize and zoom.
Use original vector artwork with highlights, material detail and legible silhouettes. Use an open cursor family.

## Phase 3 sequence

1. Define shared colors, metrics, typography, motion and icon sizes. Include Aqua and Graphite palettes.
2. Build a Qt Widgets gallery with keyboard control and a state selector. Save reference captures before style changes.
3. Compare a Kvantum prototype with a Qt proxy style. Check text clipping, focus, default buttons and inactive controls.
4. Apply matching Plasma SVG elements, KWin decorations and GTK settings. Retain application fallbacks.
5. Compare captures at 100%, 150% and 200%. Check contrast, reduced motion and resizing across displays.

| Gallery view | Required samples |
|---|---|
| Actions | Glossy blue and graphite buttons, segmented controls, checkboxes, radio buttons, tabs |
| Input | Recessed fields, focus rings, blue scrollbar thumbs and active sidebar selections |
| Feedback | Glossy determinate bars, animated indeterminate bars, pause and reduced motion |
| Structure | Toolbars, status bars, menus, context menus, dialogs, title controls and window shadows |
| Assets | Application icons and cursors at multiple sizes, inactive variants and high contrast |

Show normal, hover, pressed, focused, selected and disabled states where applicable. Use a live resize test.
Keep text sharp during resize. Animate minimize and restore to the actual task location.
## Current implementation

Use 13 logical pixels for gallery text, 23 for the title bar and 24 for the menu panel.
The regular button target is at least 76 × 23. Indicators use 14 × 14.
The accent colors are #3695ef and #8393a6. The style uses gradients to show depth and direction.
The toolbar uses a two-pixel texture interval. The original icons scale from 16 pixels to 256 pixels.
The gallery includes 16, 32 and 56 pixel samples. The cursor theme is Breeze at size 24.
KWin retains native resizing and minimization behavior. The frame draws its own shadow and three title controls.

Link the CMake target aqua to reuse the style inside a Qt Widgets application. Include aqua.h and call
`QApplication::setStyle(new Aqua)` after creating the application. Use `new Aqua(true)` for Graphite.
The installed style plugin also accepts `-style GlacierAqua` and `-style GlacierGraphite`.
Set the Boolean widget property `segment` on grouped QToolButtons or `search` on a QLineEdit.
Use a QProgressBar range of 0 to 0 for busy progress. Set `paused` and call update() to control motion.
