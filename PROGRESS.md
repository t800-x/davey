# Davey QStyle implementation progress

Tracking implementation of every control from `design-reference/` that is
expressible through the Qt `QStyle` API. One control per commit.

## Conventions

- Each control lives in `src/style/controls/<Name>Style.{h,cpp}` and is
  dispatched from `DaveyStyle.cpp` (the skeleton). Existing finished controls
  (buttons, menus, scrollbars, text fields) are never modified.
- Metrics/specs are transcribed from `design-reference/` with the exact values
  kept in comments next to the code.
- Every control is compiled and exercised through a widget render before it is
  committed.

## Status

| design-reference | QStyle surface | Status |
| --- | --- | --- |
| `group-boxes.md` | `CC_GroupBox`, `PE_FrameGroupBox` | done |
| `tooltips.md` | `PE_PanelTipLabel`, palette | pending |
| `toggles-checkboxes.md` | `PE_IndicatorCheckBox` | pending |
| `toggles-radio-buttons.md` | `PE_IndicatorRadioButton` | pending |
| `toggles-switches.md` | `PE_IndicatorCheckBox` (switch variant) | pending |
| `sliders.md` | `CC_Slider` | pending |
| `progress-indicators.md` | `CE_ProgressBar*` | pending |
| `combo-boxes.md` | `CC_ComboBox`, `CE_ComboBoxLabel` | pending |
| `steppers.md` | `CC_SpinBox` | pending |
| `segmented-controls.md` | `QTabBar` | pending |
| `menu-bar-and-dock.md` | `CE_MenuBarItem`, dock widgets | pending |
| `titlebars-and-toolbars.md` | `QToolBar`, title bars | pending |
| `windows.md` | `CC_TitleBar`, window frames | pending |
| `disclosure-controls.md` | `PE_IndicatorBranch`, arrows | pending |
| `dialogs.md` / `alerts.md` | dialog panels, `QMessageBox` | pending |
| `popovers.md` | tooltip/popup panels | pending |
| `pop-up-and-pull-down-buttons.md` | combo/menu buttons | pending |
| `search-fields.md` | `QLineEdit` search variant | pending |
| `sidebars.md` | `QListView`/`QTreeView` | pending |
| `colors.md` | `polish(QPalette)` | pending |
| `forms.md` | composed of the controls above | n/a (composition) |
| `materials.md` | translucent window materials | partial (KWindowEffects) |
| `color-wells.md`, `image-wells.md` | no QtWidgets control | n/a |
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
