# Davey QStyle implementation progress

Tracking implementation of every control from `design-reference/` that is
expressible through the Qt `QStyle` API. One control per commit.

## Conventions

- Each control lives in `src/style/controls/<Name>Style.{h,cpp}` and is
  dispatched from `DaveyStyle.cpp` (the skeleton). Existing finished controls
  (buttons, menus, scrollbars, text fields) are never modified.
- Metrics/specs are transcribed from `design-reference/` with the exact values
  kept in comments next to the code.
- Colors come from the system palette (`WindowText` for ink and neutral
  overlays, `Base`/`Window` for surfaces, `Highlight`/`Accent` for the accent,
  `HighlightedText` for marks on the accent, `BrightText` for raised knobs).
  Only the reference's alpha values are hardcoded; they are applied to those
  system colors with `style::withAlpha()`.
- The per-control notes below quote the reference's literal hex values for
  traceability; the code resolves the equivalent system role instead.
- Every control is compiled and exercised through a widget render before it is
  committed.

## Status

| design-reference | QStyle surface | Status |
| --- | --- | --- |
| `group-boxes.md` | `CC_GroupBox`, `PE_FrameGroupBox` | done |
| `tooltips.md` | `PE_PanelTipLabel`, palette | done |
| `toggles-checkboxes.md` | `PE_IndicatorCheckBox` | done |
| `toggles-radio-buttons.md` | `PE_IndicatorRadioButton` | done |
| `toggles-switches.md` | `PE_IndicatorCheckBox` (switch variant) | done |
| `sliders.md` | `CC_Slider` | done |
| `progress-indicators.md` | `CE_ProgressBar*` | done |
| `combo-boxes.md` | `CC_ComboBox`, `CE_ComboBoxLabel` | done |
| `steppers.md` | `CC_SpinBox` | done |
| `segmented-controls.md` | `QTabBar` | done |
| `menu-bar-and-dock.md` | `CE_MenuBarItem` | done (dock n/a) |
| `titlebars-and-toolbars.md` | `QToolBar`, `CC_TitleBar` | done (partial) |
| `windows.md` | `PE_FrameWindow`, MDI metrics | done (partial) |
| `disclosure-controls.md` | `PE_IndicatorBranch`, arrows | done |
| `dialogs.md` | button-box layout | done (partial) |
| `alerts.md` | `QMessageBox` hints | done (partial) |
| `popovers.md` | QMenu popover variant | done (partial) |
| `pop-up-and-pull-down-buttons.md` | combo/menu buttons | done (via existing modules) |
| `search-fields.md` | `QLineEdit` search variant | done |
| `sidebars.md` | `QListView`/`QTreeView` item views | done (partial) |
| `colors.md` | `polish(QPalette)` | deferred (separate color theme) |
| `forms.md` | composed of the controls above | n/a (composition, all parts styled) |
| `materials.md` | translucent window materials | n/a for QStyle (fills approximated) |
| `color-wells.md` | `QPushButton` color-well variant | done |
| `image-wells.md` | no QtWidgets control | n/a |
| `notifications.md` | no QtWidgets control | n/a |
| `pointers.md` | cursor assets, not QStyle | n/a |
| `product-bezels.md`, `library-preview.md`, `kit.md`, `change-log.md` | artwork / docs | n/a |
| `untitled*.md` | empty documents | n/a |

## Per-control notes

### Group Boxes (`group-boxes.md`)

Spec:

- Light: `fill:rgba(0,0,0,0.03)`, `radius:12`, `smooth=0.6`.
- Dark: `fill:rgba(255,255,255,0.03)`, `radius:12`, `smooth=0.6`.

Implementation (`src/style/controls/GroupBoxStyle.cpp`):

- `CC_GroupBox` is fully drawn by the module (`QGroupBox::paintEvent` uses it):
  panel, title and the optional checkable indicator.
- Panel: squircle path (`smooth=0.6`) with `radius=12`, inset `0.5px` for
  antialiasing; fill is exactly `0.03` alpha of black (light) / white (dark).
  Flat group boxes skip the panel.
- Title: widget font raised to at least `Medium`, primary `WindowText` ink
  (disabled group uses the disabled palette). Drawn with mnemonic support.
- Checkable group boxes draw `PE_IndicatorCheckBox` in the indicator rect, so
  the checkbox module owns its appearance (and focus ring) automatically.
- Layout: `12px` panel padding; title baseline area starts at `10px`; contents
  start `4px` below the title. `SC_GroupBoxFrame` is the full widget rect.
- `CT_GroupBox` adds `24px` of width (2 × 12px padding).
- `SH_GroupBox_TextLabelVerticalAlignment` = `AlignTop`,
  `SH_GroupBox_TextLabelColor` = resolved title ink.

Verification: `groupBoxRectsAndPainting` test (rect containment + render) and
off-screen light/dark renders.

### Tooltips (`tooltips.md`)

Spec:

- Dark: `98x19`, pad `T:3 R:6 B:3 L:6`, fill `rgba(38,38,38,0.8)`, radius `0`,
  shadow `(0,2) b=8 rgba(0,0,0,0.2); (0,0) b=2 rgba(0,0,0,0.4)`,
  inner shadow `(0,0) b=0 sp=0.6 rgba(255,255,255,0.15)`,
  label `SFPro-Medium 11px rgba(255,255,255,0.96)` line-height `13`.
- Light: same geometry, fill `rgba(231,231,231,0.85)`, no inner shadow,
  label `SFPro-Medium 11px #4C4C4C`.

