# Kute 0.0.1

A modern, lightweight, **texture-capable alternative to `qt6ct` + Qt's `Fusion` style**, built from scratch for **Qt 6 (6.4–6.12+)**, **Wayland compositors** (`niri`, KWin 6.7+, COSMIC, Mutter, `scroll`), and deep **KDE Plasma 6.7+ / KF6** integration.

## What's New in 0.0.1

1. **Native Wayland Compositor Blur (`ext-background-effect-v1` + `org_kde_kwin_blur`)**
   - Built-in Wayland protocol bindings generated via `wayland-scanner` directly inside `libkute-platformtheme.so`.
   - Automatically blurs behind translucent menus, tooltips, and opt-in windows honoring Qt/KDE's `ENABLE_BLUR_BEHIND_HINT` window property.
2. **Next-Gen `TextureEngine` v2**
   - **Window-anchored seamless tiling**: child widgets align their texture phase to top-level window coordinates so grain/weave never breaks across nested layouts.
   - **Per-surface material profiles**: override texture type, blend mode, opacity, and scale independently for Windows, Controls, Menus, Toolbars, and Inputs (`[Texture_menus]`, `[Texture_controls]`, etc.).
   - **Palette-aware SVG textures**: automatically injects `.ColorScheme-Text`, `.ColorScheme-Highlight`, `.ColorScheme-Background`, and `.ColorScheme-ButtonBackground` CSS into custom `.svg` textures (see `data/textures/palette-weave.svg`).
   - **Fractional-DPI hairline snapping**: crisp 1px borders at 1.25x / 1.5x Wayland scaling.
3. **Complete `KuteStyle` v2 + Zero-Idle-Cost Micro-Animations + RTL**
   - Expanded custom rendering for `QSpinBox`, `QGroupBox`, `QDial`, `QMenuBar`, `QMenu` (translucent + blurred), `QToolTip`, `ItemViewItem`, `PE_IndicatorBranch` chevrons, `QSplitter`, `QDockWidget`, and `QFrame`.
   - `KuteAnimator`: smooth hover/focus transitions with **zero background timers at idle**, automatically disabled when `reducedMotion` or KDE `AnimationDurationFactor == 0`.
   - Proper `visualRect()` / `visualAlignment()` support for Right-to-Left (RTL) locales.
4. **Deeper KDE Plasma 6.7+ & XDG Desktop Portal Integration**
   - Full `KColorScheme` `[ColorEffects:Inactive]` and `[ColorEffects:Disabled]` math, `[KDE] frameContrast`, and `[KDE] AnimationDurationFactor`.
   - Plasma 6.7+ **`org.kde.union`** QML style detection alongside `org.kde.desktop`.
   - Startup `ReadOne` + live `SettingChanged` over D-Bus for XDG Portal `color-scheme`, `accent-color`, `contrast` (Qt 6.10+), and `reduced-motion` (Qt 6.12+).
   - **Per-application overrides** via `[AppOverride_<appname>]` in `kute.conf`.
   - **Dynamic KDE `.colors` generator** in `kute-ctl generate-scheme` (CLI flags or JSON palette import for Noctalia / Matugen / pywal).
5. **Optional Wayland CSD Decoration Plugin (`QT_WAYLAND_DECORATION=tactile`)**
   - Automatically built when `QtWaylandClient/private/qwaylandabstractdecoration_p.h` is installed; renders textured KDE-palette titlebars and vector window controls.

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
export QT_WAYLAND_DECORATION=tactile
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
