# Kute Qt6 Laptop Human Interface Guidelines (Specification v1.2)

A first-principles, token-driven Human Interface Guidelines (HIG) specification for **everyday laptop users** across both **`Qt6::Widgets`** and **`Qt6::Quick` (QML)**.

It fuses three strengths into one cohesive, **100% opaque, battery-friendly** desktop system:
1. **Spacious, Accessible Foundations (`v1.0`)** — `36 px` targets, verified WCAG 2.1 Light/Dark tokens, calm sentence-case language, and full keyboard/touchpad/screen-reader parity.
2. **Swiss Flat Architecture (`v1.1`)** — crisp geometric radii, Swiss flush-left spines, type-led grouping, color-blocked `4 px` accent strips, Pivot navigation, Semantic Jump, static summary tiles, passing progress dots, and inline contextual action bars.
3. **Physical Layering & Structural Craft (`v1.2`)** — single-plane opaque layering (zero translucent blur or refraction shaders): single-plane content flattening, no nested boxes/cards, asymmetric proximity spacing, grouped shared-surface toolbars, calibrated outline-icon stroke weight, concentric corner math, and two-phase press/drag feedback.

## Design Center

- **Target layer:** Both `Qt6::Widgets` and `Qt6::Quick` under one shared abstract token contract
- **Visual language:** **Flat single-plane content** underneath **lightly sculpted, crisp-edged interactive layers** — **100% opaque** (zero blur/refraction overhead)
- **Default density:** Spacious — generous touchpad/pointer targets and breathing room
- **Primary audience:** General everyday laptop users — clarity, legibility, and discoverability first
- **Viewport assumptions:** Wide, vertically scarce laptop screens (16:9, 16:10, 3:2) with dual keyboard + touchpad input and full multi-window tiling

## What v1.2 Adds

| Principle | How It Upgrades Kute's Qt6 Laptop HIG |
| :--- | :--- |
| **Writing-desk layering** (no "glass inside glass") | Content shares **one flat plane**; only **independent interactive/movable objects** get their own raised sculpted layer. Eliminates bento card-soup. |
| **Asymmetric proximity & shared baselines** | Headings sit **closer to what follows** (`8 px` within group) than to what precedes (`16–20 px` between groups, `32 px` between sections); multi-column metrics lock to one horizontal baseline. |
| **Shared-plane toolbar groups** | Sibling buttons belonging to one toolbar share **one sculpted bar** instead of floating as separate little rectangles; draggable/clickable tiles each get their own lifted layer. |
| **Concentric corner math** | Strict formula `radius.inner = max(2 px, radius.outer − padding)` so nested borders keep uniform corner gaps everywhere. |
| **Three-star icon stroke weight** | Outline icons use calibrated **`1.75–2 px` strokes** (neither spindly `1 px` hairlines nor heavy filled blobs) to balance cleanly next to `type.control` text. |
| **Two-phase press & slider drag feel** | Press-down lights/depresses immediately (`60 ms`); slider value tracks pointer with **zero lag** while thumb carries subtle `120 ms` stretch/settle feedback. |
| **No-border layout audit test** | Hide all card fills, borders, shadows, and dividers—if hierarchy collapses, fix spacing, alignment, and type weight before re-adding any line. |

**Intentionally excluded:** Real-time background refraction/lensing shaders and clear transparent windows over chaotic desktop wallpapers (which hurt laptop battery life, break fractional-DPR text crispness, and fail WCAG `>= 4.5:1` contrast when straddling dark/light windows). Where any floating overlay *must* sit over media/photos, apply a **sunglass-style high-contrast opaque/tinted backing** (`>= 90%` opacity dark or light tint) so foreground text stays readable everywhere.

## Contents

