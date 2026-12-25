# Kute 0.2.2

A modern, lightweight, **texture-capable alternative to `qt6ct` + Qt's `Fusion` style**, built from scratch for **Qt 6 (6.4–6.12+)**, **Wayland compositors** (`niri`, KWin 6.7+, COSMIC, Mutter, `scroll`), and deep **KDE Plasma 6.7+ / KF6** integration designed around Kute's own first-principles [**Qt6 Laptop HIG**](docs/HIG.md).

## Highlights

1. **Eye-Friendly Default Palettes (`KuteDark.colors` & `KuteLight.colors`)**
   - Zero pure `#000000`/`#FFFFFF` halation and zero neon glare: calm graphite/slate surfaces for Dark mode and warm alabaster-paper surfaces for Light mode.
   - Four clearly distinguishable Z-axis surface tiers (View, Window, Elevated Button/Card, Header/Tooltip), WCAG AA+ contrast (>= 4.5:1 across semantic/selection roles, >= 7:1 across primary text), and full `[Colors:Header]`, `[Colors:Complementary]`, `[ColorEffects:Disabled]`, `[ColorEffects:Inactive]`, and `[WM]` groups.
2. **Kute Laptop HIG Craft (`KuteStyle`)**
   - **Prominent Primary CTA vs. Secondary Controls**: default buttons use a calm accent fill with crisp `HighlightedText`, while dark-mode elevated controls get a subtle 1px inner top rim.
   - **Soft Dual-Ring Focus Halo**: translucent outer focus halo around crisp accent borders for immediate keyboard-focus clarity without harsh outlines.
   - **Real-World App Polish**: clean Apple-style grouped `QGroupBox` cards (border never overlaps title text, full checkable `SC_GroupBoxCheckBox` support), split-clip dual-color `QProgressBar` text readable across any percentage boundary, all 4 `QTabBar` orientations (`North`/`South`/`West`/`East`), crisp `PE_IndicatorHeaderArrow` sort indicators, compact `"..."` / `"+"` browse buttons, frameless inline `QLineEdit` support (for Dolphin/table cell renames), `CC_ToolButton` split dropdowns, frameless `QStatusBar` items, and safe `QStyleSheetStyle` coexistence.
3. **Zero-Latency Startup & Full KDE Live Sync**
   - Lazy `m_dialogTheme` initialization (prevents 25s synchronous portal startup hangs and `xdg-desktop-portal-kde` recursion) + non-blocking async XDG Portal `ReadAll`.
   - `syncToKdeGlobals()` writes full KDE color groups into `~/.config/kdeglobals` without INI colon escaping and broadcasts `/KGlobalSettings` `notifyChange(0, 0)` + `/KIconLoader` `iconChanged(0)` over session D-Bus.
4. **Native Wayland Compositor Blur (`ext-background-effect-v1` + `org_kde_kwin_blur`)**
   - Propagates `ENABLE_BLUR_BEHIND_HINT` and `KUTE_BLUR_CORNER_RADIUS` directly to `QWindow` handles with rounded-corner scanline `wl_region` clipping so blur never bleeds past rounded menus or tooltips.
5. **Optional Wayland CSD Decoration Plugin (`QT_WAYLAND_DECORATION=kute`)**
   - Textured KDE-palette titlebars with live reload, button hint filtering, flush maximized geometry, top-edge resize, double-click maximize/restore, and right-click native compositor window menu.

6. **Kute 0.0.6 Real-World Issue Fixes & Customization**
   - Unfocused wheel-scroll guard for `QComboBox`, `QAbstractSpinBox`, and `QSlider` (`prevent_unfocused_wheel_scroll`).
   - Strict `corner_radius = 0` geometry + decoupled `scrollbar_radius` thumb rounding.
   - `QPixmapCache::clear()` on live theme reload and tight blur-rect re-sync/clear on menu `Resize`/`Hide`.
   - `Compact` / `Default` / `Comfortable` display density, `Card` / `Underline` tab bar style across all 4 orientations, full-width `QTreeView` alternating-row branch gutter, and Ignored Applications list UI in `kute-config`.