Implementation (`src/style/controls/TooltipStyle.cpp`):

- `PE_PanelTipLabel` paints the square (`radius=0`) panel with the exact
  fill alpha; dark additionally gets the `0.6px` inner white highlight
  (`0.15` alpha, drawn as a 1px rect inset `0.5px`).
- `polish(QWidget*)` recognises `QTipLabel` tooltip windows: enables
  `WA_TranslucentBackground`, sets `SFPro-Medium`-equivalent `11px` Medium
  font, and installs the tooltip ink.
- Padding: `QTipLabel` uses a uniform label margin + 1px indent. We return
  `PM_ToolTipLabelFrameWidth = 2` (→ 3px margin) and add contents margins
  `(2,0,3,0)`, producing exactly `L6 R6 T3 B3`.
- `SH_ToolTip_Mask = 0` (square panel needs no mask) and
  `SH_ToolTipLabel_Opacity = 255` (alpha is in the fill, not the window).
- `polish(QPalette&)` sets `ToolTipBase`/`ToolTipText` for all color groups
  to the spec values.

Not expressible in QStyle: the backdrop blur and the outer drop shadow.
Documented as compositor effects (the menu control applies them through
`KWindowEffects`; tooltips stay within QStyle here).

Verification: `tooltipMetricsPaletteAndPainting` test and off-screen
light/dark renders. Actual widget is `96x21` instead of `98x19` because the
available font's line height is `15px` instead of the spec's `13px`.

### Checkboxes (`toggles-checkboxes.md`)

Per-tier metrics (indicator / radius / label / gap / vertical pad / check /
dash):

| tier | indicator | radius | label | gap | pad | check | dash |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 Mn | 12 | 3.5 | 10px | 3 | 1 | 7.87×7.55 | 5.5×1.7 |
| 2 Sm | 14 | 4.5 | 11px | 4 | 2 | 9.31×8.93 | 6.5×2 |
| 3 Rg | 16 | 5.5 | 13px | 5 | 4 | 9.31×8.93 | 6.5×2 |
| 4 Lg | 18 | 6.5 | 13px | 5 | 5 | 11.72×11.3 | 8×2 |
| 5 XL | 18 | 6.5 | 13px | 7 | 9 | 11.72×11.3 | 8×2 |

All indicators use the squircle path (`smooth=0.6`), the tier row height adds
up exactly to the reference (`36/28/24/18/14`), and the tier row widths match
`indicator + gap + label`.

State colors (exact reference values):

- Unchecked fill: idle `10%` overlay, pressed `19%`, disabled `3%`
  (inactive window) / `5%` (active window); over-glass idle `14%` dark /
  `15%` light, disabled `5%` (plus a `1px rgba(0,0,0,0.02)` inner shadow for
  active light over-glass). The overlay is white in dark mode, black in
  light mode.
- Checked/mixed, inactive window: neutral fill (`10%` dark, `14%` light)
  with a `70%` ink mark (`22%` when disabled).
- Checked/mixed, active window: accent fill with a `5%` overlay (`8%` dark /
  `7%` light when pressed), white mark. Disabled uses `45%` overall opacity
  and a `50%` mark.
- Label: dark `#FFFFFF` (over-glass `rgba(255,255,255,0.96)`), light
  `#363636`; disabled dark `rgba(255,255,255,0.25)` (over-glass `#4C4C4C`),
  light `#B2B2B2`.
- The single `3 Rg - Active Checked - Idle` entry in the reference shows the
  neutral inactive values while every other tier shows accent; the
  consistent accent rule is used (documented deviation from that one entry).
- Focus: the reference does not specify a focus ring. A 1.5px accent ring at
  `75%` alpha is drawn around the indicator when
  `State_HasFocus | State_KeyboardFocusChange` is set (accessibility
  addition, matching the existing button focus treatment).

Implemented through `CE_CheckBox`, `PE_IndicatorCheckBox`, `CT_CheckBox`,
`SE_CheckBoxIndicator/Contents/FocusRect/ClickRect`, `PM_IndicatorWidth`,
`PM_IndicatorHeight` and `PM_CheckBoxLabelSpacing`. Size tiers are selected
through `WA_Mac*Size` attributes or the `sizeTier`/`controlSize`/
`sizeVariant`/`daveySize` widget properties.

Verification: `checkBoxMetricsRectsAndPainting` test and off-screen renders
of every tier/state in light and dark.

### Radio buttons (`toggles-radio-buttons.md`)

Per-tier metrics (indicator / label / gap / vertical pad / dot / dash):

| tier | indicator | label | gap | pad | dot | dash |
| --- | --- | --- | --- | --- | --- | --- |
| 1 Mn | 12 | 10px | 3 | 1 | 4 | 5.5×1.7 |
| 2 Sm | 14 | 11px | 3 | 2 | 4.8 | 6.5×2 |
| 3 Rg | 16 | 13px | 3 | 4 | 4.8 | 6.5×2 |
| 4 Lg | 18 | 13px | 5 | 5 | 5 | 8×2 |
| 5 XL | 18 | 13px | 7 | 9 | 5 | 8×2 |

- Shape is a true circle (`radius:100`, `smooth=0.6` applies to the mixed
  dash only). The checked mark is a centered dot; mixed is a rounded dash.