1. [Core Axioms & Language](#chapter-1-core-axioms--language)
2. [Spatial Geometry, Single-Plane Grid & Concentric Radii](#chapter-2-spatial-geometry-single-plane-grid--concentric-radii)
3. [Typography, Baselines & Icon Weight](#chapter-3-typography-baselines--icon-weight)
4. [Color Roles, Contrast & Physical Layering](#chapter-4-color-roles-contrast--physical-layering)
5. [Control Anatomy, Shared Bars, Summary Tiles & States](#chapter-5-control-anatomy-shared-bars-summary-tiles--states)
6. [Windowing, Navigation, Pivot & Contextual Bars](#chapter-6-windowing-navigation-pivot--contextual-bars)
7. [Input, Two-Phase Motion & Accessibility](#chapter-7-input-two-phase-motion--accessibility)

## Chapter 1: Core Axioms & Language

### Core Axioms

1. **Obviousness Beats Cleverness**
   Interactive controls must signal that they are interactive at rest. Light sculpting—a gentle tonal gradient, crisp `1 px` edge, and faint inner highlight—lets everyday users spot clickable, draggable, and toggleable controls without hunting with the cursor.
   *Test:* Looking at a still screenshot for two seconds, can someone name every clickable item?

2. **One Plane for Content, One Layer for Controls (No Box Inside Box)**
   Like papers under a sheet of desk glass, text, metrics, charts, and images that belong together share **one flat plane**. Give an element its own raised sculpted surface **only** when it moves, flips, opens, or groups sibling actions independently.
   *Test:* Hide every card background, border, shadow, and divider. Can you still tell what is most important and which items belong together? Fix spacing and typography before re-adding borders.

3. **Space Comes from Subtraction, Not Tiny Controls**
   Generous hit targets and breathing room are non-negotiable. When a laptop screen feels vertically tight, cut redundant toolbars and tuck rare options into clearly labeled menus or drawers—never shrink primary controls.
   *Test:* When you remove 30% of window height (half-screen or small laptop), do controls stay full-sized while secondary chrome collapses?

4. **One Horizontal Plane, One Purpose**
   Laptop screens are wide and short. Avoid stacking multiple full-width horizontal strips above the workspace. Merge related controls into a single band, or place secondary navigation along the left side where horizontal space is plentiful.
   *Test:* Are there more than two horizontal chrome bands between the top screen edge and the user's actual content? If yes, consolidate.

5. **Safe Exploration and Reversible Actions**
   Everyday users gain confidence when mistakes are cheap. Prefer instant, undoable changes over disruptive warning dialogs. Save modal confirmations strictly for irreversible actions or external sends.
   *Test:* Does the app ask "Are you sure?" for an action that could simply offer an **Undo** toast?

6. **Legible Under Imperfect Light**
   Subtle depth assists perception; it never carries it alone. Every text label, icon, active state, and keyboard focus ring must stay unmistakable under tilted hinge angles, bright overhead light, or dimmed screens.
   *Test:* If you flatten all drop shadows to zero, is every boundary, button, and selected state still instantly clear?

7. **Parity Between Widgets and Quick via One Token Contract**
   The HIG specifies abstract semantic tokens (logical pixels, palette roles, radii, elevation levels, durations)—never framework-specific screenshots. `Qt6::Widgets` and `Qt6::Quick` consume the exact same values.
   *Test:* Do the same control type's height, border contrast, focus ring, and label spacing match identically in both toolkits?

8. **Speak the User's Language, Never the Code's**
   UI text exists to help someone finish a task, not to expose internal architecture. Every label, button, tooltip, and error explains *what happens for the user* in plain, calm words—with zero jargon, blame, or filler.
   *Test:* Would someone who has never heard of a thread, buffer, daemon, or boolean immediately understand the label?

### Anti-Patterns (Explicitly Rejected)

| Reject | Do Instead |
| :--- | :--- |
| "Card inside a card" / bento box soup | Flatten non-interactive groups onto one plane; use proximity spacing, baselines, and a `1 px` hairline rule only when needed. |
| Borderless flat text masquerading as a button | Give standalone actions a crisp sculpted surface at rest; toolbar items share one bar or show a crisp sculpted frame on hover/press. |
| `ALL CAPS` menus, tabs, or section headings | Use calm **Sentence case** everywhere except app names and proper nouns. |
| Spindly `1 px` outline icons or loud solid-filled blobs | Use calibrated **`1.75–2 px` stroke outline icons** balanced visually to adjacent text. |
| Mismatched nested corner radii | Follow `radius.inner = max(2 px, radius.outer − padding)` so corner gaps stay optically even. |
| Mystery icons without labels on primary actions | Pair non-obvious icons with short 1–2 word labels; reserve icon-only controls for universal symbols with tooltips. |
| Hidden edge-swipe bars or hot-corner menus | Keep primary controls visible; show contextual selection bars inline automatically when items are selected. |
| Busy flipping/pulsing animated tiles or idle spinners | Use quiet static summary tiles updated silently on real data changes; zero idle animation. |
| Clear transparent overlays over arbitrary wallpapers | Use opaque surfaces (or `>= 90%` tinted scrim backing over photos/video) so contrast never collapses mid-line. |
| Auto-hiding scrollbars or hairline-only splitters | Show scrollbars whenever content overflows; wrap `1 px` dividers in `8 px` drag zones. |
| Vague or blaming alerts ("Error 0x04") | State plainly what happened, reassure what wasn't lost, and give one clear next step. |

### Naming, Voice & Tone

**Voice (constant everywhere):** Calm, direct, and grounded—like a clear road sign, not a chatty mascot and not a compiler log.

- **Sentence case by default:** Buttons, menus, tabs, pivots, tooltips, checkboxes, dialog titles, and section headings (`Save changes`, `Show file previews`).
- **Outcome-first action buttons:** Name buttons after the action they perform (`Delete draft`, `Save copy`, `Keep editing`)—avoid generic `OK`, `Yes`, or `No` when stakes matter.
- **Positive toggle phrasing:** Describe the **on** state (`Play sound on completion`, never `Disable completion sound`).
- **One concept, one word:** Use one consistent term per object across the entire app (`Folder` everywhere—never switching to `Directory` or `Path`).
- **Accessible & translatable strings:** Author complete sentences inside Qt's `tr()` / `qsTr()` (no concatenated fragments). Match `QAccessible` names to visible labels.

| Context | Rule | Example |
| :--- | :--- | :--- |
| Routine action / confirmation | Brief and matter-of-fact; skip exclamation marks. | `Saved to Documents.` |
| Empty state | Explain what belongs here and offer one starting action. | `No notes yet. Create your first note to get started.` |
| Confirmation dialog | Name the item and exact consequence in heading + primary button. | Heading: `Delete "Budget 2026"?` · Buttons: `Cancel` / `Delete file` |
| Error or failure | Say what failed, reassure what is safe, offer the next step. | `Couldn't open this file because it's moved or renamed. Locate file or close this tab.` |

### Shared Qt6 Mapping Architecture

1. **Abstract Token** — logical units and semantic roles (`control.height.default`, `surface.raised`, `text.primary`, `radius.md`).
2. **Qt6 Widgets Target** — shared `QProxyStyle`/`QStyle`, `QPalette` roles, `QSizePolicy`, and `QAccessible`.
3. **Qt6 Quick Target** — shared QML theme singleton (`Theme.qml`) feeding custom `QtQuick.Controls` templates with identical geometry, palette, and motion.

## Chapter 2: Spatial Geometry, Single-Plane Grid & Concentric Radii

All dimensions use **logical pixels (`px`)** scaled automatically by Qt's `devicePixelRatio` (DPR).

### Swiss 3-Column Grid & Asymmetric Proximity

Inside any workspace pane, elements snap to a **4 px base unit** with strict **flush-left vertical spines** (`space.6` = `24 px` outer margin). On overview/dashboard pages, arrange content on a **flexible 3-column grid** (`16 px` gutter; spanning 1, 2, or all 3 columns so a progress bar or headline aligns squarely over the metrics below).

**Proximity Law (Replaces Card Borders):**
A heading or label always sits **closer to the item it describes** than to the previous unrelated group:
- **Within a group:** `8 px` (`space.2`) — e.g., subheading to content, metric label to metric value
- **Between sibling groups:** `16 px`–`20 px` (`space.4` / `space.5`) — e.g., one row of stats to the next
- **Between major sections:** `32 px` (`space.8`) — paired with `type.title.section` and an optional `1 px` `border.subtle` top hairline

| Token | Value | Purpose |
| :--- | :--- | :--- |
| `space.micro` | `2 px` | Optical micro-nudges, scrollbar thumb inset, focus-ring gap |
| `space.1` | `4 px` | Tight internal pairing (icon edge to badge, tile accent strip, menu pad) |
| `space.2` | `8 px` | **Within-group gap** (heading to content, icon to label inside button) |
| `space.3` | `12 px` | Gap between sibling controls in the same group |
| `space.4` | `16 px` | **Grid gutter** / standard control padding / between tight groups |
| `space.5` | `20 px` | Narrow/dialog inner margins / generous between-group gap |
| `space.6` | `24 px` | Standard window/workspace left-right spine, gap between control clusters |
| `space.8` | `32 px` | **Between-section separation** inside open, unboxed single-plane layouts |

### Control Heights & Hit Targets

| Token | Height / Size | Visual Anchor | Usage |
| :--- | :--- | :--- | :--- |
| `control.height.default` | `36 px` | `16 px` horizontal pad | Standard push buttons, text fields, combo boxes, spin boxes |
| `control.height.prominent` | `40 px` | `20 px` horizontal pad | Primary dialog CTA, global search bar, empty-state action |
| `control.height.inline` | `28 px` | `12 px` horizontal pad | Filter chips, removable tags, secondary inline table actions |
| `control.height.icon_btn` | `36 × 36 px` | `18–20 px` centered icon | Standalone icon buttons (universal symbols only) |
| `control.row.list` | `40 px` | `12 px` horizontal pad | Sidebar navigation rows, single-line list items, menu rows |
| `control.row.table` | `36 px` | `12 px` horizontal pad | Data table rows (two-line rows expand to `56 px`) |
| `tile.summary.sm` | `160 × 104 px` | `16 px` internal pad | Compact static interactive summary tile (Hub / Home grid) |
| `tile.summary.wide` | `336 × 104 px` | `16 px` internal pad | Double-width static interactive tile (2× `160` + `16` gutter) |
| `control.target.min` | `32 × 32 px` | Visual may be smaller | Minimum clickable hit box for checkboxes (`20 px`), radios (`20 px`), disclosure arrows (`16 px`) |

### Vertical Chrome Budget (Laptop Viewport Protection)

| Band | Height | Rule |
| :--- | :--- | :--- |
| Primary header / toolbar | `48 px` | Holds `36 px` controls with `6 px` vertical breathing room. |
| Secondary band (optional) | `40 px` | Pivot header, path bar, or filter row. Maximum **one** secondary band above content. |
| Workspace canvas | Remaining height | Keeps **>= 84% of vertical height** on a `720 px`-tall window (`>= 88%` single band). |
| Contextual action bar *(conditional)* | `48 px` | Slides in at bottom **only** when `>= 1` list/grid item is selected. |
| Bottom status bar (optional) | `28 px` | Only when live background state genuinely helps users; omit if empty. |

**Hard ceiling:** Top chrome never exceeds **`88 px`** (`48 + 40`), and permanent top + bottom chrome never exceeds **`116 px`** (`48 + 40 + 28`).

### Crisp Architectural Radii & Concentric Corner Math

Corners stay crisp and geometric (Swiss Flat) while following strict **concentric nesting** so inner corners mirror outer frames evenly:

> **`radius.inner = max(2 px, radius.outer − padding)`**

Examples:
- A `radius.md` (`6 px`) popover menu with `4 px` padding holds `radius.xs` (`2 px`) hover rows.
- A `radius.lg` (`8 px`) dialog corner framing an inner inset container `4 px` inside uses `radius.sm` (`4 px`).
- A `radius.sm` (`4 px`) segmented control with `2 px`–`3 px` inner pad holds `radius.xs` (`2 px`) raised segments.

| Token | Value | Applied To |
| :--- | :--- | :--- |
| `radius.xs` | `2 px` | Checkboxes, menu hover highlights, progress dots, media thumbnails, inner nested segments |
| `radius.sm` | `4 px` | Buttons, text fields, combo boxes, spin boxes, grouped toolbar pills, segmented tracks |
| `radius.md` | `6 px` | Interactive summary tiles, popovers, dropdown menus, callout banners |
| `radius.lg` | `8 px` | Dialogs, sheets, primary framed content panes |
| `radius.pill` | `999 px` | Toggle switches, counter pills, and circular radio/status dots only |
| `border.width.crisp` | `1 px` | Outer sculpted control edges, tile borders, pane dividers |
| `accent.bar.thickness` | `3 px`–`4 px` | Active sidebar bar (`3 px`), active pivot underline (`3 px`), summary tile accent strip (`4 px`) |
| `focus.ring.width` | `2 px` | Drawn outside control border with `2 px` offset (`space.micro`) |
| `splitter.visual` / `splitter.hit` | `1 px` / `8 px` | Crisp divider centered inside forgiving `8 px` touchpad drag zone |
| `scrollbar.track` / `scrollbar.thumb` | `12 px` / `8 px` | Always visible when overflowing; `2 px` inset on each side of thumb |

*Optional continuous curvature:* On larger `6–8 px` tiles and dialogs, implementations may use gentle continuous/superellipse curves (cubic Bézier shoulder transitions) for softer optical corner flow while keeping small `2–4 px` buttons razor-sharp.

### Responsive Window Breakpoints (Laptop Tiling)

| Mode | Logical Width | Layout Behavior |
| :--- | :--- | :--- |
| Wide | `>= 1200 px` | Persistent navigation sidebar (`240 px`) + flexible workspace + optional inspector (`280 px`). |
| Standard | `900–1199 px` | Sidebar (`220 px`) + flexible workspace. Inspector opens as a toggleable overlay drawer. |
| Narrow (half-screen tile) | `640–899 px` | Sidebar collapses to toggleable drawer (or labeled icon rail if `<= 5` views). Multi-column grids fold cleanly to 2 or 1 column. |
| Minimum floor | `480–639 px` | Single-pane view with back navigation; primary actions stay `36 px` tall and overflow into `More` menu. |

### Reading & Form Width Caps

- **Body prose / help text:** Max `680 px` line measure (`~60–75` characters).
- **Single-column forms / settings panels:** Max `720 px`, flush-left aligned to the pane's `24 px` vertical spine.
- **Dialogs:** `400 px` (confirmation), `520 px` (standard input), `680 px` (multi-section preferences). Max height `80%` of parent window with internal scroll and pinned footer.

### Three-Layer Qt6 Mapping (Geometry)

| Abstract Token | `Qt6::Widgets` (`QProxyStyle` / `QLayout`) | `Qt6::Quick` (`Theme.qml` / `QtQuick.Controls`) |
| :--- | :--- | :--- |
| `control.height.default` (`36 px`) | `sizeFromContents()` floor of `36` for `CT_PushButton`, `CT_LineEdit`, `CT_ComboBox`, `CT_SpinBox` | `implicitHeight: Theme.controlHeightDefault` (`36`) |
| Concentric radii (`2 / 4 / 6 / 8 px`) | `Theme::concentricRadius(outer, pad)` helper (`qMax(2, outer - pad)`) | `function concentricRadius(outer, pad) { return Math.max(2, outer - pad) }` |
| Proximity spacing (`8 / 16 / 32 px`) | `QVBoxLayout` explicit `addSpacing(8 / 16 / 32)` between label/group/section | `ColumnLayout` with explicit `Layout.topMargin` matching group level |
| `control.target.min` (`32 × 32 px`) | Expand `hitTest` / `subElementRect()` and `QSize::expandedTo(QSize(32, 32))` | `implicitWidth/Height: Math.max(32, ...)` |
| `scrollbar.track` (`12 px`) | `PM_ScrollBarExtent = 12`, `PM_ScrollBarSliderMin = 36` | `ScrollBar.implicitWidth: 12`, `policy: ScrollBar.AsNeeded` |
| `splitter.hit` (`8 px`) | `PM_SplitterWidth = 8`, centered `1 px` line inside `PE_IndicatorDockWidgetResizeHandle` | `SplitView.handle` `implicitWidth: 8`, centered `1 px` `Rectangle` |
| `border.width.crisp` (`1 px`) | `PM_DefaultFrameWidth = 1`, physical-pixel snapped (`qRound(1.0 * dpr) / dpr`) | `border.width: Theme.borderCrisp` (`1`), rounded stroke offsets at fractional DPR |

## Chapter 3: Typography, Baselines & Icon Weight

Typography carries structure so the interface stays open and unboxed.

### Font Selection Criteria (Family-Agnostic)

- **Generous x-height:** Tall lowercase bodies stay legible at lap/desk distance without oversized text.
- **Unambiguous glyph shapes:** Clearly distinct `I`, `l`, `1` and `O`, `0` (practical numeral clarity).
- **Open counters and apertures:** Rounded letters (`c`, `e`, `a`, `s`) stay open at `12–14 px`.
- **Complete four-weight ramp:** True `Regular (400)`, `Medium (500)`, `SemiBold (600)`, and `Bold (700)`—never faux bold or thin hairline weights.
- **Tabular numerals (`tnum`):** Fixed-width digits (`0–9`) for tables, summary tiles, multi-column metrics, counters, and timers.

### Complete Type Ramp

| Token | Size | Line Height | Weight | Tracking | Primary Use |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `type.display` | `28 px` | `36 px` | `600` (SemiBold) | `-0.02 em` | Hub/Home view header, primary summary-tile metric, rare empty-state hero |
| `type.title.page` | `20 px` | `28 px` | `600` (SemiBold) | `-0.01 em` | Top-level view titles, major dialog titles, secondary tile metric |
| `type.title.section` | `16 px` | `24 px` | `600` (SemiBold) | `0` | Open unboxed section headers (`8 px` above content, `32 px` below previous section) |
| `type.prose` | `15 px` | `24 px` | `400` (Regular) | `0` | Long-form descriptions, help text, release notes (max `680 px` wide) |
| `type.body` | `14 px` | `20 px` | `400` (Regular) | `0` | Standard UI text, list item titles, table cell content |
| `type.control` | `14 px` | `20 px` | `500` (Medium) | `0` | Push buttons, pivot labels, navigation rows (`8 px` air in `36 px` controls) |
| `type.label` | `13 px` | `18 px` | `500` (Medium) | `0.01 em` | Form field labels, table column headers, summary-tile titles |
| `type.caption` | `12 px` | `16 px` | `400` (Regular) | `0.01 em` | Helper text, timestamps, status bar, tooltips, tile subtitles, shortcut badges |
| `type.mono` | `13 px` | `20 px` | `400` (Regular) | `0` | File paths, keyboard shortcuts, aligned technical readouts |

**Hard floor:** Never render readable UI text smaller than **`12 px`** logical.

### Shared Baselines & Calibrated Icon Weight

- **Baseline lock:** Whenever two or more metrics sit across columns in a row (e.g., `11.4M`, `271.2M`, `1.1B`), align all digits to one shared **alphabetic baseline**—even if unit suffixes (`left`, `used`, `%`) use a smaller `type.caption` size.
- **Weight hierarchy:** `400` continuous prose/data · `500` interactive labels & field labels · `600` headings, active pivot, active sidebar row · `700` urgent warnings & key numeric highlights. Reject `Thin (100)`, `ExtraLight (200)`, and `Light (300)`.
- **Three-star icon stroke calibration:** At `18–20 px` icon size paired next to `14 px` `Medium` text, use **crisp outline icons with `1.75–2.0 px` stroke width** (rounded caps/joins) by default. Spindly `1 px` lines disappear under glare; heavy solid-filled glyphs overpower surrounding text. Reserve filled icons strictly for **active/selected toggles** (e.g., pinned star, active bookmark).

### Vertical Metrics, Truncation & Fractional DPR

- **Optical centering:** Center single-line labels inside `36 px` buttons and `40 px` rows using cap-height/visual center.
- **Wrapped line spacing:** Minimum `1.4×` line height (`type.prose` = `1.6×`).
- **Underlines and mnemonics:** Minimum `1 px` thick, placed cleanly below baseline without cutting descenders.
- **Truncation:** End-elide prose/titles; middle-elide filenames/paths where extensions matter; always expose full string via tooltip and accessible name.
- **DPR scaling:** Pass-through fractional DPR (`1.25×`, `1.5×`, `1.75×`); logical `pixelSize`; `PreferNoHinting` at `>= 1.5×` and `PreferVerticalHinting` at `< 1.5×`; grayscale AA on sculpted/tinted surfaces; `0.9×–1.4×` user text scaling with dynamic control height growth.

### Three-Layer Qt6 Mapping (Typography & Icons)

| Abstract Token | `Qt6::Widgets` (`QFont` / `QFontMetrics` / `QStyle`) | `Qt6::Quick` (`Theme.qml` / `Text` / `Controls`) |
| :--- | :--- | :--- |
| `type.display` (`28 / 36 / 600`) | `font.setPixelSize(28); font.setWeight(QFont::DemiBold);` | `font.pixelSize: Theme.typeDisplaySize; font.weight: Font.DemiBold; lineHeight: 36; lineHeightMode: Text.FixedHeight` |
| `type.body` (`14 / 20 / 400`) | `font.setPixelSize(14); font.setWeight(QFont::Normal);` | `font.pixelSize: Theme.typeBodySize; font.weight: Font.Normal; lineHeight: 20; lineHeightMode: Text.FixedHeight` |
| Shared metric baseline | `QHBoxLayout` with `Qt::AlignBaseline` across sibling `QLabel` items | `RowLayout` with `Layout.alignment: Qt.AlignBaseline` |
| `type.title.section` + rule | `QLabel` (`16 px` SemiBold) + `1 px` `QFrame::HLine` (`border.subtle`) | `ColumnLayout` with `Label` + `Rectangle { height: 1; color: Theme.borderSubtle }` |
| Calibrated icon stroke (`1.75–2 px`) | SVG assets authored on `24 × 24` viewBox with `stroke-width="2"`, rendered at `18–20 px` | Same SVG assets loaded via `Image` / `Icon` (`sourceSize` matched to `dpr * px`) |
| Dynamic height & DPR policy | `PassThrough`, `qMax(36, fm.height() + 16)`, `tnum` feature | Same app-level `PassThrough`, `Math.max(36, ...)`, `font.features: ({ "tnum": 1 })` |

## Chapter 4: Color Roles, Contrast & Physical Layering

### The Desk-Glass Layering Rule (Opaque Adaptation)

Think of a classic glass-topped wooden desk:
- **Under the glass (`surface.base`, flat plane):** All passive content—headings, descriptions, tables, inline metrics, charts, and static photos. No redundant card frames around each number.
- **On top of the glass (`surface.control` / `surface.raised`, sculpted layer):** Independent interactive controls—**one shared sculpted bar** holding grouped toolbar buttons, individual **clickable/draggable tiles**, floating popovers, dialogs, and toast notifications.

| Tier | Token | Role | How It Separates |
| :--- | :--- | :--- | :--- |
| 0 — Sunken | `surface.sunken` | Text-field wells, scrollbar tracks, inset preview bays, sidebar backdrops | Slightly darker than `base` + crisp `1 px` top/outer border |
| 1 — Base | `surface.base` | Main single-plane canvas where passive content, metrics, and charts live | Primary neutral ground plane |
| 2 — Raised | `surface.raised` | Interactive summary tiles, shared toolbar groups, header/contextual bands, popovers, dialogs | Slightly lighter than `base` + `1 px` crisp/subtle edge |
| 3 — Control / Overlay | `surface.control` / `surface.raised` + contact shadow | Standalone push buttons, combo boxes, popovers, dropdown menus, dialogs | Crisp `border.crisp` edge + subtle sculpting gradient + tight shadow |

### Verified Light & Dark Semantic Palette

Contrast ratios below are mathematically verified against WCAG 2.1 relative luminance. Text exceeds **AA (`4.5:1`)**; interactive control boundaries (`border.crisp`) exceed **Non-Text Contrast (`3.0:1`)** against `surface.base`, `surface.raised`, and `surface.control`.

| Semantic Token | Light Hex | Dark Hex | Verified WCAG Ratio |
| :--- | :--- | :--- | :--- |
| `surface.sunken` | `#EAECEF` | `#14171C` | Recessed ground tier |
| `surface.base` | `#F4F6F8` | `#1B1F26` | Primary single-plane content tier |
| `surface.raised` | `#FFFFFF` | `#242A33` | Elevated tile / shared-bar / overlay tier |
| `surface.control` | `#F9FAFB` | `#2A313C` | Resting sculpted control fill |
| `surface.control_hover` | `#FFFFFF` | `#333B48` | Pointer hover fill |
| `surface.control_pressed` | `#E4E7EC` | `#1F242C` | Active press / depressed fill |
| `border.subtle` | `#D5DAE1` | `#353E4B` | Non-interactive separators, section hairlines |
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

*Color-blocked structural accents:* Apply semantic/category hues as crisp **`4 px` leading or top accent bars** on neutral `surface.raised` tiles, active pivot underlines, and selected sidebar indicators—never flood entire screens with saturated tile soup.

*Sunglass backing rule for media overlays:* If a floating badge, caption, or play button *must* sit directly over photographs or video thumbnails, place it inside a solid or **`>= 90%` opacity dark scrim pill** (`rgba(15,20,28,0.92)` with `#FFFFFF` label) so text stays crisp regardless of image brightness underneath.

### The Lightly Sculpted Control Recipe

1. **Top-to-bottom micro-gradient (resting controls):** `3%–5%` vertical luminance drop (`#FFFFFF` → `#EEF1F5` light; `#313946` → `#252C36` dark).
2. **Crisp outer edge (`1 px`):** Stroke with `border.crisp` snapped to physical pixels.
3. **Inner top highlight (`1 px`):** Horizontal glint just inside top edge (`rgba(255,255,255,0.65)` light; `rgba(255,255,255,0.08)` dark).
4. **Tight grounding shadow:**
   - Resting buttons/shared bars/tiles: `0 px` x, `1 px` y, `2 px` blur, `rgba(16,24,40,0.08)` light / `rgba(0,0,0,0.28)` dark.
   - Dragged tile / active popover / dropdown menu: `0 px` x, `4 px` y, `12 px` blur, `rgba(16,24,40,0.14)` light / `rgba(0,0,0,0.42)` dark, paired with crisp `1 px` border.
5. **Pressed inversion:** Flatten to `surface.control_pressed`, remove outer grounding shadow, flip top highlight to a faint top inner shadow (`rgba(16,24,40,0.10)` light / `rgba(0,0,0,0.35)` dark).
6. **Sunken wells:** Text fields/search bars use `surface.raised` (Light) or `surface.sunken` (Dark) with `1 px` `border.crisp` and faint dark inner top edge.

### High-Contrast & Non-Color Safety

- **Never use color alone:** Pair status/category bars and badges with icons or short labels.
- **Two-part focus ring:** `2 px` solid `focus.ring` drawn `2 px` outside control border (`space.micro`).
- **High-contrast flattening:** Under OS high-contrast mode, collapse gradients to flat solid fills, strip shadows, and promote `border.subtle` dividers to `border.crisp`.

### Three-Layer Qt6 Mapping (Color & Depth)

| Abstract Token | `Qt6::Widgets` (`QPalette` / `QStyle`) | `Qt6::Quick` (`Theme.qml` / `Controls`) |
| :--- | :--- | :--- |
| `surface.base` / `surface.raised` | `QPalette::Window` / `QPalette::Base` | `Theme.surfaceBase` / `Theme.surfaceRaised` |
| `surface.sunken` | `QPalette::AlternateBase` (or custom input-well role) | `Theme.surfaceSunken` |
| `surface.control` | `QPalette::Button` | `Theme.surfaceControl` |
| `text.primary` / `text.secondary` | `QPalette::WindowText` & `Text` / `QPalette::PlaceholderText` | `Theme.textPrimary` / `Theme.textSecondary` |
| `accent.base` / `accent.text_on` | `QPalette::Highlight` & `Accent` / `QPalette::HighlightedText` | `Theme.accentBase` / `Theme.accentTextOn` |
| `border.crisp` / `border.subtle` | Custom `QStyle` helper verified `>= 3.0:1` | `Theme.borderCrisp` / `Theme.borderSubtle` |
| Sculpting gradient & bevel | `QLinearGradient` + `1 px` top glint in `CE_PushButtonBevel` | `Rectangle { gradient: Gradient { ... } }` + `1 px` top highlight |
| Focus ring | Outside widget rect in `PE_FrameFocusRect` (`2 px` pen) | `Rectangle` overlay at `-4 px` (`2 px` gap + `2 px` ring) on `visualFocus` |
| Media scrim backing | `QColor(15, 20, 28, 235)` rounded pill behind overlay controls | `Rectangle { color: Qt.rgba(0.06, 0.08, 0.11, 0.92); radius: Theme.radiusSm }` |

## Chapter 5: Control Anatomy, Shared Bars, Summary Tiles & States

### Universal Seven-State Matrix

Focus and hover are **independent states**—a keyboard-focused button hovered by the touchpad displays *both* hover surface and outer focus ring.

| State | Fill / Surface | Edge & Bevel | Content / Foreground | Shadow & Focus Ring |
| :--- | :--- | :--- | :--- | :--- |
| Rest | Sculpted gradient (`surface.control` / `accent.base` for primary) | `1 px` `border.crisp` + `1 px` inner top glint | `text.primary` (`accent.text_on` on primary) | Tight `1 px` grounding shadow |
| Hover | Lightened fill (`surface.control_hover` / `accent.hover`) | `1 px` `border.crisp` | Same as rest | Subtle `1 px` grounding shadow (lifts slightly on draggable tiles) |
| Pressed | Flat depressed fill (`surface.control_pressed`) | `1 px` `border.crisp` + faint top inner shadow | Shift content down `1 px` (`0` if reduced motion) | Outer shadow **removed** |
| Focused (keyboard) | Inherits rest/hover fill | Inherits border | Same as rest | `2 px` solid `focus.ring`, `2 px` outside border (`space.micro`) |
| Checked / On | `accent.base` solid (or subtle `3%` vertical gradient) | `1 px` crisp accent edge | `accent.text_on` glyph | Tight `1 px` grounding shadow |
| Indeterminate (mixed) | `accent.base` solid (or `accent.soft_bg` for parent list rows) | `1 px` crisp accent border | Centered `10 × 2 px` horizontal bar (`accent.text_on`) | Tight `1 px` grounding shadow |
| Disabled | Flat `surface.sunken` (no gradient, no top glint) | `1 px` `border.subtle` | `text.disabled` | No shadow; non-focusable |

### Core Control Specifications

1. **Push Buttons (Standard, Primary, Destructive, Icon-Only)**
   - Height: `36 px` default (`40 px` prominent); min width `88 px` text buttons; `36 × 36 px` icon-only (`18–20 px`, `1.75–2 px` stroke icon).
   - Padding: `16 px` horizontal, `8 px` icon-to-label gap, `type.control`, `radius.sm` (`4 px`).
   - Variants: Standard sculpted; Primary (`accent.base`, max one per visible pane/dialog); Destructive (filled `status.danger` in final confirmation dialogs only; neutral sculpted with `status.danger` label/icon inside regular panels).

2. **Shared Toolbar Action Group**
   - When `2–4` related actions sit together in a header or toolbar (e.g., `Back`, `Add`, `Info`), house them inside **one shared sculpted `surface.raised` bar** (`36 px` tall, `radius.sm` = `4 px`, `1 px` `border.crisp`, subtle `1 px` internal hairline dividers on hover or between unrelated actions) rather than drawing separate bordered boxes around each icon.
   - Inner button hover highlights obey concentric corner math (`radius.xs` = `2 px` with `2 px` inset).

3. **Text Field & Search Input**
   - Height: `36 px` (`40 px` global search); multi-line editors `>= 96 px` (3+ lines).
   - Surface: Recessed Tier 0 well (`surface.raised` Light / `surface.sunken` Dark), `1 px` `border.crisp`, faint inner top shadow, `radius.sm` (`4 px`).
   - Padding: `12 px` horizontal; optional `18 px` leading icon or trailing `28 × 28 px` clear button (`×`).
   - Error state: `1 px` `status.danger` border + `type.caption` message and warning icon `4 px` below.

4. **CheckBox & Radio Button**
   - CheckBox: `20 × 20 px` (`radius.xs` = `2 px`), `2 px`-stroke rounded checkmark or `10 × 2 px` dash.
   - Radio: `20 × 20 px` circle (`radius.pill`), centered `8 × 8 px` `accent.text_on` dot when selected.
   - Both span `>= 32 px` hit height including their label (`8 px` gap).

5. **Toggle Switch**
   - Immediate on/off settings only; use CheckBox inside forms requiring `Save` / `Apply`.
   - Track: `44 × 24 px` pill; thumb: `18 × 18 px` sculpted circle, `3 px` inset, `1 px` grounding shadow, `120 ms` ease-out travel. Always labeled.

6. **Combo Box / Dropdown**
   - Height: `36 px`, `radius.sm` (`4 px`), sculpted fill + `border.crisp`, `16 px` down-chevron `12 px` from trailing edge.
   - Popup menu: `radius.md` (`6 px`), `4 px` padding, `surface.raised`, `border.crisp`, popover shadow. Menu rows `36 px` tall with concentric `radius.xs` (`2 px`) hover tint `accent.soft_bg`.

7. **Slider (Continuous & Stepped)**
   - Track: `6 px` tall recessed pill (`surface.sunken`), `accent.base` active fill left of thumb.
   - Thumb: `20 × 20 px` sculpted circle (`1 px` `border.crisp`, `1 px` shadow); `32 px` tall hit strip.
   - **Zero-lag value, tactile thumb:** The underlying track fill and numeric readout update **immediately** with zero lag as the pointer drags; the thumb itself may carry a subtle `±2 px` horizontal drag-stretch/settle feel (`120 ms` ease-out on release, `0 ms` if reduced motion).

8. **Segmented Control**
   - Recessed `surface.sunken` track (`36 px` tall, `radius.sm` = `4 px`, `2–3 px` inner pad) holding `30 px` segments; active segment rises as a sculpted `surface.raised` pill using concentric `radius.xs` (`2 px`) + tiny shadow.

9. **Static Summary Tile (Interactive Object)**
   - **Only use** when the entire tile is clickable or reorderable! Passive stats belong flat on `surface.base` (single-plane rule).
   - Dimensions: `160 × 104 px` or wide `336 × 104 px` (`16 px` grid gap, `radius.md` = `6 px`).
   - Anatomy: `surface.raised`, `1 px` `border.subtle` at rest (`border.crisp` on hover/focus), optional **`4 px` colored leading or top accent bar**, `16 px` padding.
   - Hover/Drag cue: Subtle hover lift (`border.crisp` + `1 px` extra vertical shadow depth); when dragged to reorder, promote to full popover/drag shadow (`0, 4, 12 px`) so it unmistakably floats above resting tiles.
   - Content cap: **1 title** (`type.label`), **1 primary metric** (`type.display` or `type.title.page`, tabular numerals), **1 optional subtitle** (`type.caption`). Zero idle animations.

10. **Passing Progress Dots**
    - Active foreground work only: `4` crisp `4 × 4 px` dots in `accent.base` sweeping calmly left-to-right (`1400 ms` loop only while actively loading; removed immediately when idle). Under reduced motion, show static `Loading…` text.

### Three-Layer Qt6 Mapping (Controls, Shared Bars & Tiles)

| Control / State | `Qt6::Widgets` (`QProxyStyle` / `QStyle::State`) | `Qt6::Quick` (`QtQuick.Controls` template) |
| :--- | :--- | :--- |
| Hover / Press / Focus | `State_MouseOver`, `State_Sunken`, `State_HasFocus` | `control.hovered`, `control.down`, `control.visualFocus` |
| Checked / Mixed / Disabled | `State_On`, `State_NoChange`, `!State_Enabled` | `control.checked`, `control.checkState === Qt.PartiallyChecked`, `!control.enabled` |
| Shared toolbar group | Single `QFrame` (`surface.raised`, `border.crisp`, `radius = 4`) holding flat `QToolButton` items (`radius = 2` hover) | Single `Rectangle` (`surfaceRaised`, `borderCrisp`, `radius: 4`) holding `Row` of `ToolButton` items (`radius: 2` hover) |
| PushButton | `CE_PushButtonBevel` + `CE_PushButtonLabel` (`minWidth = 88`, `height = 36`, `radius = 4`) | `Button` (`implicitHeight: Theme.controlHeightDefault`, `radius: Theme.radiusSm`) |
| TextField / LineEdit | `PE_PanelLineEdit` (sunken well + inner top shadow + `2 px` focus ring) | `TextField` background (`surfaceSunken` Dark / `surfaceRaised` Light, `radius: Theme.radiusSm`) |
| Slider (with settle) | `CC_Slider` (`6 px` track, `20 px` handle, immediate value update, `120 ms` visual release settle) | `Slider` (`height: 6` track, `20 × 20` thumb with `Behavior` gated by `motionEnabled`, instant `value`) |
| Interactive summary tile | Clickable `QFrame` (`160 × 104` / `336 × 104`, `Qt::TabFocus`, elevated shadow on drag) | `AbstractButton` (`160 × 104` / `336 × 104`, `radius: Theme.radiusMd`, elevated shadow on drag/hover) |
| Passing progress dots | Lightweight `QWidget` timer active **only** while visible & `motionEnabled` | `Row` of `4 px` `Rectangle` items animated **only** when `visible && Theme.motionEnabled` |

## Chapter 6: Windowing, Navigation, Pivot & Contextual Bars

### Header & Toolbar Chrome

- **Primary band (`48 px` tall, `surface.raised`, `1 px` `border.subtle` bottom divider):**
  - Left: Sidebar toggle (when collapsible) + view title (`type.title.page` or `type.title.section`).
  - Center: Optional single search field (`36 px` tall, max `360 px` wide) or quiet spacer.
  - Right: Max **1 primary CTA**, **1 shared sculpted action group** (`2–4` related controls), and explicit **`More` menu (`⋮` or `⋯` with tooltip)**.
- **Secondary band (`40 px` tall, optional):** Strictly **one** purpose—Pivot header, path bar, or filter chips. Hide when empty.
- **Graceful overflow:** Below `900 px`, move lower-priority items right-to-left into `More` rather than shrinking controls below `36 px`.

### Pivot Header Pattern (Sibling Navigation)

For **`2–5` sibling views** inside the `40 px` secondary band (e.g., `All`, `Recent`, `Pinned`):
- Active item: `type.control` promoted to **`600` (SemiBold)**, `text.primary`, crisp **`3 px` rounded `accent.base` bottom indicator** sitting on a `1 px` `border.subtle` baseline.
- Inactive items: `type.control` (`500` Medium), `text.secondary` (`>= 6.98:1` light / `>= 8.26:1` dark), shifting to `text.primary` on hover.
- Supports click, Left/Right arrow keys, and horizontal two-finger scroll.
- Content transition: `12 px` horizontal directional slide + fade (`140 ms` ease-out).

### Sidebar Navigation

- **Widths:** `240 px` Wide (`>= 1200 px`), `220 px` Standard (`900–1199 px`), collapsible overlay drawer below `900 px`.
- **Row anatomy:** `40 px` tall (`control.row.list`), `radius.sm` (`4 px`), `12 px` inset, `18–20 px` calibrated stroke icon + `type.control` label in sentence case.
- **Active indicator:** `accent.soft_bg` fill, `600` (SemiBold) `text.primary` label, and crisp **`3 px` vertical `accent.base` bar** on the leading edge.
- **Hierarchy limit:** Maximum **two levels** (group heading + items).

### Semantic Jump Index (Long-List Navigation)

Clicking any **section header** (e.g., `A`, `B`, `December 2026`) in a long grouped vertical list zooms out (`120 ms` cross-fade) to a clean grid of available headers (`>= 40 × 40 px` flat sculpted tiles). Selecting a tile (or pressing `Enter`/`Esc`) jumps straight back—zero pinch gestures needed.

### Contextual Bottom Action Bar

Whenever **`>= 1` item is selected** in a list or grid, slide an inline **`48 px` action bar** into view at the bottom of the workspace (`surface.raised`, `1 px` `border.crisp` top edge, `160 ms` slide-up):
- Left: Selection count (`3 selected` in tabular numerals) + `Clear selection` button.
- Right: Up to 4 labeled action buttons (e.g., `Move`, `Archive`, `Export`, `Delete`) + `More` overflow.
- Dismisses automatically when selection returns to zero or user presses `Esc`.

### Command Access & Feedback Ladder

1. **Visible workspace controls** cover the 80% daily tasks with clear labels and sculpted edges.
2. **Organized menu / `More` list** groups remaining tasks under plain headings (max 10–12 items per section).
3. **Optional Command Search (`Ctrl+K`):** Centered `520 px` popover listing actions with right-aligned shortcut badges (`type.mono`, `type.caption`).
4. **Shortcut parity:** Show active keyboard shortcuts right-aligned inside menu rows.

| Level | Component | When to Use | Dismissal |
| :--- | :--- | :--- | :--- |
| 1 — Inline | Helper text / validation message (`type.caption`) beside or below control | Field errors, character limits, setting hints | Clears automatically when fixed |
| 2 — Toast | Bottom-center floating pill (`surface.raised`, `border.crisp`, popover shadow, `40 px` tall) | Routine confirmations (`Saved`) or **undoable actions** (`Archived · Undo`) | Auto-dismisses after `4 s` (`8 s` with `Undo`); pauses on hover/focus |
| 3 — Banner | Full-width strip inside workspace top (`40 px` tall, soft status tint + icon + text) | Persistent non-blocking notices (`Offline — changes will sync later`) | Manual dismiss (`×`) or auto-clears |
| 4 — Modal Dialog | Centered sheet (`surface.raised`, `radius.lg`, dimmed scrim) | **Only** irreversible actions or blocking required input | Explicit action button or `Cancel` / `Esc` |

### Dialog Anatomy & Window-State Persistence

- **Widths:** `400 px` (confirmation), `520 px` (standard input), `680 px` (multi-section preferences). Max height `80%` of parent window with internal scroll and pinned footer.
- **Footer buttons:** Right-aligned, `12 px` gap, `88 px` min width, `36 px` height (`Cancel` left, outcome-first primary/destructive right). `Esc` cancels; `Enter` triggers primary **except** in multi-line inputs or destructive confirmations (initial focus sits safely on `Cancel`).
- **Persistence & clamp:** Save logical size, position, maximized state, sidebar open/width, splitter ratios, and active pivot/tab. On restore, clamp cleanly onto an active visible screen (fresh launch defaults centered at `1080 × 700 px`).

### Three-Layer Qt6 Mapping (Windowing & Navigation)

| Pattern | `Qt6::Widgets` | `Qt6::Quick` (`QML`) |
| :--- | :--- | :--- |
| Main frame & chrome | `QMainWindow` + single `QToolBar` (`fixedHeight = 48`, `movable = false`) + optional `QStatusBar` (`28 px`) | `ApplicationWindow` with `header: ToolBar { implicitHeight: 48 }` + optional `footer` (`28 px`) |
| Pivot header (`2–5` views) | Custom `QTabBar` (`drawBase = false`) + `QStackedWidget` with `12 px` directional slide | `TabBar` (`implicitHeight: 40`) + `StackLayout` with `140 ms` `X` + `opacity` transition |
| Semantic jump index | `QStackedWidget` toggling grouped `QListView` and `IconMode` `QListView` (`>= 40 px` tiles) | `StackLayout` swapping vertical `ListView` and `GridView` (`cellWidth/Height >= 40`) |
| Contextual bottom bar | Bottom `QFrame` (`48 px`) inside workspace `QVBoxLayout`, shown when `selectionCount > 0` | Bottom `ToolBar` (`48 px`) animated via `opacity`/`y` when `selectionModel.hasSelection` |
| Sidebar navigation | `QSplitter` or `QHBoxLayout` + `QListView` (`40 px` delegate), drawer on `< 900 px` | `RowLayout` / `SplitView` + `ListView` (`40 px` delegate), `Drawer` on `width < 900` |
| Command palette / popover | Frameless `QDialog` (`520 px`, `QLineEdit` + `QListView`) | `Popup { modal: true; dim: true; width: 520 }` with `TextField` + `ListView` |
| Toast / Modal dialog | Overlay `QWidget` toast + `QDialog` (`setModal(true)`, pinned footer) | `Popup` toast + `Dialog` (`modal: true`, `ScrollView` + pinned `footer`) |
| State persistence & clamp | `QSettings` + clamp against `QGuiApplication::screens()` | `QtCore` `Settings` + clamp via `Screen` / C++ helper |

## Chapter 7: Input, Two-Phase Motion & Accessibility

### Keyboard Navigation Contract

Every pointer workflow must be **100% completable by keyboard alone**, with zero hidden traps.

- **Reading-order traversal:** `Tab` moves left-to-right, top-to-bottom (`Shift+Tab` reverses).
- **Composite controls:** Pivot bars, segmented controls, radio groups, lists, tile grids, and sidebars act as **one Tab stop**; arrow keys navigate siblings inside the group.
- **Key meanings:** `Space` toggles checkboxes/switches/radios or selects list items; `Enter` activates focused buttons/tiles or dialog primary action (except multi-line inputs and destructive confirmations); `Esc` dismisses overlays/jump/selection bar and restores focus to trigger; `F10` / `Shift+F10` opens context menu.
- **Baseline shortcuts:** `Ctrl+F` find · `Ctrl+K` command search · `Ctrl+Z` / `Ctrl+Shift+Z` undo/redo · `Ctrl+A` select all (triggers contextual bar) · `Ctrl+N` / `Ctrl+T` new · `Ctrl+S` save · `Ctrl+W` close · `Ctrl+,` settings · `Ctrl+Enter` primary action in dialog.

### Touchpad & Pointer Ergonomics

- **Forgiving hit boxes:** `>= 32 × 32 px` interactive targets and `8 px` invisible drag zones around `1 px` splitters.
- **Accidental-drag protection:** `>= 8 px` movement (`dragThreshold`) before initiating drag-and-drop.
- **Smooth two-finger scrolling:** Pixel-accurate vertical and horizontal scroll; never hijack vertical page scrolling to step unfocused combo boxes or spin boxes.
- **Context menus:** Right-click and two-finger tap match `Shift+F10`; never hide essential actions *only* inside context menus.
- **Deliberate zoom:** Restrict `Ctrl + Scroll` / pinch zoom strictly to content canvases/documents/media.

### Two-Phase Motion & Battery Budget

Think of a tap or click as **two distinct phases**: *press down* (instant acknowledgement while held) and *release* (crisp settle). Keep every transition short, directional, and battery-safe.

| Interaction | Duration | Easing | Rule |
| :--- | :--- | :--- | :--- |
| Hover color / tile lift | `80 ms` | Ease-out | Subtle feedback without lagging fast pointer sweeps |
| Phase 1 — Button / tile press | `60 ms` | Linear / Ease-out | Immediate `1 px` bevel inversion & shadow collapse |
| Phase 2 — Button / tile release | `100 ms` | Ease-out | Crisp return to sculpted rest (no bouncy overshoot) |
| Toggle / slider thumb settle | `120 ms` | Ease-out | Smooth travel; slider *value* always updates with zero lag |
| Semantic jump cross-fade | `120 ms` | Ease-out | Quick zoom-out/in between list and header grid |
| Pivot directional slide | `140 ms` | Ease-out | `12 px` horizontal offset + opacity matching tab direction |
| Popover / menu open & close | `120 ms` / `80 ms` | Ease-out / Ease-in | Subtle fade + `4 px` slide from anchor edge |
| Drawer / sidebar / contextual bar | `160–180 ms` | Ease-out | Single-axis slide; zero overshoot |
| Modal dialog enter & exit | `160 ms` / `100 ms` | Ease-out / Ease-in | Fade + gentle `0.97 → 1.0` scale |
| Toast enter & exit | `160 ms` / `120 ms` | Ease-out / Ease-in | Slide up `8 px` + fade |
| Passing progress dots *(active only)* | `1400 ms` sweep | Ease-in-out | Only runs while visible foreground task is active |

- **Zero idle animations:** No pulsing dots, shimmering borders, flipping tiles, or looping decorative motion.
- **Cheap properties only:** Animate opacity, translation (`x`/`y`), and solid color—avoid animating blur radii, drop shadows, or container layouts.
- **Reduced motion override:** Drop **all** animation durations to `0 ms` (replace passing dots with static `Loading…` text) while keeping focus/selection cues intact.

### Accessibility & Inclusive Compliance

- **Contrast floor:** `>= 4.5:1` for readable text, `>= 3.0:1` for `border.crisp` and `focus.ring` in both Light and Dark themes.
- **High-contrast mode:** Flatten all gradients to solid opaque fills, strip drop shadows, and promote `border.subtle` to `border.crisp`.
- **Non-color signaling:** Statuses, tile accent bars, active sidebar rows (`3 px` bar + SemiBold), and active pivots (`3 px` underline) all pair shape/position/text with color.
- **Screen-reader contract:** Accessible names match visible labels; icon-only buttons supply explicit verbs; polite live regions announce **toasts**, **selection count changes**, and **inline validation errors**.
- **Dynamic text scaling:** Unclipped and scrollable from `0.9×` to `1.4×` user text scale.

### Three-Layer Qt6 Mapping (Input, Motion & Accessibility)

| Requirement | `Qt6::Widgets` | `Qt6::Quick` (`QML`) |
| :--- | :--- | :--- |
| Tab order & grouping | `QWidget::setTabOrder()`, `Qt::TabFocus` vs. `Qt::NoFocus` on passive labels | `KeyNavigation.tab` / `backtab`, `activeFocusOnTab: true`, `FocusScope` |
| Arrow keys in groups | Built-in on `QAbstractItemView` / `QTabBar` / `QButtonGroup` (`autoExclusive`) | `Keys.onLeftPressed` / `onRightPressed` / `onUpPressed` / `onDownPressed` |
| Standard shortcuts | `QAction` + `QKeySequence::Find`, `Undo`, `Redo`, `SelectAll`, `New`, `Save`, `Close`, `Preferences` | `Action` + `StandardKey.Find`, `Undo`, `SelectAll`, `Save`, `Close` |
| Drag threshold | `QApplication::setStartDragDistance(8)` | `DragHandler.dragThreshold: 8` |
| Wheel safety on combos/spins | Subclass `wheelEvent()` to `event->ignore()` unless focused | Guard `WheelHandler` / `onWheel` with `enabled: activeFocus` |
| Accessible names & roles | `setAccessibleName()`, `setAccessibleDescription()`, `QAccessible::updateAccessibility()` | `Accessible.name`, `Accessible.role`, `Accessible.checked`, `Accessible.description` |
| Toast / selection announcement | `QAccessibleEvent(widget, QAccessible::Alert)` on show/count change | `Accessible.role: Accessible.AlertMessage` on toast and selection bar |
| Two-phase & reduced motion | `QVariantAnimation` (`60 / 100 / 120 ms`) gated by `Theme::motionEnabled()` | `NumberAnimation` / `ColorAnimation` gated by `Theme.motionEnabled ? ms : 0` |