7. **Kute 0.0.7 Spatial Rhythm & Apple/KDE HIG Spacing Overhaul**
   - Strict 4 px spatial rhythm (`docs/HIG.md`): `12 px` horizontal / `16 px` vertical control gaps, `20 px` dialog margins, `36 px` Default control height (`28 px` Compact / `40 px` Comfortable), `32 px` minimum checkbox/radio hit height, and `8 px` splitters.
   - Added `KuteStyle::layoutSpacing()` for semantic proximity grouping (tight label-to-input & `LineEdit`+`...` pairs, medium sibling controls, generous `GroupBox`/`TabWidget` separation).
   - Unified `.adjusted(1.0, 1.0, -1.0, -1.0)` outer insets across `QPushButton`, `QLineEdit`, `QComboBox`, and `QSpinBox` so adjacent controls share identical baselines.
   - Balanced `CT_MenuItem`, `CT_MenuBarItem`, `CT_HeaderSection`, `CT_ItemViewItem`, and `CT_PushButton` sizing across `Compact` (`28px`), `Default` (`32px`), and `Comfortable` (`36px`) densities.
   - Added `KuteStyle::subElementRect()` (`SE_LineEditContents`, `SE_PushButtonContents`, `SE_CheckBoxContents`, `SE_RadioButtonContents`, `SE_TabWidgetTabContents`) and removed pressed button label jitter (`PM_ButtonShiftHorizontal`/`Vertical = 0`).
   - Added **Serif Font** picker in `kute-config` (`[Fonts] serif`) wired via `QFont::insertSubstitution("serif", ...)` for Qt/QML/document views.
   - Added **Fontconfig & Hinting controls** (`antialiasing`, `hinting`, `subpixel_rgb`, `dpi`, `sync_fontconfig`) in `kute-config` writing `~/.config/fontconfig/conf.d/99-kute.conf` and applying `QFont::HintingPreference` / antialiasing live in `KutePlatformTheme`.

8. **Kute 0.0.8 HIG-Grounded Procedural Texture Overhaul**
   - Rebuilt all 5 procedural generators (`PaperGrain`, `BrushedMetal`, `LinenWeave`, `MicroDot`, `FrostedGlass`) around **seamless toroidal/periodic noise** centered at mid-gray (`128`) so `SoftLight`/`Overlay` never shifts surface luminance or breaks WCAG contrast.
   - Fixed the `FrostedGlass` tiled horizontal-stripe seam by removing the baked per-tile gradient and rendering a **single non-tiled optical sheen pass** once per `SurfaceMenus`/`SurfaceToolbars` widget (single-pass optical sheen).
   - Added **High Contrast flattening** (`TextureEngine::setHighContrast()`) and **per-surface deference attenuation** (`SurfaceInputs` `0.45`, `SurfaceWindow`/`SurfaceMenus` `0.85`, `SurfaceToolbars` `0.90`, `SurfaceControls` `1.00`, Light surfaces `0.82` perceptual balance).

9. **Kute 0.0.9 — 1080p Laptop IPS & Low-Brightness Color Calibration**
   - Lifted `KuteDark.colors` shadow floor above the IPS black-crush/glow zone (`View` `rgb(30,34,40)` `L*≈13.1`, `Window` `rgb(38,43,51)` `L*≈17.4`, `Header` `rgb(45,51,60)` `L*≈21.0`, `Button` `rgb(53,59,70)` `L*≈24.7`) and widened `KuteLight.colors` alabaster separation (`ΔL*(Window, Header) ≥ 3.17`, `ΔL*(View, Window) ≥ 3.66`) so panels stay distinct at 15–30% brightness.
   - Calibrated every semantic foreground (`Inactive`, `Link`, `Positive`, `Neutral`, `Negative`, `Visited`) to `≥ 5.8:1` on `Window`, `≥ 6.4:1` on `View`, and `≥ 4.6:1` on elevated `Button` surfaces with desaturated rose/slate tones to curb red-on-dark halation.
   - Raised `frameContrast` (`0.22` Dark, `0.21` Light) and softened dark-mode inner top rim (`alpha 22`) for crisp low-brightness edge readability.

## Quick Build & Install

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
ctest --test-dir build --output-on-failure
sudo cmake --install build
```

## Activation

```bash
export QT_QPA_PLATFORMTHEME=kute
# Optional: use Kute textured client-side decorations on Wayland compositors without SSD
export QT_WAYLAND_DECORATION=kute
```

## Scriptable CLI (`kute-ctl`)

```bash
kute-ctl doctor
kute-ctl status
kute-ctl apply-preset kute-dark          # or kute-light, osaka-jade-metal, frosted-minimal, high-contrast-paper
kute-ctl list-schemes
kute-ctl set-scheme /usr/share/kute/colors/KuteDark.colors
kute-ctl set-texture paper_grain 0.06
kute-ctl set-blur menus on 0.92
kute-ctl generate-scheme --from-json ~/.cache/noctalia/palette.json --apply
kute-ctl sync-kde
```

## Design Specification

Kute follows its own first-principles **Qt6 Laptop Human Interface Guidelines** in [`docs/HIG.md`](docs/HIG.md).