- Colors follow the same state model as checkboxes:
  - unchecked: idle `10%` overlay, pressed `19%`, disabled `3%` (inactive) /
    `5%` (active); over-glass idle `14%` dark / `15%` light, disabled `5%`
    (with the `1px rgba(0,0,0,0.02)` inner shadow for active light
    over-glass).
  - checked/mixed, inactive window: neutral fill (`10%` dark, `14%` light),
    mark at `70%` (`22%` disabled).
  - checked/mixed, active window: accent fill with `5%` overlay (`8%` dark /
    `7%` light pressed); disabled uses `45%` opacity and `50%` mark.
  - Label: dark enabled `#FFFFFF` when the window is inactive and
    `rgba(255,255,255,0.96)` when active (over-glass always `0.96`); light
    `#363636`. Disabled: dark `rgba(255,255,255,0.25)` inactive /
    `#4C4C4C` active, light `#B2B2B2`.
- Mixed radio state is not reachable through `QRadioButton` itself, but the
  primitive renders it when `State_NoChange` is passed (as the design shows).
- Focus ring: same accessibility addition as checkboxes (1.5px accent ring at
  `75%` alpha when keyboard focus is shown).

Implemented through `CE_RadioButton`, `PE_IndicatorRadioButton`,
`CT_RadioButton`, `SE_RadioButtonIndicator/Contents/FocusRect/ClickRect`,
`PM_ExclusiveIndicatorWidth`, `PM_ExclusiveIndicatorHeight` and
`PM_RadioButtonLabelSpacing`.

Verification: `radioButtonMetricsRectsAndPainting` test and off-screen
light/dark renders.

### Switches (`toggles-switches.md`)

QtWidgets has no switch widget, so a switch is exposed as a variant of the
checkbox primitive: any widget rendered through `PE_IndicatorCheckBox`
(`QCheckBox` and friends) carrying the dynamic property `switch` /
`daveySwitch` (or `controlStyle="switch"`) is drawn as a switch. The checkbox
module is untouched: `SwitchStyle` gets first refusal on the checkbox
metrics/rects/primitive/control dispatch.

Per-tier track / knob:

| tier | track | knob | label | gap |
| --- | --- | --- | --- | --- |
| 1 Mn | 36×16 | 21×13 | 10px | 3 |
| 2 Sm | 44×20 | 26×16 | 11px | 4 |
| 3 Rg | 54×24 | 32×20 | 13px | 5 |
| 4 Lg | 64×28 | 38×24 | 13px | 5 |
| 5 XL | 80×36 | 47×30 | 13px | 7 |

- Track and knob are pills (`smooth=0.6`); knob inset is
  `(trackHeight - knobHeight) / 2` and the knob travels between the two ends.
- Off track: `10%` overlay idle, `19%` pressed; inactive window `10%`
  (`5%` when disabled). Over-glass: dark `rgba(255,255,255,0.04) +
  rgba(255,255,255,0.03)`, light `rgba(0,0,0,0.2) + rgba(0,0,0,0.07)`; pressed
  `19%`; disabled `14%` dark / `5%` light.
- On track: accent (light over-glass darkened by `8%`), plus a `8%` white
  (dark) / `7%` black (light) overlay while pressed. Inactive windows fall
  back to the neutral fill, exactly like checkboxes.
