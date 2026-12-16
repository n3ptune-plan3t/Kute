# Kute 0.0.2

A modern, lightweight, **texture-capable alternative to `qt6ct` + Qt's `Fusion` style**, built from scratch for **Qt 6 (6.4–6.12+)**, **Wayland compositors** (`niri`, KWin 6.7+, COSMIC, Mutter, `scroll`), and deep **KDE Plasma 6.7+ / KF6** integration.

## Highlights

1. **Native Wayland Compositor Blur (`ext-background-effect-v1` + `org_kde_kwin_blur`)**
   - Built-in Wayland protocol bindings generated via `wayland-scanner` inside `libkute.so`.
   - Propagates `ENABLE_BLUR_BEHIND_HINT` and `KUTE_BLUR_CORNER_RADIUS` directly to `QWindow` handles, verifies compositor `blur` capability, handles `wl_surface` recreation across hide/show, and clips the `wl_region` with rounded-corner scanlines so blur never overflows behind rounded menus or tooltips.
2. **Next-Gen `TextureEngine`**
   - **Window-anchored seamless tiling**: child widgets align their texture phase to top-level window coordinates so grain/weave never breaks across nested layouts.
   - **Per-surface material profiles**: override texture type, blend mode, opacity, and scale independently for Windows, Controls, Menus, Toolbars, and Inputs.
   - **Palette-aware SVG textures**: automatically injects `.ColorScheme-Text`, `.ColorScheme-Highlight`, `.ColorScheme-Background`, and `.ColorScheme-ButtonBackground` CSS into custom `.svg` textures (`data/textures/palette-weave.svg`).
   - **Fractional-DPI hairline snapping**: crisp 1px borders at 1.25x / 1.5x Wayland scaling.
3. **Complete `KuteStyle` + Zero-Idle-Cost Micro-Animations + RTL**
   - Full widget rendering: `QPushButton`, `QToolButton`, `QLineEdit`, `QComboBox`, `QSpinBox`, `QGroupBox`, `QDial`, `QMenuBar`, `QMenu` (translucent + corner-cleared + blurred), `QToolTip`, `QTabWidget`, `QHeaderView`, `QTableWidget` / `ItemViewItem`, `PE_IndicatorBranch`, `QSplitter`, `QDockWidget`, `QStatusBar`, `QToolBar` separators, and `QFrame`.
   - `KuteAnimator`: smooth hover/focus transitions with **zero background timers at idle**, automatically disabled when `reducedMotion` or KDE `AnimationDurationFactor == 0`.
4. **Deeper KDE Plasma 6.7+ & XDG Desktop Portal Integration**
   - Full `KColorScheme` `[ColorEffects:Inactive]` / `[ColorEffects:Disabled]` math, `[KDE] frameContrast`, and cached `[KDE] AnimationDurationFactor` (zero runtime disk polling).
   - Plasma 6.7+ **`org.kde.union`** QML style detection alongside `org.kde.desktop`.
   - Startup `ReadOne` (with legacy `Read` fallback for older portals) + live `SettingChanged` over D-Bus for XDG Portal `color-scheme`, `accent-color`, `contrast` (Qt 6.10+), and `reduced-motion` (Qt 6.12+).
   - **Per-application overrides** via `[AppOverride_<appname>]` in `~/.config/kute/kute.conf`.
   - **Dynamic KDE `.colors` generator** in `kute-ctl generate-scheme` (CLI flags or JSON palette import for Noctalia / Matugen / pywal).
5. **Optional Wayland CSD Decoration Plugin (`QT_WAYLAND_DECORATION=kute`)**
   - Auto-built when `QtWaylandClient/private/qwaylandabstractdecoration_p.h` is installed; renders textured KDE-palette titlebars with live reload, window-button hint filtering, flush maximized geometry, top-edge resize, double-click maximize/restore, and right-click native compositor window menu.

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
kute-ctl status
kute-ctl list-schemes
kute-ctl set-scheme /usr/share/kute/colors/OsakaJade.colors
kute-ctl set-texture brushed_metal 0.14
kute-ctl set-blur menus on 0.90
kute-ctl generate-scheme --name "Osaka Dynamic" --bg "#111c18" --fg "#d8e5de" --accent "#3e7e5f" --apply
kute-ctl generate-scheme --from-json ~/.cache/noctalia/palette.json --apply
```
