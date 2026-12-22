#pragma once

#include <QHash>
#include <QObject>
#include <QRect>
#include <QVector>

class QWindow;

#ifdef KUTE_HAS_WAYLAND_BLUR
struct wl_compositor;
struct wl_display;
struct wl_registry;
struct wl_surface;
struct ext_background_effect_manager_v1;
struct ext_background_effect_surface_v1;
struct org_kde_kwin_blur_manager;
struct org_kde_kwin_blur;
#endif

namespace Kute {

// Attaches Wayland compositor background blur behind translucent menus, tooltips,
// and windows requesting ENABLE_BLUR_BEHIND_HINT.
// Supports ext_background_effect_manager_v1 (niri, KWin 6.7+, COSMIC, Mutter)
// with automatic fallback to org_kde_kwin_blur_manager (older KWin), and clips
// the blur wl_region to rounded corners via scanline strips to prevent square-corner overflow.
class WaylandBlurManager : public QObject {
    Q_OBJECT

public:
    explicit WaylandBlurManager(QObject *parent = nullptr);
    ~WaylandBlurManager() override;

    bool isAvailable() const;
    void setBlurForWindow(QWindow *window, bool enabled);

    // Computes horizontal scanline rectangles approximating a rounded rect
    // so compositor blur regions never bleed outside rounded menu/window corners.
    static QVector<QRect> roundedBlurRegionRects(int width, int height, int cornerRadius);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
#ifdef KUTE_HAS_WAYLAND_BLUR
    struct WindowBlurHandle {
        wl_surface *surface = nullptr;
        ext_background_effect_surface_v1 *extEffect = nullptr;
        org_kde_kwin_blur *kdeBlur = nullptr;
    };

    void initWaylandGlobals();
    void clearWindowBlur(QWindow *window);
    static wl_surface *surfaceForWindow(QWindow *window);

    static void onRegistryGlobal(void *data, wl_registry *registry, uint32_t name,
                                 const char *interface, uint32_t version);
    static void onRegistryGlobalRemove(void *data, wl_registry *registry, uint32_t name);
    static void onExtCapabilities(void *data, ext_background_effect_manager_v1 *manager, uint32_t flags);

    bool m_globalsInitialized = false;
    wl_display *m_display = nullptr;
    wl_registry *m_registry = nullptr;
    wl_compositor *m_compositor = nullptr;
    ext_background_effect_manager_v1 *m_extBlurManager = nullptr;
    bool m_extBlurSupported = true;
    org_kde_kwin_blur_manager *m_kdeBlurManager = nullptr;
    QHash<QWindow *, WindowBlurHandle> m_handles;
#endif
};

} // namespace Kute
