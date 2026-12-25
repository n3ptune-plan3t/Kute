# Qt6 Laptop Human Interface Guidelines (Specification v1.0)

A first-principles, token-driven Human Interface Guidelines (HIG) specification designed from scratch for **everyday laptop users** across both **`Qt6::Widgets`** and **`Qt6::Quick` (QML)**.

## Design Center

- **Target layer:** Both `Qt6::Widgets` and `Qt6::Quick` under one shared abstract token contract
- **Visual language:** Lightly sculpted controls with subtle depth and crisp edges
- **Default density:** Spacious — generous touchpad/pointer targets and breathing room
- **Primary audience:** General everyday laptop users — clarity, legibility, and discoverability first
- **Viewport assumptions:** Wide, vertically scarce laptop screens (16:9, 16:10, 3:2) with dual keyboard + touchpad input

## Contents

1. [Core Axioms & Language](#chapter-1-core-axioms--language)
2. [Spatial Geometry & Density](#chapter-2-spatial-geometry--density)
3. [Typography & Scaling](#chapter-3-typography--scaling)
4. [Color Roles, Contrast & Depth](#chapter-4-color-roles-contrast--depth)
5. [Control Anatomy & States](#chapter-5-control-anatomy--states)
6. [Windowing, Navigation & Dialogs](#chapter-6-windowing-navigation--dialogs)
7. [Input, Motion & Accessibility](#chapter-7-input-motion--accessibility)

## Chapter 1: Core Axioms & Language

### Core Axioms

1. **Obviousness Beats Cleverness**
   Interactive controls must signal that they are interactive at rest. Light sculpting—a gentle tonal gradient, crisp 1 px edge, and faint inner highlight—lets everyday users spot clickable, draggable, and toggleable controls without hunting with the cursor.
   *Test:* If someone looks at a still screenshot for two seconds, can they name every clickable item?

2. **Space Comes from Subtraction, Not Tiny Controls**
   Generous hit targets and breathing room are non-negotiable. When a laptop screen feels vertically tight, cut redundant toolbars and tuck rare options into clearly labeled menus or drawers—never shrink primary controls.
   *Test:* When you remove 30% of the window height (e.g., half-screen or small laptop), do controls stay full-sized while secondary chrome collapses?

3. **One Horizontal Plane, One Purpose**
   Laptop screens are wide and short. Avoid stacking multiple full-width horizontal strips above the workspace. Merge related controls into a single band, or place secondary navigation along the left/right side where horizontal space is plentiful.
   *Test:* Are there more than two horizontal chrome bands between the top screen edge and the user's actual content? If yes, consolidate.

4. **Safe Exploration and Reversible Actions**
   Everyday users gain confidence when mistakes are cheap. Prefer instant, undoable changes over disruptive warning dialogs. Save modal confirmations strictly for actions that are irreversible or leave the device (permanent deletion, sending messages, publishing externally).
   *Test:* Does the app ask "Are you sure?" for an action that could simply have an **Undo** toast or history entry?

5. **Legible Under Imperfect Light**
   Subtle depth assists perception; it never carries it alone. Every text label, icon, active state, and keyboard focus ring must stay unmistakable under tilted hinge angles, bright overhead light, or dimmed screens.
   *Test:* If you flatten all drop shadows to zero, is every boundary, button, and selected state still instantly clear?

6. **Parity Between Widgets and Quick via One Token Contract**
   The HIG specifies abstract semantic tokens (logical pixels, palette roles, radii, elevation levels, durations)—never framework-specific screenshots. `Qt6::Widgets` and `Qt6::Quick` consume the exact same values so users feel no seam between apps.
   *Test:* Do the same control type's height, border contrast, focus ring, and label spacing match identically in both toolkits?

7. **Speak the User's Language, Never the Code's**
   UI text exists to help someone finish a task, not to expose internal architecture. Every label, button, tooltip, and error explains *what happens for the user* in plain, calm words—with zero jargon, blame, or filler.
   *Test:* Would someone who has never heard of a thread, buffer, daemon, or boolean immediately understand the label?

### Anti-Patterns (Explicitly Rejected)

| Reject | Do Instead |
| :--- | :--- |
| Mystery icons without labels on primary actions | Pair non-obvious icons with short 1–2 word labels; reserve icon-only controls for universal symbols with tooltips. |
| Flat text masquerading as a button | Give standalone actions a sculpted surface or crisp edge at rest; toolbar items show a crisp sculpted frame on hover/press. |
| Heavy drop shadows or translucent blur stacks | Use opaque, softly lit surfaces with crisp edges and subtle directional highlights to protect clarity and battery life. |
| Hover-only discovery for core features | Keep essential controls visible at rest; hover reinforces affordance rather than hiding tools. |
| Auto-hiding scrollbars or hairline-only splitters | Show scrollbars clearly whenever content overflows, and add forgiving invisible hit margins around resize dividers. |
| Vague or blaming alerts ("Error 0x04", "You entered invalid data") | State plainly what happened, reassure what wasn't lost, and give one clear button to fix or retry. |

### Naming, Voice & Tone

**Voice (constant everywhere):** Calm, direct, and grounded—like a clear road sign, not a chatty mascot and not a compiler log.

**Naming & Capitalization Rules**
- **Sentence case by default:** Use sentence case for buttons, menus, tabs, tooltips, checkboxes, dialog titles, and section headings (`Save changes`, `Show file previews`). Reserve Title Case strictly for app names and proper nouns.
- **Outcome-first action buttons:** Name buttons after the action they perform—`Delete draft`, `Save copy`, `Keep editing`—not generic `OK`, `Yes`, or `No` when the stakes matter.
- **Positive toggle phrasing:** State what happens when a switch or checkbox is **on** (`Play sound on completion`, not `Disable completion sound`) so users never untangle double negatives.
- **One concept, one word:** Pick a single user-facing term per object and keep it identical across menus, dialogs, status text, and help (`Folder` everywhere—never switching to `Directory` or `Path` mid-app).
- **Accessible & translatable strings:** Always author full sentences inside Qt's `tr()` / `qsTr()` instead of concatenating fragments. Keep each control's `QAccessible` name matched to its visible label so keyboard/screen-reader users hear what sighted users read.

**Tone by Situation**

| Context | Rule | Example |
| :--- | :--- | :--- |
| Routine action / confirmation | Brief and matter-of-fact; skip exclamation marks. | `Saved to Documents.` |
| Empty state | Explain what belongs here and offer one starting action. | `No notes yet. Create your first note to get started.` |
| Confirmation dialog | Name the item and exact consequence in the heading and primary button. | Heading: `Delete "Budget 2026"?` · Buttons: `Cancel` / `Delete file` |
| Error or failure | Say what failed, reassure what is safe, and offer the next step. | `Couldn't open this file because it's moved or renamed. Locate file or close this tab.` |

### Shared Qt6 Mapping Architecture

Every chapter defines each rule across three layers:
1. **Abstract Token** — logical units and semantic roles (e.g., `control.height.default`, `surface.raised`, `text.primary`).
2. **Qt6 Widgets Target** — implemented via a shared `QProxyStyle`/`QStyle`, `QPalette` roles, `QSizePolicy`, and `QAccessible`.
3. **Qt6 Quick Target** — implemented via a shared QML theme singleton (`Theme.qml`) feeding custom `QtQuick.Controls` templates with identical geometry, palette, and motion.

## Chapter 2: Spatial Geometry & Density

All dimensions are specified in **logical pixels (`px`)**—device-independent units that Qt6 multiplies by the display's `devicePixelRatio` (DPR) automatically. Physical pixel snapping is handled at paint time, never baked into layout math.

### Base Grid & Spacing Scale

Layout rhythm uses a **4 px base unit**. Every margin, gap, padding, and control height snaps to a multiple of 4 px (with **2 px** reserved strictly for micro-alignment such as border thickness, focus-ring offsets, and scrollbar insets).

| Token | Value | Purpose |
| :--- | :--- | :--- |
| `space.micro` | `2 px` | Optical micro-nudges, scrollbar thumb inset, focus-ring gap |
| `space.1` | `4 px` | Tight internal pairing (icon edge to badge, compact label stack) |
| `space.2` | `8 px` | Gap between icon and text label inside a button or row |
| `space.3` | `12 px` | Gap between sibling controls in the same group |
| `space.4` | `16 px` | Standard horizontal control padding, card padding, form row spacing |
| `space.5` | `20 px` | Window inner margins on narrow/dialog views |
| `space.6` | `24 px` | Standard window/workspace padding, gap between distinct control groups |
| `space.8` | `32 px` | Major section separation inside spacious forms and settings pages |

### Control Heights & Hit Targets

| Token | Height / Size | Visual Anchor | Usage |
| :--- | :--- | :--- | :--- |
| `control.height.default` | `36 px` | `16 px` horizontal pad | Standard push buttons, text fields, combo boxes, spin boxes |
| `control.height.prominent` | `40 px` | `20 px` horizontal pad | Primary dialog CTA, global search bar, empty-state action |
| `control.height.inline` | `28 px` | `12 px` horizontal pad | Filter chips, removable tags, secondary inline table actions |
| `control.height.icon_btn` | `36 × 36 px` | `18–20 px` centered icon | Standalone icon buttons (universal symbols only) |
| `control.row.list` | `40 px` | `12 px` horizontal pad | Sidebar navigation rows, single-line list items, menu rows |
| `control.row.table` | `36 px` | `12 px` horizontal pad | Data table rows (two-line rows expand to `56 px`) |
| `control.target.min` | `32 × 32 px` | Visual may be smaller | Minimum clickable hit box for checkboxes (`20 px` visual), radios (`20 px`), and disclosure arrows (`16 px`) |

### Vertical Chrome Budget (Laptop Viewport Protection)

| Band | Height | Rule |
| :--- | :--- | :--- |
| Primary header / toolbar | `48 px` | Holds `36 px` controls with `6 px` vertical breathing room. Always present when window has top actions. |
| Secondary band (optional) | `40 px` | Tabs, path bar, or filter row. Maximum **one** secondary band above content. |
| Workspace canvas | Remaining height | Must keep **>= 84% of vertical height** on a `720 px`-tall window (`>= 88%` with single band). |
| Bottom status bar (optional) | `28 px` | Only when live background state genuinely helps users; omit if empty. |

**Hard ceiling:** Top chrome never exceeds **`88 px`** (`48 + 40`), and combined top + bottom chrome never exceeds **`116 px`** (`48 + 40 + 28`).

### Corner Radii & Structural Edges

| Token | Value | Applied To |
| :--- | :--- | :--- |
| `radius.xs` | `4 px` | Checkboxes, tooltips, menu item hover highlights, inline badges |
| `radius.sm` | `6 px` | Buttons, text fields, combo boxes, spin boxes, segmented controls |
| `radius.md` | `10 px` | Cards, popovers, dropdown menus, floating toolbars, callout banners |
| `radius.lg` | `12 px` | Dialogs, sheets, primary framed content panes |
| `radius.pill` | `999 px` | Toggle switches, counter pills, status dots only |
| `border.width.crisp` | `1 px` | Outer sculpted control edges, pane dividers, card outlines |
| `focus.ring.width` | `2 px` | Drawn outside the control border with `2 px` offset (`space.micro`) |
| `splitter.visual` / `splitter.hit` | `1 px` / `8 px` | Thin crisp divider line centered inside an `8 px` draggable touchpad zone |
| `scrollbar.track` / `scrollbar.thumb` | `12 px` / `8 px` | Always visible when content overflows; `2 px` inset on each side of thumb |

### Responsive Window Breakpoints (Laptop Tiling)

| Mode | Logical Width | Layout Behavior |
| :--- | :--- | :--- |
| Wide | `>= 1200 px` | Persistent navigation sidebar (`240 px`) + flexible workspace + optional inspector (`280 px`). |
| Standard | `900–1199 px` | Sidebar (`220 px`) + flexible workspace. Inspector opens as a toggleable overlay drawer. |
| Narrow (half-screen tile) | `640–899 px` | Sidebar collapses to a toggleable drawer (or labeled icon rail if `<= 5` views). Forms stack to 1 column. |
| Minimum floor | `480–639 px` | Single-pane view with clear back navigation; primary actions stay `36 px` tall and overflow into a `More` menu. |

### Reading & Form Width Caps

- **Body prose / help text:** Max `680 px` line measure (`~60–75` characters).
- **Single-column forms / settings panels:** Max `720 px`, left-aligned or centered consistently within the workspace pane.
- **Dialogs:** `400 px` (simple confirmation), `520 px` (standard input dialog), `680 px` (multi-section preferences). Vertical height caps at `80%` of the parent window with an internal scrollable body and pinned footer buttons (`Cancel` / primary action).

### Three-Layer Qt6 Mapping (Geometry)

| Abstract Token | `Qt6::Widgets` (`QProxyStyle` / `QLayout`) | `Qt6::Quick` (`Theme.qml` / `QtQuick.Controls`) |
| :--- | :--- | :--- |
| `control.height.default` (`36 px`) | `sizeFromContents()` floor of `36` for `CT_PushButton`, `CT_LineEdit`, `CT_ComboBox`, `CT_SpinBox` | `implicitHeight: Theme.controlHeightDefault` (`36`) in control templates |
| `space.4` / `space.6` (`16 / 24 px`) | `PM_LayoutHorizontalSpacing = 12`, `PM_LayoutVerticalSpacing = 16`, `PM_LayoutLeftMargin`..`Bottom = 24` | `spacing: Theme.space3` / `Theme.space4`, `padding: Theme.space6` on `Page`/`Pane` |
| `control.target.min` (`32 × 32 px`) | Expand `hitTest` / `subElementRect()` and `QSize::expandedTo(QSize(32, 32))` for `CheckBox`/`RadioButton` | `implicitWidth/Height: Math.max(32, ...)` on `AbstractButton` delegates |
| `scrollbar.track` (`12 px`) | `PM_ScrollBarExtent = 12`, `PM_ScrollBarSliderMin = 36` | `ScrollBar.implicitWidth: 12` (vertical), `implicitHeight: 12` (horizontal), `policy: ScrollBar.AsNeeded` |
| `splitter.hit` (`8 px`) | `PM_SplitterWidth = 8`, paint centered `1 px` crisp line inside `drawPrimitive(PE_IndicatorDockWidgetResizeHandle)` | `SplitView.handle` item `implicitWidth: 8`, centered `1 px` `Rectangle` |
| `border.width.crisp` (`1 px`) | `PM_DefaultFrameWidth = 1`, crisp antialiased edge aligned to DPR | `border.width: Theme.borderCrisp` (`1`) with integer-rounded stroke offset at non-integer DPR |

**Fractional-DPR edge rule:** At non-integer scaling (`1.25×`, `1.5×`), align `1 px` structural edges to the physical pixel grid (`qRound(1.0 * dpr) / dpr` in `QPainter` or rounded stroke coordinates in QML) so sculpted borders stay sharp.

## Chapter 3: Typography & Scaling

### Font Selection Criteria (Family-Agnostic)

Any primary UI font and monospace companion must provide:
- **Generous x-height:** Tall lowercase bodies stay legible at normal laptop distance without oversized text.
- **Unambiguous glyph shapes:** Clearly distinct `I`, `l`, `1` and `O`, `0`.
- **Open counters and apertures:** Rounded letters (`c`, `e`, `a`, `s`) stay open at `12–14 px`.
- **Complete four-weight ramp:** True `Regular (400)`, `Medium (500)`, `SemiBold (600)`, and `Bold (700)` weights—no faux bold or thin hairline weights.
- **Tabular numerals:** Fixed-width digits (`0–9`) for tables, progress percentages, timers, and aligned columns.

### Complete Type Ramp

| Token | Size | Line Height | Weight | Tracking | Primary Use |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `type.display` | `28 px` | `36 px` | `600` (SemiBold) | `-0.02 em` | Empty-state hero titles, first-run welcome headers (rare) |
| `type.title.page` | `20 px` | `28 px` | `600` (SemiBold) | `-0.01 em` | Top-level view titles, major dialog titles |
| `type.title.section` | `16 px` | `24 px` | `600` (SemiBold) | `0` | Section headings, card headers, preference groups |
| `type.prose` | `15 px` | `24 px` | `400` (Regular) | `0` | Long-form descriptions, help text, release notes (max `680 px` wide) |
| `type.body` | `14 px` | `20 px` | `400` (Regular) | `0` | Standard UI text, list item titles, table cell content |
| `type.control` | `14 px` | `20 px` | `500` (Medium) | `0` | Push buttons, active tabs, navigation items (`8 px` top/bottom air in `36 px` controls) |
| `type.label` | `13 px` | `18 px` | `500` (Medium) | `0.01 em` | Form field labels, table column headers, toolbar group labels |
| `type.caption` | `12 px` | `16 px` | `400` (Regular) | `0.01 em` | Helper text, timestamps, status bar, tooltips, badges |
| `type.mono` | `13 px` | `20 px` | `400` (Regular) | `0` | File paths, keyboard shortcuts, aligned numeric readouts |

**Hard floor:** Never render readable UI text smaller than **`12 px`** logical.

### Weight Hierarchy & Emphasis

- **`400` (Regular):** Continuous reading text, inactive items, helper descriptions, table data.
- **`500` (Medium):** Interactive labels (buttons, tabs, nav rows) and field labels.
- **`600` (SemiBold):** Hierarchy headings (`page`, `section`, `display`) and the active navigation item.
- **`700` (Bold):** Urgent warnings, short key figures, or user-authored bold prose.
- **Rejected weights:** Never use `Thin (100)`, `ExtraLight (200)`, or `Light (300)` for UI chrome.

### Vertical Metrics, Alignment & Overflow

- **Optical centering:** Center single-line labels inside `36 px` buttons and `40 px` rows using **cap-height / visual center**, never assuming the raw font bounding box is symmetric.
- **Wrapped line spacing:** Multi-line dialogs and helper blocks use at least `1.4×` line height (`type.prose` = `1.6×`); never compress below `1.3×`.
- **Underlines and mnemonics:** Minimum `1 px` logical thick, placed below the baseline without cutting through descenders (`g`, `j`, `p`, `q`, `y`).
- **Truncation:** Elide at the **end** for prose/titles and in the **middle** for filenames/paths where extensions matter. Always expose the full text via tooltip and accessible name.
- **Number alignment:** Enable **tabular numerals (`tnum`)** in tables, counters, progress indicators, and timers.

### Fractional DPR & Laptop Scaling Rules

- **Scale-factor policy:** Use pass-through fractional DPR rather than rounding up to integer multiples.
- **Logical-pixel sizing (`pixelSize`):** Match font sizing to layout logical pixels across both Widgets and Quick.
- **Hinting balance:** At `>= 1.5×` DPR, prefer **light or no vertical hinting** to preserve natural glyph proportions. At `1.0×–1.25×`, use **light vertical hinting** so horizontal stems remain crisp.
- **Antialiasing on dynamic surfaces:** Use **grayscale antialiasing** on tinted, sculpted, or animated surfaces. Subpixel rendering is permitted only on solid opaque backgrounds at `1.0×` DPR with verified RGB layout.
- **User text-scale multiplier:** Support `0.9×–1.4×` seamlessly; control heights grow via `fontMetrics.height + verticalPadding` rather than clipping inside a fixed `36 px` box.

### Three-Layer Qt6 Mapping (Typography)

| Abstract Token | `Qt6::Widgets` (`QFont` / `QFontMetrics` / `QStyle`) | `Qt6::Quick` (`Theme.qml` / `Text` / `Controls`) |
| :--- | :--- | :--- |
| `type.body` (`14 / 20 / 400`) | `font.setPixelSize(14); font.setWeight(QFont::Normal);` | `font.pixelSize: Theme.typeBodySize; font.weight: Font.Normal; lineHeight: 20; lineHeightMode: Text.FixedHeight` |
| `type.control` (`14 / 20 / 500`) | `font.setPixelSize(14); font.setWeight(QFont::Medium);` | `font.pixelSize: Theme.typeControlSize; font.weight: Font.Medium` |
| `type.title.section` (`16 / 24 / 600`) | `font.setPixelSize(16); font.setWeight(QFont::DemiBold);` | `font.pixelSize: Theme.typeSectionSize; font.weight: Font.DemiBold; lineHeight: 24; lineHeightMode: Text.FixedHeight` |
| `type.caption` (`12 / 16 / 400`) | `font.setPixelSize(12); font.setWeight(QFont::Normal);` | `font.pixelSize: Theme.typeCaptionSize; font.weight: Font.Normal; lineHeight: 16; lineHeightMode: Text.FixedHeight` |
| DPR rounding policy | `QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);` | Same application-level call before constructing `QQmlApplicationEngine` |
| Dynamic height growth | `qMax(36, fm.height() + 16)` in `QStyle::sizeFromContents()` | `implicitHeight: Math.max(Theme.controlHeightDefault, label.implicitHeight + 16)` |
| Antialiasing / hinting | `font.setHintingPreference(dpr >= 1.5 ? QFont::PreferNoHinting : QFont::PreferVerticalHinting);` | Same `QFont` helper; `Text.NativeRendering` at `1.0×`, `Text.QtRendering` at fractional DPR |
| Tabular numerals | `QFont::setFeature(QFont::Tag("tnum"), 1)` | `font.features: ({ "tnum": 1 })` |

## Chapter 4: Color Roles, Contrast & Depth

### Surface Depth Hierarchy (Four Opaque Tiers)

| Tier | Token | Role | How It Separates |
| :--- | :--- | :--- | :--- |
| 0 — Sunken | `surface.sunken` | Text-field wells, scrollbar tracks, inset preview bays, sidebar backdrops | Slightly darker than `base` + crisp `1 px` top/outer border |
| 1 — Base | `surface.base` | Main window canvas and neutral workspace background | Primary neutral ground plane |
| 2 — Raised | `surface.raised` | Cards, grouped preference panels, toolbar bands, active tabs | Slightly lighter than `base` + `1 px` subtle divider edge |
| 3 — Control / Overlay | `surface.control` / `surface.raised` + contact shadow | Push buttons, combo boxes, popovers, dropdown menus, dialogs | Crisp `border.crisp` edge + subtle sculpting gradient + tight shadow |

### Verified Light & Dark Semantic Palette

Contrast ratios below are mathematically verified against WCAG 2.1 relative luminance. Primary and secondary text exceed **AA (`4.5:1`)** with wide margin; interactive control boundaries (`border.crisp`) exceed **Non-Text Contrast (`3.0:1`)** against every surrounding surface (`surface.base`, `surface.raised`, and `surface.control`).

| Semantic Token | Light Hex | Dark Hex | Verified WCAG Ratio |
| :--- | :--- | :--- | :--- |
| `surface.sunken` | `#EAECEF` | `#14171C` | Recessed ground tier |
| `surface.base` | `#F4F6F8` | `#1B1F26` | Primary ground tier |
| `surface.raised` | `#FFFFFF` | `#242A33` | Elevated card / pane tier |
| `surface.control` | `#F9FAFB` | `#2A313C` | Resting sculpted control fill |
| `surface.control_hover` | `#FFFFFF` | `#333B48` | Pointer hover fill |
| `surface.control_pressed` | `#E4E7EC` | `#1F242C` | Active press / depressed fill |
| `border.subtle` | `#D5DAE1` | `#353E4B` | Non-interactive separators, card dividers |
| `border.crisp` | `#7D8796` | `#747F91` | **Light:** `3.35–3.63:1` · **Dark:** `3.24–4.08:1` |
| `text.primary` | `#1A2029` | `#ECEFF4` | **Light:** `15.11:1` · **Dark:** `14.34:1` (vs. `surface.base`) |
| `text.secondary` | `#4B5563` | `#B0B8C4` | **Light:** `6.98:1` · **Dark:** `8.26:1` (vs. `surface.base`) |
| `text.disabled` | `#6B7280` | `#7A8494` | Intentionally muted (never used for active info) |
| `accent.base` | `#1F64B8` | `#5A9CF0` | **Light:** `5.42:1` · **Dark:** `5.86:1` (vs. `surface.base`) |
| `accent.hover` | `#1A549C` | `#72ACF5` | Primary action hover fill |
| `accent.text_on` | `#FFFFFF` | `#0E1724` | **Light:** `5.88:1` · **Dark:** `6.38:1` (on `accent.base`) |
| `accent.soft_bg` | `#E3EEF9` | `#1E324A` | Selected nav row / highlight tint (`13.93:1` / `11.31:1` primary text) |
| `focus.ring` | `#1F64B8` | `#72ACF5` | **Light:** `5.42:1` · **Dark:** `7.03:1` (vs. `surface.base`) |
| `status.success` | `#1B6E3E` | `#5CC784` | **Light:** `5.79:1` · **Dark:** `7.84:1` (vs. `surface.base`) |
| `status.warning` | `#8A5300` | `#E5A94C` | **Light:** `5.84:1` · **Dark:** `7.96:1` (vs. `surface.base`) |
| `status.danger` | `#B42318` | `#F27D72` | **Light:** `6.07:1` · **Dark:** `6.26:1` (vs. `surface.base`) |

*Custom accents:* Replacement hues for `accent.base` must maintain `>= 4.5:1` with `accent.text_on` and `>= 3.0:1` against `surface.base`.

### The Lightly Sculpted Control Recipe

1. **Top-to-bottom micro-gradient (resting controls):** `3%–5%` vertical luminance drop (`#FFFFFF` → `#EEF1F5` light; `#313946` → `#252C36` dark).
2. **Crisp outer edge (`1 px`):** Stroke with `border.crisp` snapped to physical pixels.
3. **Inner top highlight (`1 px`):** Horizontal glint just inside the top edge (`rgba(255,255,255,0.65)` light; `rgba(255,255,255,0.08)` dark).
4. **Tight grounding shadow:**
   - Resting buttons: `0 px` x, `1 px` y, `2 px` blur, `rgba(16,24,40,0.08)` light / `rgba(0,0,0,0.28)` dark.
   - Popovers & dropdown menus: `0 px` x, `4 px` y, `12 px` blur, `rgba(16,24,40,0.12)` light / `rgba(0,0,0,0.40)` dark, paired with a crisp `1 px` border.
5. **Pressed inversion:** Flatten to `surface.control_pressed`, remove outer grounding shadow, and flip the top highlight to a faint top inner shadow (`rgba(16,24,40,0.10)` light / `rgba(0,0,0,0.35)` dark).
6. **Sunken wells:** Text fields and search bars use `surface.raised` (Light) or `surface.sunken` (Dark) with `1 px` `border.crisp` and a faint `1 px` dark inner top edge.

### Contrast, Color Blindness & High-Contrast Mode

- **Never use color alone:** Pair status colors with distinct icons or short text labels.
- **Two-part focus ring:** `2 px` solid `focus.ring` drawn `2 px` outside the control border (`space.micro`).
- **High-contrast flattening:** Under OS high-contrast mode, collapse gradients to flat solid fills, remove drop shadows, and promote `border.subtle` dividers to `border.crisp`.

### Three-Layer Qt6 Mapping (Color & Depth)

| Abstract Token | `Qt6::Widgets` (`QPalette` / `QStyle`) | `Qt6::Quick` (`Theme.qml` / `Controls`) |
| :--- | :--- | :--- |
| `surface.base` / `surface.raised` | `QPalette::Window` / `QPalette::Base` | `Theme.surfaceBase` / `Theme.surfaceRaised` |
| `surface.sunken` | `QPalette::AlternateBase` (or custom input-well role) | `Theme.surfaceSunken` |
| `surface.control` | `QPalette::Button` | `Theme.surfaceControl` |
| `text.primary` / `text.secondary` | `QPalette::WindowText` & `Text` / `QPalette::PlaceholderText` & custom muted role | `Theme.textPrimary` / `Theme.textSecondary` |
| `accent.base` / `accent.text_on` | `QPalette::Highlight` & `Accent` / `QPalette::HighlightedText` | `Theme.accentBase` / `Theme.accentTextOn` |
| `border.crisp` / `border.subtle` | Custom `QStyle` helper derived from `QPalette::Mid` / `Midlight` (verified `>= 3.0:1`) | `Theme.borderCrisp` / `Theme.borderSubtle` |
| Sculpting gradient & bevel | `QLinearGradient` + `1 px` top glint in `QProxyStyle::drawControl(CE_PushButtonBevel)` | `Rectangle { gradient: Gradient { ... } }` + `1 px` top highlight `Rectangle` |
| Focus ring | Painted outside widget rect in `drawPrimitive(PE_FrameFocusRect)` with `2 px` pen | `Rectangle` overlay anchored at `-4 px` (`2 px` gap + `2 px` ring), visible on `visualFocus` |
| Disabled state | `QPalette::Disabled` color group (flat fill, no gradient/shadow, `text.disabled`) | `enabled ? ... : ...` switching to flat `surface.sunken` and `text.disabled` |

## Chapter 5: Control Anatomy & States

### Universal Seven-State Matrix

Focus and hover are **independent states**—a keyboard-focused button hovered by the touchpad displays *both* the hover surface and the outer focus ring.

| State | Fill / Surface | Edge & Bevel | Content / Foreground | Shadow & Focus Ring |
| :--- | :--- | :--- | :--- | :--- |
| Rest | Sculpted gradient (`surface.control` / `accent.base` for primary) | `1 px` `border.crisp` + `1 px` inner top glint | `text.primary` (`accent.text_on` on primary) | Tight `1 px` grounding shadow |
| Hover | Lightened fill (`surface.control_hover` / `accent.hover`) | `1 px` `border.crisp` | Same as rest | Subtle `1 px` grounding shadow |
| Pressed | Flat depressed fill (`surface.control_pressed`) | `1 px` `border.crisp` + faint top inner shadow | Shift visual content down `1 px` (`0` if reduced motion) | Outer shadow **removed** |
| Focused (keyboard) | Inherits rest/hover fill | Inherits border | Same as rest | `2 px` solid `focus.ring`, `2 px` outside border (`space.micro`) |
| Checked / On | `accent.base` solid (or subtle `3%` vertical gradient) | `1 px` crisp accent edge | `accent.text_on` glyph | Tight `1 px` grounding shadow |
| Indeterminate (mixed) | `accent.base` solid (or `accent.soft_bg` for parent list rows) | `1 px` crisp accent border | Centered `10 × 2 px` horizontal bar (`accent.text_on`) | Tight `1 px` grounding shadow |
| Disabled | Flat `surface.sunken` (no gradient, no top glint) | `1 px` `border.subtle` | `text.disabled` | No shadow; non-focusable |

**Transition timing:** `80 ms` ease-out for hover, `60 ms` for press, `120 ms` ease-out for toggle/switch thumb travel. Under reduced motion, all transitions snap instantly (`0 ms`).

### Core Control Specifications

1. **Push Buttons (Standard, Primary, Destructive, Icon-Only)**
   - Height: `36 px` default (`40 px` prominent); min width `88 px` for text buttons; `36 × 36 px` for icon-only (`18–20 px` centered icon).
   - Padding: `16 px` horizontal (`space.4`), `8 px` icon-to-label gap (`space.2`), `type.control` (`14 / 20 / 500`), `radius.sm` (`6 px`).
   - Variants: Standard sculpted; Primary (`accent.base`, max one per visible pane/dialog); Destructive (filled `status.danger` in final confirmation dialogs only; neutral sculpted button with `status.danger` label/icon inside regular panels).

2. **Text Field & Search Input**
   - Height: `36 px` (`40 px` global search); multi-line editors `>= 96 px` (3+ visible lines).
   - Surface: Recessed Tier 0 well (`surface.raised` Light / `surface.sunken` Dark) with `1 px` `border.crisp` and faint inner top shadow.
   - Padding: `12 px` horizontal (`space.3`); optional `18 px` leading icon or trailing `28 × 28 px` clear button (`×`).
   - Typography: `type.body` (`14 / 20 / 400`); placeholder in `text.secondary`.
   - Error state: `1 px` `status.danger` border plus `type.caption` message and warning icon `4 px` below.

3. **CheckBox**
   - Visual box: `20 × 20 px`, `radius.xs` (`4 px`); minimum clickable hit height `32 px` spanning box and label (`8 px` gap).
   - Glyphs: `2 px`-stroke rounded checkmark (`Checked`) or `10 × 2 px` centered bar (`Indeterminate`).

4. **Radio Button**
   - Visual circle: `20 × 20 px` (`radius.pill`), `border.crisp` ring at rest; minimum clickable hit height `32 px` spanning circle and label (`8 px` gap).
   - Selected state: `accent.base` fill with centered `8 × 8 px` dot (`accent.text_on`).

5. **Toggle Switch**
   - Use strictly for **immediate** on/off settings; use CheckBox inside forms requiring `Save` / `Apply`.
   - Track: `44 × 24 px` pill (`radius.pill`); thumb: `18 × 18 px` sculpted circle with `3 px` inset, `1 px` grounding shadow, and `120 ms` ease-out travel. Always paired with a visible label.

6. **Combo Box / Dropdown**
   - Height: `36 px`, `radius.sm` (`6 px`), matching push-button sculpted fill + `border.crisp`, `16 px` down-chevron `12 px` from trailing edge.
   - Popup menu: `radius.md` (`10 px`), `surface.raised`, `border.crisp`, popover shadow (`0, 4, 12 px`). Menu rows `36 px` tall (`4 px` menu padding, `radius.xs` hover highlight in `accent.soft_bg`).

7. **Slider (Continuous & Stepped)**
   - Track: `6 px` tall recessed pill (`surface.sunken`); active fill left of thumb uses `accent.base`.
   - Thumb: `20 × 20 px` sculpted circle (`1 px` `border.crisp`, `1 px` grounding shadow); expands to `22 px` border emphasis on press/focus.
   - Hit target: `32 px` tall invisible interactive strip; always pair with a tabular-numeral readout and arrow-key control (`±1` / `±10%` with Shift).

8. **Tabs & Segmented Control**
   - Segmented control: Recessed `surface.sunken` track (`36 px` tall, `radius.sm`, `3 px` inner pad) holding `30 px` segments; active segment rises as a sculpted `surface.raised` pill with `1 px` crisp edge + tiny shadow.
   - Underline tabs: `40 px` tall row, `type.control` labels (`16 px` horizontal padding). Active tab shows `text.primary` (`600` SemiBold) and a `3 px` rounded `accent.base` bottom indicator sitting on a `1 px` `border.subtle` baseline.

### Three-Layer Qt6 Mapping (Controls)

| Control / State | `Qt6::Widgets` (`QProxyStyle` / `QStyle::State`) | `Qt6::Quick` (`QtQuick.Controls` template) |
| :--- | :--- | :--- |
| Hover / Press / Focus | `State_MouseOver`, `State_Sunken`, `State_HasFocus` | `control.hovered`, `control.down`, `control.visualFocus` |
| Checked / Mixed / Disabled | `State_On`, `State_NoChange`, `!State_Enabled` | `control.checked`, `control.checkState === Qt.PartiallyChecked`, `!control.enabled` |
| PushButton | `CE_PushButtonBevel` + `CE_PushButtonLabel` (`minWidth = 88`, `height = 36`) | `Button` background `Rectangle` + `contentItem` (`implicitHeight: Theme.controlHeightDefault`) |
| TextField / LineEdit | `PE_PanelLineEdit` (sunken well + inner top shadow + `2 px` focus ring) | `TextField` background `Rectangle` (`surfaceSunken` Dark / `surfaceRaised` Light) |
| CheckBox / RadioButton | `PE_IndicatorCheckBox` / `PE_IndicatorRadioButton` (`20 × 20` visual inside `>= 32` hit rect) | `CheckBox` / `RadioButton` `indicator` (`20 × 20`) inside `implicitHeight: Math.max(32, ...)` |
| Toggle Switch | Custom checkable `QAbstractButton` (`44 × 24` pill, `18` thumb, `QVariantAnimation` `120 ms`) | `Switch` `indicator` (`44 × 24`) with `NumberAnimation { duration: reducedMotion ? 0 : 120 }` |
| Slider | `CC_Slider` (`6 px` track, `20 px` handle, `32 px` bounding height) | `Slider` `background` (`height: 6`) + `handle` (`20 × 20`) inside `implicitHeight: 32` |
| Transition timing | `QVariantAnimation` (`80 / 60 / 120 ms`), gated by reduced-motion flag | `Behavior on color` / `Behavior on x` gated by `Theme.motionEnabled` |

## Chapter 6: Windowing, Navigation & Dialogs

### Header & Toolbar Chrome

- **Primary band (`48 px` tall, `surface.raised`, `1 px` `border.subtle` bottom divider):**
  - Left zone: Sidebar toggle (when collapsible) + view title (`type.title.page` or `type.title.section`).
  - Center/flexible zone: Optional single search field (`36 px` tall, max `360 px` wide) or quiet spacer.
  - Right zone: At most **1 primary CTA**, **2–4 secondary controls**, and an explicit **`More` menu (`⋮` or `⋯` with tooltip)**.
- **Secondary band (`40 px` tall, optional):** Strictly one purpose (tabs, path bar, or filter chips). Omit when empty.
- **Graceful overflow:** When narrowing below `900 px`, move lower-priority items right-to-left into the `More` menu rather than shrinking controls below `36 px`.
- **Title-bar harmony:** Avoid redundant stacked title + header strips wherever native window framing integrates cleanly.

### Sidebar Navigation

- **Widths:** `240 px` Wide (`>= 1200 px`), `220 px` Standard (`900–1199 px`), collapsible overlay drawer below `900 px`.
- **Row anatomy:** `40 px` tall (`control.row.list`), `radius.sm` (`6 px`), `12 px` horizontal inset, `18–20 px` icon + `type.control` label in sentence case.
- **Active indicator:** `accent.soft_bg` fill, `600` (SemiBold) `text.primary` label, and a `3 px` wide vertical `accent.base` bar on the leading edge.
- **Hierarchy limit:** Maximum **two levels** (group heading + items).

### Command Access & Discoverability

1. **Visible workspace controls** cover the 80% daily tasks with clear labels and sculpted edges.
2. **Organized menu / `More` list** groups remaining tasks under plain headings (max 10–12 items per section).
3. **Optional Command Search (`Ctrl+K`):** Centered `520 px` popover listing matching actions alongside right-aligned shortcut badges (`type.mono`, `type.caption`).
4. **Shortcut parity:** Always display active keyboard shortcuts right-aligned inside menu rows.

### Feedback Ladder (Non-Modal Before Modal)

| Level | Component | When to Use | Dismissal |
| :--- | :--- | :--- | :--- |
| 1 — Inline | Helper text / validation message (`type.caption`) beside or below control | Field errors, character limits, setting hints | Clears automatically when fixed |
| 2 — Toast | Bottom-center floating pill (`surface.raised`, `border.crisp`, popover shadow, `40 px` tall) | Routine confirmations (`Saved`) or **undoable actions** (`Archived · Undo`) | Auto-dismisses after `4 s` (`8 s` with `Undo`); pauses on hover/focus |
| 3 — Banner | Full-width strip inside workspace top (`40 px` tall, soft status tint + icon + text) | Persistent non-blocking notices (`Offline — changes will sync later`) | Manual dismiss (`×`) or auto-clears |
| 4 — Modal Dialog | Centered sheet (`surface.raised`, `radius.lg`, dimmed scrim) | **Only** irreversible actions or blocking required input | Explicit action button or `Cancel` / `Esc` |

### Dialog Anatomy & Safe Defaults

- **Widths:** `400 px` (simple confirmation), `520 px` (standard input), `680 px` (multi-section preferences).
- **Height cap:** Max `80%` of parent window height; body scrolls internally while header and footer remain pinned.
- **Scrim:** `rgba(15,20,28,0.32)` light / `rgba(0,0,0,0.52)` dark.
- **Footer buttons:** Right-aligned group, `12 px` gap (`space.3`), `88 px` min width, `36 px` height (`40 px` single hero prompt): `Cancel` left, outcome-first primary/destructive action right.
- **Keyboard contract:** `Esc` always cancels. `Enter` triggers primary action **except** inside multi-line inputs or destructive confirmations (where initial focus rests safely on `Cancel`).

### Window-State Persistence

- **Remember:** Logical size, position, maximized/full-screen state, sidebar open/width, splitter ratios, and last active tab.
- **Safety clamp on restore:** Verify restored geometry intersects an active screen's available area. If an external monitor is disconnected, recenter and clamp onto the primary laptop screen.
- **Fresh-launch default:** Open centered at a comfortable laptop ratio (e.g., `1080 × 700 px` logical).

### Three-Layer Qt6 Mapping (Windowing & Navigation)

| Pattern | `Qt6::Widgets` | `Qt6::Quick` (`QML`) |
| :--- | :--- | :--- |
| Main frame & chrome | `QMainWindow` + single `QToolBar` (`fixedHeight = 48`, `movable = false`) + optional `QStatusBar` (`28 px`) | `ApplicationWindow` with `header: ToolBar { implicitHeight: 48 }` + optional `footer` (`28 px`) |
| Sidebar navigation | `QSplitter` or `QHBoxLayout` + `QListWidget`/`QListView` (`40 px` delegate), collapsible drawer on `< 900 px` | `RowLayout` / `SplitView` + `ListView` (`40 px` delegate), switching to `Drawer` when `window.width < 900` |
| Command palette / popover | Frameless `QDialog` (`520 px`, `QLineEdit` + `QListView`) | `Popup { modal: true; dim: true; width: 520 }` with `TextField` + `ListView` |
| Toast notification | Non-focus-stealing overlay `QWidget` bottom-center (`24 px` offset) with hover-paused `QTimer` | `Popup` (`modal: false; focus: false`) anchored `parent.height - height - 24` with hover-paused `Timer` |
| Modal dialog | `QDialog` (`setModal(true)`, `QDialogButtonBox` pinned footer, `QScrollArea` body) | `Dialog` (`modal: true`, `Overlay.modal` scrim, `ScrollView` content + pinned `footer`) |
| State persistence & clamp | `QSettings` saving `saveGeometry()`, sidebar/splitter state; clamp against `QGuiApplication::screens()` | `QtCore` `Settings` storing `x, y, width, height, visibility`; clamp via `Screen` / C++ helper |

## Chapter 7: Input, Motion & Accessibility

### Keyboard Navigation Contract

Every pointer workflow must be **100% completable by keyboard alone**, with zero hidden traps.

- **Reading-order traversal:** `Tab` moves left-to-right, top-to-bottom (`Shift+Tab` reverses).
- **Composite controls:** Tab bars, segmented controls, radio groups, lists, and sidebars act as **one Tab stop**; arrow keys navigate siblings inside the group.
- **Key meanings:**
  - `Space`: Toggles checkboxes, switches, and radio buttons; activates focused button.
  - `Enter`: Activates focused button, opens selected item, or triggers dialog primary action (except multi-line inputs and destructive confirmations).
  - `Esc`: Dismisses menus, popovers, drawers, command search, and dialogs—returning focus to the trigger control.
  - `F10` / `Shift+F10` / Menu key: Opens context menu at focused item.
- **No traps & focus restoration:** Closing any dialog, drawer, or deleted row returns focus to its trigger or nearest surviving sibling.

**Baseline Everyday Shortcuts**

| Action | Shortcut | Notes |
| :--- | :--- | :--- |
| Find / filter in view | `Ctrl+F` | Focuses search field and selects existing query |
| Quick command search | `Ctrl+K` | Opens `520 px` command popover (if provided) |
| Undo / Redo | `Ctrl+Z` / `Ctrl+Shift+Z` (or `Ctrl+Y`) | Required for undoable Toast actions |
| New item / tab | `Ctrl+N` / `Ctrl+T` | Standard creation shortcut |
| Save | `Ctrl+S` | Shows non-blocking inline/toast feedback |
| Close view / tab / window | `Ctrl+W` | Prompts only if unsaved work would be lost |
| Settings / preferences | `Ctrl+,` | Opens `680 px` preferences view/dialog |
| Primary action in dialog | `Ctrl+Enter` | Works even from inside multi-line text inputs |

### Touchpad & Pointer Ergonomics

- **Forgiving hit boxes:** `>= 32 × 32 px` interactive targets and `8 px` invisible drag zones around `1 px` splitters.
- **Accidental-drag protection:** `>= 8 px` movement (`dragThreshold`) before initiating drag-and-drop.
- **Smooth two-finger scrolling:** Support pixel-accurate vertical and horizontal scroll. Do not hijack vertical page scrolling to step unfocused combo boxes or spin boxes.
- **Context menus:** Bind right-click and two-finger tap cleanly to the same actions as `Shift+F10`; never hide essential actions *only* inside context menus.
- **Deliberate zoom:** Restrict `Ctrl + Scroll` / pinch zoom strictly to content canvases/documents/media.

### Motion & Battery Budget

| Interaction | Duration | Easing | Rule |
| :--- | :--- | :--- | :--- |
| Hover color shift | `80 ms` | Ease-out | Subtle feedback without lagging fast pointer sweeps |
| Button press / release | `60 ms` | Linear / Ease-out | Crisp mechanical bevel inversion |
| Toggle / segmented pill travel | `120 ms` | Ease-out | Clear state shift without bounce |
| Popover / menu open & close | `120 ms` / `80 ms` | Ease-out / Ease-in | Subtle fade + `4 px` slide from anchor edge |
| Drawer / sidebar expand & collapse | `180 ms` | Ease-out | Horizontal slide only; zero overshoot |
| Modal dialog enter & exit | `160 ms` / `100 ms` | Ease-out / Ease-in | Fade + gentle `0.97 → 1.0` scale |
| Toast enter & exit | `160 ms` / `120 ms` | Ease-out / Ease-in | Slide up `8 px` + fade |

- **Zero idle animations:** No pulsing dots, shimmering borders, or looping decorative motion.
- **Cheap properties only:** Animate opacity, translation (`x`/`y`), and solid color—avoid animating blur radii, drop shadows, or container layouts.
- **Reduced motion override:** Drop **all** animation durations to `0 ms` while keeping state/focus cues intact.

### Accessibility & Inclusive Compliance

- **Contrast floor:** `>= 4.5:1` for readable text, `>= 3.0:1` for `border.crisp` and `focus.ring` in both Light and Dark themes.
- **High-contrast mode:** Flatten all gradients to solid opaque fills, strip drop shadows, and promote `border.subtle` to `border.crisp`.
- **Non-color signaling:** Every status, active sidebar row (`3 px` bar + SemiBold), and selected tab (`3 px` underline) communicates state through shape, position, or text alongside color.
- **Screen-reader contract:** Accessible names match visible labels; icon-only buttons provide explicit verbs; expose accurate roles and states; announce **toasts** and **inline validation errors** via polite live regions.
- **Dynamic text scaling:** Remain unclipped and scrollable from `0.9×` to `1.4×` user text scale.

### Three-Layer Qt6 Mapping (Input, Motion & Accessibility)

| Requirement | `Qt6::Widgets` | `Qt6::Quick` (`QML`) |
| :--- | :--- | :--- |
| Tab order & grouping | `QWidget::setTabOrder()`, `Qt::TabFocus` vs. `Qt::NoFocus` on passive labels | `KeyNavigation.tab` / `backtab`, `activeFocusOnTab: true`, `FocusScope` |
| Arrow keys in groups | Built-in on `QAbstractItemView` / `QTabBar` / `QButtonGroup` (`autoExclusive`) | `Keys.onLeftPressed` / `onRightPressed` / `onUpPressed` / `onDownPressed` |
| Standard shortcuts | `QAction` + `QKeySequence::Find`, `Undo`, `Redo`, `New`, `Save`, `Close`, `Preferences` | `Action` + `StandardKey.Find`, `StandardKey.Undo`, `StandardKey.Save`, `StandardKey.Close` |
| Drag threshold | `QApplication::setStartDragDistance(8)` | `DragHandler.dragThreshold: 8` |
| Wheel safety on combos/spins | Subclass `wheelEvent()` to `event->ignore()` unless focused | Guard `WheelHandler` / `onWheel` with `enabled: activeFocus` |
| Accessible names & roles | `setAccessibleName()`, `setAccessibleDescription()`, `QAccessible::updateAccessibility()` | `Accessible.name`, `Accessible.role`, `Accessible.checked`, `Accessible.description` |
| Toast live announcement | `QAccessibleEvent(toast, QAccessible::Alert)` on show | `Accessible.role: Accessible.AlertMessage` on toast container |
| Reduced motion detection | Read OS setting / preference into `Theme::motionEnabled()` | Bind `readonly property bool motionEnabled` in `Theme.qml`; gate `duration: Theme.motionEnabled ? ms : 0` |