- Knob: `rgba(255,255,255,0.85)` in content areas, `#FFFFFF` over glass.
  Pressed knob expands to `92%` of the track width and `129%` of its height,
  centered (the reference's `50×31`, `40×26`, `33×20`, `59×37`, `73×46`).
- Knob shadow `(0,3) b=36 rgba(0,0,0,0.05)` is approximated with layered
  capsules (QStyle cannot blur outside the widget); the knob border/glow is
  approximated with a 1px dark rim and a 1px top highlight.
- Focus ring: 1.5px accent ring at `75%` alpha around the track when keyboard
  focus is shown (accessibility addition, not specified in the reference).

Verification: `switchMetricsRectsAndPainting` test and off-screen light/dark
renders of all tiers and states.

### Sliders (`sliders.md`)

Per-tier metrics (widget height / track / idle knob / pressed knob):

| tier | height | track | knob | pressed |
| --- | --- | --- | --- | --- |
| 1 Mn | 16 | 4 | 16×12 | 20×15 |
| 2 Sm | 20 | 4 | 18×14 | 23×18 |
| 3 Rg | 24 | 6 | 20×16 | 25×20 |
| 4 Lg | 28 | 6 | 24×20 | 30×25 |
| 5 XL | 36 | 6 | 24×20 | 30×25 |

Ticked sliders use narrower/taller knobs for the two smallest tiers exactly
as in the reference: `8×16` / `10×18` idle and `10×20` / `13×23` pressed.

- Track: unfilled `rgba(0,0,0,0.1)` light / `rgba(255,255,255,0.1)` dark
  (over-glass `0.15` / `0.14`), pill radius, height 6 (4 for Mn/Sm).
- Filled portion: `#0088FF` light / `#0091FF` dark (light over-glass
  darkened by `8%`), from the track start (or the midpoint for
  center-biased sliders) to the knob center, minimum 1px as in the reference.
- Knob: white pill, `(0,0.5) b=6 rgba(0,0,0,0.12)` shadow approximated with
  layered capsules. Pressed knob expands to the reference size and gets the
  `2px #D9D9D9` rim. The handle rect itself stays at the idle size so Qt's
  hit-testing and dragging remain stable.
- Ticks: `2×2` pill dots at `tickInterval` positions, above/below (or
  left/right) the track; `rgba(0,0,0,0.25)` light / white `0.25` dark, `0.1`
  when disabled, and the center tick grows to `2×4` with `0.85` alpha in
  center-biased mode.
- Center-biased mode: maps to the `centerBiased` / `daveyCenterBiased`
  widget property (or `sliderStyle="center"`), since Qt has no such concept.
  The `2px` midpoint marker is `#B2B2B2` light / `#4C4C4C` dark.
- Groove is inset by half the knob width and the handle travels the full
  remaining span, so `QSlider`'s own `pixelPosToRangeValue()` math stays
  correct. Upside-down/RTL mapping uses `QStyleOptionSlider::upsideDown`.
- `PM_SliderThickness/Length/ControlThickness/TickmarkOffset/SpaceAvailable`
  are provided per tier.
- Focus ring: 1.5px accent ring at `75%` alpha around the knob on keyboard
  focus (accessibility addition; not specified).

Not expressible in QStyle: the reference's liquid-glass blur, the knob's
multi-layer inner shadows/glow and the outer drop shadows. These are
approximated or documented.

Verification: `sliderMetricsRectsAndPainting` test and off-screen light/dark
renders (horizontal, vertical, ticked, center-biased, disabled, all tiers).

### Progress indicators (`progress-indicators.md`)

Linear (`QProgressBar`):

- Thickness `10px` for Rg/Lg/XL and `6px` for Sm/Mn, pill shaped.
- Track: `rgba(255,255,255,0.08)` dark / `rgba(0,0,0,0.06)` light, with the
  reference outline (`0.5px rgba(255,255,255,0.04)` dark, `0.75px
  rgba(0,0,0,0.07)` inner shadow light).
- Fill: accent (`#0091FF` dark / `#0088FF` light) when the window is active,
  `rgba(255,255,255,0.25)` / `rgba(0,0,0,0.10)` otherwise. Over-glass gets
  the reference `#0A99FF` / `#0078F0` accent adjustment.
- Minimum chunk equals the bar thickness (the reference's `10x10` / `8x6` at
  0%), otherwise the fill is `value/range` of the track.
- Indeterminate (`minimum == maximum`): a `60%`-wide pill with a transparent →
  solid gradient mask travelling along the track in a `1.5s` loop. A 16ms
  timer installed in `polish()` drives repaints (stopped in `unpolish()`).
- Vertical orientation, inverted appearance and `bottomToTop` are honoured.
- Label: 13px Medium primary ink, centered (disabled at `25%` alpha).

Circular:

- QtWidgets has no circular progress widget, so this is exposed as a
  `QProgressBar` variant through the `circular` / `daveyCircular` property
  (or `progressStyle="circular|spinner"`).
- `32x32` for Rg+ and `16x16` for Sm/Mn, 5px ring.
- Determinate: `8%` track ring, accent arc starting at 12 o'clock and
  running clockwise, with round end caps at both ends (`5x5` in the
  reference).
- Indeterminate: 8 radial spokes with the reference alpha ramp
  `0.55 / 0.48 / 0.41 / 0.34 / 0.27 / 0.20 / 0.13 / 0.06`, rotating with the
  same 1.5s loop.
- Inactive/disabled indicators are drawn at `50%` opacity.

Not expressible in QStyle: the liquid-glass blur/material layers and the
multi-layer inner shadows of the ring. Documented.

Verification: `progressBarMetricsRectsAndPainting` test and off-screen
light/dark renders of determinate/indeterminate, horizontal/vertical, text,
disabled, circular ring and spinner.

### Combo boxes (`combo-boxes.md`)

Per-tier metrics (height / field radius / menu button width / button bg
inset / button bg radius / label):

| tier | height | radius | arrow width | bg inset | bg radius | label |
| --- | --- | --- | --- | --- | --- | --- |
| 1 Mn | 16 | 4 | 20 | 2 | 2.5 | 9px Bold |
| 2 Sm | 20 | 5 | 24 | 2 | 3.5 | 10px Bold |
| 3 Rg | 24 | 6 | 28 | 2 | 4.5 | 10px Bold |
| 4 Lg | 28 | 7 | 28 | 2 | 5.5 | 12.5px Bold |
| 5 XL | 36 | 9 | 36 | 3 | 6.5 | 13px Bold |

- Field: same material as the standalone text field (Base fill, `5%` black /
  `4%` white hairline border, disabled at half alpha), squircle radius.
- Menu button background inside the arrow area: idle `rgba(0,0,0,0.08)` light
  / `rgba(255,255,255,0.07)` dark, pressed `0.16`, disabled `0.04`.
- Chevron: down chevron in the label ink (`rgba(0,0,0,0.85)` light,
  `#FFFFFF` dark, `25%` when disabled), 1.65px round stroke.
- Label: Bold at the tier size, `6/6/6/8/10px` left text padding, elided,
  icon support; editable combos leave the text to their embedded line edit
  (the text field module handles it).
- `SC_ComboBoxArrow` spans the full menu-button width and the full height
  (20/24/28/28/36px), `SC_ComboBoxEditField` is the remaining field,
  `SC_ComboBoxListBoxPopup` is the combo rect.
- Focus ring (accessibility addition): 1.5px accent ring at `75%` alpha on
  keyboard focus.

The popup itself is a `QListView` and is not described by `combo-boxes.md`.
`PM_ComboBoxFrameWidth = 1`.

Verification: `comboBoxMetricsRectsAndPainting` test and off-screen
light/dark renders of all tiers plus disabled and editable combos.

### Steppers / spin boxes (`steppers.md`)

Per-tier metrics (total height / radius / stepper width / separator inset):

| tier | height | radius | width | sep inset |
| --- | --- | --- | --- | --- |
| 1 Mn | 16 | 4 | 13 | 2 |
| 2 Sm | 20 | 5 | 17 | 3 |
| 3 Rg | 24 | 6 | 20 | 3 |
| 4 Lg | 28 | 7 | 23 | 4 |
| 5 XL | 36 | 9 | 30 | 5 |

- Field: same material and radius as the text field (Base fill, hairline,
  half-alpha when disabled).
- Up/down buttons split the button column (`width × height/2` each) and are
  clipped to the field's rounded corners.
- Button fills: idle `8%` black / `7%` white, pressed `16%`, disabled `4%`;
  over-glass idle `rgba(0,0,0,0.12)+0.07` light / `rgba(255,255,255,0.12)+0.05`
  dark, pressed `+0.13`, disabled `0.06+0.03`.
- Separator: 1px line centered between the buttons, width
  `buttonWidth - 2*inset`, `#D9D9D9` light / `#262626` dark.
- Glyphs: up/down chevrons (1.2px stroke at Mn, 1.5px otherwise) or
  plus/minus when `QAbstractSpinBox::PlusMinus` is set; step-limit-disabled
  arrows drop to `25%` alpha.
- `SH_SpinBox_ButtonsInsideFrame = 1`, `PM_SpinBoxFrameWidth = 1`,
  `PM_SpinBoxSliderHeight = height/2`.
- `SC_SpinBoxEditField` is the remaining field width, `SC_SpinBoxUp/Down`
  are the two halves of the right-hand (or left-hand in RTL) column.

Works for `QSpinBox`, `QDoubleSpinBox`, `QDateTimeEdit`, `QTimeEdit` and
`QDateEdit` (all paint through `CC_SpinBox`).

Verification: `spinBoxMetricsRectsAndPainting` test and off-screen light/dark
renders of all tiers, disabled, plus/minus and double spin boxes.

### Segmented controls (`segmented-controls.md`)

QtWidgets has no segmented control; `QTabBar` is the closest one-of-N control,
so it is rendered as a segmented control (a `QTabWidget`'s tab bar shares it).

Per-tier metrics (height / radius / minimum segment width / text padding):

| tier | height | radius | min width | h-pad |
| --- | --- | --- | --- | --- |
| 1 Mn | 16 | 4 | 23 | 4 |
| 2 Sm | 20 | 5 | 26 | 5 |
| 3 Rg | 24 | 6 | 30 | 6 |
| 4 Lg | 28 | pill | 34 | 8 |
| 5 XL | 36 | pill | 38 | 10 |

- Container: `8%` overlay (light black / dark white); over-glass
  `0.12 + 0.07` light / `0.12 + 0.05` dark. One rounded container spans the
  whole tab bar (each segment is clipped to its slice, so the union is exact).
- Segment (tab):
  - selected + active window: accent + `4%` white dark / `3%` black light;
  - selected + inactive window: `13%` neutral overlay;
  - selected + pressed: accent + `14%` overlay;
  - selected + disabled: accent + `4%` at `45%` opacity (active window) or
    `6%` neutral (inactive);
  - unselected + pressed: `16%` overlay;
  - unselected idle: transparent.
- Separator: 1px line between unselected neighbours, height
  `10/12/14/18/20`, `10%` overlay; suppressed next to the selected segment
  (uses `QStyleOptionTab::selectedPosition`).
- Label: Medium at the tier size, centered, primary ink; white on an accent
  segment; `25%` when disabled. Icons are drawn before the text.
- `PM_TabBarTabHSpace/VSpace/Overlap/BaseHeight/BaseOverlap` are 0 because
  `CT_TabBarTab` is fully computed by the module; `PE_FrameTabBarBase` draws
  nothing.

Not expressible: the container's material/blur and the segment's inner glass
shadows. Documented.

Verification: `segmentedControlSizingAndPainting` test and off-screen
light/dark renders of duo/trio/quintuple groups across all tiers.

### Menu bar (`menu-bar-and-dock.md`)

- Menu items: `24px` high, `9px` horizontal text padding (the reference's
  `pad T:4 R:9 B:5 L:9`), `13px` DemiBold label.
- Selected item: pill (`radius:13`, clamped to half height) with
  `rgba(0,0,0,0.08)` light / `rgba(255,255,255,0.2)` dark. Idle items are
  transparent.
- Ink: `rgba(0,0,0,0.85)` light, `#FFFFFF` dark, `25%` when disabled.
- `PM_MenuBarPanelWidth = 0`, `PM_MenuBarHMargin = 10`,
  `PM_MenuBarVMargin = 10`, `PM_MenuBarItemSpacing = 0`.
- The reference system menu bar is `45px` tall (`10 + 24 + 11`); `QMenuBar`
  accepts a single vertical margin, giving `44px` with symmetric 10px.
- `CE_MenuBarEmptyArea` draws nothing.

The macOS **Dock** (app launcher with icons and running dots) has no
QtWidgets counterpart and is not a QStyle control; it is documented as n/a.
The menu bar's translucent wallpaper material is also a compositor effect
outside QStyle.

Verification: `menuBarItemsAndPainting` test (selected vs idle pixels) and
off-screen light/dark renders.

### Titlebars and toolbars (`titlebars-and-toolbars.md`)

Toolbar:

- `CE_ToolBar` / `PE_PanelToolBar`: pill container, `rgba(0,0,0,0.02)` light
  and `rgba(255,255,255,0.06)` dark (the reference's layered dark glass is
  approximated), with the reference hairline (`#EBEBEB` light / white `18%`
  dark).
- `PE_IndicatorToolBarHandle`: 3×3 grid of 2px dots at `28%` overlay.
- `PE_IndicatorToolBarSeparator`: 1px line at `10%` overlay.
- Toolbar pixel metrics are delegated to the base style (the reference does
  not specify them; shrinking `ItemMargin`/`IconSize` made application
  toolbars such as Dolphin's shorter than native).
- The container is square - no corner radius.
- Toolbar buttons, segmented controls, search fields, pop-up/pull-down buttons
  in a toolbar are covered by their own modules (toolbar buttons already
  render with the over-glass button variant).

Title bar (`CC_TitleBar`, used by `QMdiSubWindow`):

- Height `24px`, `11px` Medium title, traffic-light controls `10×10` with
  `7px` gaps and a `7px` left margin (the reference's 44×10 window-control
  group).
- Active colors: close `#FA9891` light / `#F06E6A` dark, minimize `#FFDA66`
  / `#FFCD30`, zoom `#ADE392` / `#58C73B`. Inactive: `rgba(108,118,128,0.05)`
  light / `#3A3A3A` dark.
- Title ink: active `#363636` light / white `0.96` dark; inactive `#B2B2B2`
  light / `#4C4C4C` dark.
- Panel: rounded top (`radius 10`, square bottom) with the reference
  `rgba(60,60,67,0.12)` hairline.
- `PM_TitleBarHeight=24`, `PM_TitleBarButtonSize/IconSize=10`.

Dock widgets:

- `CE_DockWidgetTitle` draws the title centered in 11px Medium using the
  same active/inactive inks.
- `PE_FrameDockWidget` draws a 15px-radius hairline frame around floating
  docks.
- `PM_DockWidgetTitleMargin=8`, `TitleBarButtonMargin=2`. Frame width,
  separator extent and handle extent are delegated to the base style: the
  reference does not specify QDockWidget chrome, and overriding them changes
  application layouts (e.g. Dolphin's sidebar separator, which Breeze draws
  at 1px).

The `14×14` "Standard" traffic lights belong to the operating system's window
decorations, which Qt does not draw (the window manager owns them) - not
expressible in QStyle. The document's titlebar button kits (segmented,
search, pop-up, pull-down, button groups) are implemented through their
respective control modules; the glass materials and drop shadows remain
compositor effects.

Verification: `titleBarAndToolBarMetricsAndPainting` test and off-screen
light/dark renders of a toolbar and an `QMdiSubWindow`.

### Windows (`windows.md`)

The document describes full window chrome (`15-16px` squircles, large drop
shadows, glass sidebars, unified titlebar/toolbar layouts). Most of this is
owned by the compositor/window manager or is a composition of controls, not a
QStyle element. What QStyle can express is implemented:

- `QMdiSubWindow` frame (`PE_FrameWindow`, which Qt draws itself):
  `1px rgba(255,255,255,0.2)` border in dark active windows (the only border
  the reference defines), 10px squircle radius. Light and inactive windows
  have no border in the reference.
- `PM_MdiSubWindowFrameWidth = 1`, `PM_MdiSubWindowMinimizedWidth = 196`.
- The MDI title bar is the `CC_TitleBar` implementation from the previous
  commit (24px, 10px traffic lights, centered 11px title).
- Sidebar/pane colors are palette roles and are handled by the colors and
  sidebars work; the window material blur is a compositor effect.

Documented as not expressible in QStyle: top-level window rounding,
shadows, blur/materials, and the unified titlebar/toolbar composition (which
apps build from `QToolBar`, `QTabBar`, etc. - all styled individually).

Verification: `windowMetricsAndFrame` test.

### Disclosure controls (`disclosure-controls.md`)

Reference button metrics:

| tier | size | radius | glyph |
| --- | --- | --- | --- |
| 1 Mn | 16 | 4 | 10px Bold / 8.5px for down |
| 2 Sm | 20 | 5 | 10px Bold |
| 3 Rg | 24 | 6 | 13px Semibold |
| 4 Lg | 28 | pill | 13px Semibold |
| 5 XL | 36 | pill | 13px Semibold |

Reference button fills (idle / pressed / disabled): `0.07 / 0.16 / 0.04` white
overlay in dark mode and `0.08 / 0.16 / 0.04` black in light mode; over-glass
`0.12+0.05 / 0.12+0.13 / 0.06+0.03` dark and `0.12+0.07 / 0.12+0.13 / 0.03`
light. Glyph ink is `#FFFFFF` dark / `rgba(0,0,0,0.85)` light, `25%` disabled.

QtWidgets has no standalone disclosure-button widget. The QStyle-expressible
surfaces are:

- `PE_IndicatorArrowUp/Down/Left/Right`: round-capped chevrons, sized relative
  to the target rect (`24%` of the short side, clamped `1.6..5px`), 1.6px
  stroke, in the label ink. Used by tree views, headers, calendars, etc.
- `PE_IndicatorBranch`: for `State_Children`, a right chevron when collapsed
  and a down chevron when `State_Open` (1.2px stroke at 12px or smaller,
  1.5px otherwise). Non-branch states are left to the base style so item-view
  check indicators keep working.

Standalone arrow `QToolButton`s are rendered by the existing button module
(circular pill with chevron), documented as the nearest native widget.

Verification: `disclosureIndicators` test and off-screen tree-view renders in
light and dark.

### Sidebars (`sidebars.md`) - item views

Per-tier row metrics:

| tier | row | label | leading icon | left pad |
| --- | --- | --- | --- | --- |
| Small | 24 | 11px | 16 | 14 |
| Medium | 32 | 13px | 20 | 14 |
| Large | 40 | 15px | 24 | 14 |

- Selection: `rgba(255,255,255,0.11)` dark / `rgba(0,0,0,0.11)` light,
  radius 8, inset 2px horizontally. Hover is the same overlay at `6%`
  (not specified in the reference). Disabled selection is halved.
- Label ink: `rgba(255,255,255,0.96)` dark / `#363636` light, `50%` when
  disabled. Font weight is raised to Medium.
- Alternating row backgrounds are left to the base style so the sidebar
  material shows through.
- `PM_TreeViewIndentation = 12` (the reference indents ~12px per folder
  level), `SH_ItemView_ShowDecorationSelected = 1`,
  `SH_ItemView_ChangeHighlightOnFocus = 1`,
  `SH_ItemView_EllipsisLocation = Qt::ElideRight`.
- Implemented: `CE_ItemViewItem`, `PE_PanelItemViewItem`,
  `PE_IndicatorItemViewItemCheck` (delegates to the checkbox indicator),
  `SE_ItemViewItemText/Decoration/CheckIndicator/FocusRect`,
  `CT_ItemViewItem`.
- Disclosure chevrons in rows come from `PE_IndicatorBranch` (previous
  commit) and the folder icon/indentation from the view.
- Keyboard focus: 1.5px accent ring at `60%` alpha around the item
  (accessibility addition).

Not expressible through QStyle: row headers with their trailing submenu /
details glyphs and the trailing detail text are custom-delegate content
(`QStyleOptionViewItem` only carries one text/icon). The sidebar glass
material is a compositor/palette effect. These are documented as delegate
responsibilities.

Verification: `sidebarItemsMetricsRectsAndPainting` test and off-screen
light/dark renders of a QTreeView sidebar with icons, selection and a
disabled item.

### Search fields (`search-fields.md`)

A search field is a `QLineEdit` tagged with `searchField` /
`daveySearchField` (or an object name containing "search", or
`textFieldStyle="search"`). The text-field module keeps owning the widget's
state (font, palette, focus frame, caret suppression); this module only
changes how it is painted.

- Pill-shaped field for every tier (`radius = height/2`).
- Pads: `L6/R2` (Mn), `L6/R2.5` (Sm), `L8/R4` (Rg), `L8/R6` (Lg), `L10/R8` (XL).
- Fill `#FFFFFF` light / `#1E1E1E` dark; disabled is the same color at half
  alpha times the reference's overall `opacity:0.5`.
- Border 1px `rgba(0,0,0,0.05)` light / `rgba(255,255,255,0.04)` dark
  (`0.04` when disabled).
- A magnifier glyph is drawn on the leading edge when the line edit has no
  application-provided actions (so app-added search/clear actions are not
  duplicated). Its reserved space is excluded from `SE_LineEditContents`.
- Focus ring: `3.5px` + `1px` accent strokes at `50%` opacity, pill shaped.
  The I-beam is drawn statically because the blink state belongs to
  `TextFieldStyle`.
- `PM_FocusFrameHMargin/VMargin = 8`, `PM_DefaultFrameWidth = 1`,
  `PM_LineEditIconSize` per tier, `PM_LineEditIconMargin = 2`.

Not expressible in QStyle: the reference's glass material and the
symbol/clear glyphs when they are implemented as `QLineEdit` actions.

Verification: `searchFieldMetricsRectsAndPainting` test and off-screen
light/dark renders of all tiers, with value, placeholder and disabled.

### Pop-up and pull-down buttons (`pop-up-and-pull-down-buttons.md`)

These are the non-editable combo/toolbutton family:

- Pop-up button → `QComboBox` (non-editable) or `QPushButton` with a menu.
  The `CC_ComboBox` implementation already provides the exact reference
  geometry: field height 16/20/24/28/36, menu-button column
  20/24/28/28/36 wide, chevron background 16x12 / 20x16 / 24x20 / 24x24 /
  30x30 at radius 2.5/3.5/4.5/5.5/6.5, text padding 7/10/12/14/18, and the
  idle/pressed/disabled fills.
- Pull-down button → `QToolButton` with `InstantPopup` / `QPushButton` with
  a menu, rendered by the button module (rounded 6px at Rg, `8%` fill,
  chevron indicator).
- The reference's pill-shaped standalone 120px-wide button is reproduced by
  the combo field (pill at Lg/XL, 6px radius at Rg, 5px at Sm, 4px at Mn) --
  at Rg the reference itself uses `radius:6`.
- Label: Medium at the tier size, chevron ink `rgba(0,0,0,0.85)` light /
  `#FFFFFF` dark, `25%` when disabled.

No additional QStyle surface is needed beyond the two modules above; the
reference's blur/material layers are compositor effects.

### Popovers (`popovers.md`)

QtWidgets has no popover widget; `QMenu` is the only standard popup that paints
through `PE_PanelMenu`, so a popover is a `QMenu` tagged with `popover` /
`daveyPopover` (or an object name containing "popover").

- Panel: 20px squircle body.
  - Light fill: `rgba(255,255,255,0.7)` over `rgba(191,191,191,0.1)`.
  - Dark fill: `rgba(26,26,26,0.5)` over `rgba(26,26,26,0.9)`.
  - Inner rim: 1px `rgba(102,102,102,0.15)` light / `0.4` dark.
- Content margins `16px` (the reference does not specify the body padding;
  this is a layout choice for the 230x230 body).
- Anchoring cartouche/tail (north/south/east/west, center/leading/trailing)
  cannot be expressed through QStyle: it requires changing the popup window
  geometry outside the body.
- The menu's existing blur/shadow uses its 12px menu radius rather than the
  popover's 20px; `KWindowEffects`/`KWindowShadow` are outside QStyle and the
  menu module is not modified.

Verification: `popoverPanelVariant` test (margins + rounded panel pixels).

### Dialogs (`dialogs.md`)

The dialog is a 26px squircle window containing fields, labels and push
buttons that are all styled by their own modules. The QStyle-expressible part
is the button box layout:

- `SH_DialogButtonLayout = QDialogButtonBox::MacLayout` (trailing-edge
  buttons, default button last, matching the reference's right-aligned
  Cancel/Save rows).
- `SH_DialogButtonBox_ButtonsHaveIcons = 0`.

Documented as not expressible in QStyle: the 26px window rounding, the large
drop shadow, the glass material and the dialog's centered title/description
typography (owned by the window manager or the application's layout).

Verification: `dialogButtonLayoutHint` test.

### Alerts (`alerts.md`)

- `SH_MessageBox_CenterButtons = 1` (the reference stacks/side-by-sides the
  buttons centered under the title and description).
- `SH_MessageBox_TextInteractionFlags = Qt::TextSelectableByMouse`.
- Title/description are `QLabel`s (13px Bold title, 13px Regular description)
  and the buttons are `QPushButton`s, all rendered by their own modules; the
  preferred button is the default (accent) button, the destructive button can
  be tagged with the `destructive` property already supported by the button
  module.

Not expressible in QStyle: the 26px alert squircle, its glass material and
large shadow, the modal dimming overlay, and the button row's 28px pill shape
(the button module uses its generic rounded rect). These are window/layout
concerns documented for the application.

Verification: `dialogButtonLayoutHint` test (shared with dialogs).

### Forms (`forms.md`)

Forms are pure composition: a 12px-radius panel containing rows of labels,
text fields, combo boxes, steppers, radio buttons, toggles, disclosure
chevrons, push buttons and arrow buttons, each with a hairline separator.
Every one of those widgets is implemented by its own module (text fields,
combo boxes, spin boxes, radio buttons, switches, disclosure indicators,
buttons). The form panel/row separators and the label typography are
application/delegate layout, not QStyle elements, so no additional style
surface is needed.

### Colors (`colors.md`) - deferred

`colors.md` describes a complete color theme (background overlay ramp, label
ramp, accent variants, swatches), not control geometry. It is treated as a
separate theme and is **not applied by the style**: the system palette is
kept as-is, and every control queries the accent from
`QPalette::Accent` (Qt 6.6+) with a fallback to `QPalette::Highlight`
(`style::accentColor`).

Controls never hardcode a base color; they take a system role and apply the
reference's alpha:

| purpose | system role |
| --- | --- |
| text, chevrons, neutral overlays, separators | `WindowText` |
| field / popup / tooltip surfaces | `Base`, `Window`, `ToolTipBase` |
| accent fills | `Highlight` (or `Accent`) |
| check marks / dashes on the accent | `HighlightedText` |
| slider/switch knobs | `BrightText` |

The earlier palette override was removed; `systemPaletteAndAccentPreserved`
guards that the style does not replace the system window color or accent.

The only hardcoded hues left are semantic artwork with no palette role:
the macOS-style traffic-light window controls (red/yellow/green) in
`TitleBarStyle`, and the pre-existing button/text-field/menu/scrollbar modules,
which were explicitly out of scope and already consume the palette accent and
text roles.

### Color wells (`color-wells.md`)

QtWidgets has no color-well control, so it is exposed as a button variant:
a `QPushButton`/`QToolButton` tagged with `colorWell` (or
`controlStyle="colorWell"`) and a `color` / `swatchColor` property holding the
`QColor`.

- Outer pill sizes: 32x16, 40x20, 48x24, 56x28, 72x36 (tiers 1..5).
- 3px inset swatch pill with a `1px rgba(0,0,0,0.1)` border.
- Outer fill: idle `rgba(0,0,0,0.08)` light / `rgba(255,255,255,0.07)` dark;
  selected (checked/`State_On`) accent + `0.06` overlay; pressed `16%`;
  disabled `0.04`. Disabled swatch is painted at `50%` opacity.
- The swatch is the label (no text), and the well is centered in the widget
  rect if it is stretched.
- Focus: 1.5px accent ring at `75%` alpha (accessibility addition).

`QColorDialog` is itself a dialog composed of already-styled widgets; the
color-wheel artwork is application content, not a QStyle element.

Verification: `colorWellSizingAndPainting` test (size hint, swatch pixel) and
off-screen light/dark renders of all tiers, selected and disabled.

## Non-control references

These documents do not describe a QStyle control and need no implementation:

- `materials.md`: translucent blurred materials (ultra-thin .. ultra-thick).
  Blur is a compositor effect; only the glass fills can be approximated, which
  the menu, tooltip and popover modules already do. Documented as n/a for
  QStyle.
- `image-wells.md`: no QtWidgets image-well control.
- `notifications.md`: macOS notification banners; no QtWidgets control (a
  `QSystemTrayIcon` notification is platform UI, not QStyle).
- `pointers.md`: pointer/cursor artwork; cursors are `QCursor` assets, not
  QStyle elements.
- `product-bezels.md`, `library-preview.md`, `kit.md`, `change-log.md`:
  device artwork, library previews, swatch references and release notes.
- `untitled.md`, `untitled-2.md`, `untitled-3.md`: empty documents.
