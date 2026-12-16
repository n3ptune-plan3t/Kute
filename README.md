# Kute 0.0.3

A modern, lightweight, **texture-capable alternative to `qt6ct` + Qt's `Fusion` style**, built from scratch for **Qt 6 (6.4–6.12+)**, **Wayland compositors** (`niri`, KWin 6.7+, COSMIC, Mutter, `scroll`), and deep **KDE Plasma 6.7+ / KF6** integration following the **KDE Human Interface Guidelines (HIG)**.

## Highlights

1. **Zero-Latency Startup & Deadlock Prevention**
   - **Lazy dialog theme initialization**: native dialog backends (`xdgdesktopportal`, `kde`, `gtk3`) are only instantiated on first dialog open—eliminating the 25-second synchronous D-Bus startup hang on Wayland compositors and preventing recursion inside `xdg-desktop-portal-kde`.
   - **Non-blocking async XDG Portal query**: startup appearance settings (`color-scheme`, `accent-color`, `contrast`, `reduced-motion`) are fetched asynchronously via a single `ReadAll` call over D-Bus.
2. **Full KDE / Kirigami / Dolphin Live Sync**
   - `syncToKdeGlobals()` copies complete `[Colors:*]` and `[ColorEffects:*]` groups into `~/.config/kdeglobals` (without INI colon escaping) and broadcasts `/KGlobalSettings` `notifyChange(0, 0)` and `/KIconLoader` `iconChanged(0)` over session D-Bus so Dolphin, Kate, Okular, and Kirigami apps hot-reload immediately.
   - Smart dark-mode icon fallback (`breeze-dark` when active palette is dark) and `.svg` / `.svgz` fractional-DPI icon rendering in `SvgColorIconEngine`.
3. **Native Wayland Compositor Blur (`ext-background-effect-v1` + `org_kde_kwin_blur`)**
   - Built-in Wayland protocol bindings generated via `wayland-scanner` inside `libkute.so`.
   - Propagates `ENABLE_BLUR_BEHIND_HINT` and `KUTE_BLUR_CORNER_RADIUS` directly to `QWindow` handles, verifies compositor `blur` capability, handles `wl_surface` recreation across hide/show, and clips the `wl_region` with rounded-corner scanlines so blur never overflows behind rounded menus or tooltips.
4. **Complete `KuteStyle` + KDE HIG UX Polish**
   - Full widget rendering: `QPushButton`, `QToolButton` (with `MenuButtonPopup` split dropdowns), `QLineEdit`, `QComboBox`, `QSpinBox`, `QGroupBox`, `QDial`, `QMenuBar`, `QMenu` (translucent + corner-cleared + blurred), `QToolTip`, `QTabWidget`, `QHeaderView`, `QTableWidget` / `ItemViewRow` alternating tint, `PE_IndicatorBranch`, `QSplitter`, `QDockWidget`, frameless `QStatusBar` items, `QToolBar` dotted grips & separators, and crisp 1px `QFrame::HLine`/`VLine` hairlines.
   - KDE HIG spacing & interaction hints: 8px layout grid, 22px toolbar icons, 32px minimum control hit targets, sloppy submenus (`SH_Menu_SloppySubMenus`), absolute slider track clicks (`SH_Slider_AbsoluteSetButtons`), full-row selection, KDE `SingleClick` sync, and safe `QStyleSheetStyle` coexistence.
   - `KuteAnimator`: smooth hover/focus transitions with **zero background timers at idle**, automatically disabled when `reducedMotion` or KDE `AnimationDurationFactor == 0`.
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
kute-ctl doctor
kute-ctl status
kute-ctl apply-preset osaka-jade-metal   # or frosted-minimal, high-contrast-paper
kute-ctl list-schemes
kute-ctl set-scheme /usr/share/kute/colors/OsakaJade.colors
kute-ctl set-texture brushed_metal 0.14
kute-ctl set-blur menus on 0.90
kute-ctl generate-scheme --name "Osaka Dynamic" --bg "#111c18" --fg "#d8e5de" --accent "#3e7e5f" --apply
kute-ctl generate-scheme --from-json ~/.cache/noctalia/palette.json --apply
kute-ctl sync-kde
```
