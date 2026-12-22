#include "waylandblur.h"

#include <QDynamicPropertyChangeEvent>
#include <QEvent>
#include <QGuiApplication>
#include <QWindow>
#include <cmath>

#ifdef KUTE_HAS_WAYLAND_BLUR
#include <cstring>
#include <qpa/qplatformnativeinterface.h>
#include <wayland-client.h>

#include "ext-background-effect-v1-client-protocol.h"
#include "kde-blur-client-protocol.h"
#endif

namespace Kute {

QVector<QRect> WaylandBlurManager::roundedBlurRegionRects(int width, int height, int cornerRadius)
{
    QVector<QRect> rects;
    if (width <= 0 || height <= 0) {
        return rects;
    }

    const int r = qBound(0, cornerRadius, qMin(width, height) / 2);
    if (r <= 1) {
        rects.append(QRect(0, 0, width, height));
        return rects;
    }

    rects.reserve(r * 2 + 1);
    const double rf = static_cast<double>(r);

    // Top rounded corner scanlines (inset inward so blur never bleeds past anti-aliased border)
    for (int y = 0; y < r; ++y) {
        const double dy = rf - (static_cast<double>(y) + 0.5);
        const int inset = qMax(0, static_cast<int>(std::ceil(rf - std::sqrt(qMax(0.0, rf * rf - dy * dy)))));
        const int spanW = width - 2 * inset;
        if (spanW > 0) {
            rects.append(QRect(inset, y, spanW, 1));
        }
    }

    // Center full-width body
    if (height > 2 * r) {
        rects.append(QRect(0, r, width, height - 2 * r));
    }

    // Bottom rounded corner scanlines
    for (int i = 0; i < r; ++i) {
        const int y = height - r + i;
        const double dy = static_cast<double>(i) + 0.5;
        const int inset = qMax(0, static_cast<int>(std::ceil(rf - std::sqrt(qMax(0.0, rf * rf - dy * dy)))));
        const int spanW = width - 2 * inset;
        if (spanW > 0) {
            rects.append(QRect(inset, y, spanW, 1));
        }
    }

    return rects;
}

#ifdef KUTE_HAS_WAYLAND_BLUR

void WaylandBlurManager::onExtCapabilities(void *data, ext_background_effect_manager_v1 *, uint32_t flags)
{
    auto *self = static_cast<WaylandBlurManager *>(data);
    self->m_extBlurSupported = (flags & EXT_BACKGROUND_EFFECT_MANAGER_V1_CAPABILITY_BLUR) != 0;
}

void WaylandBlurManager::onRegistryGlobal(void *data, wl_registry *registry, uint32_t name,
                                          const char *interface, uint32_t version)
{
    auto *self = static_cast<WaylandBlurManager *>(data);
    if (std::strcmp(interface, wl_compositor_interface.name) == 0 && !self->m_compositor) {
        self->m_compositor = static_cast<wl_compositor *>(
            wl_registry_bind(registry, name, &wl_compositor_interface, qMin<uint32_t>(version, 4)));
    } else if (std::strcmp(interface, ext_background_effect_manager_v1_interface.name) == 0 && !self->m_extBlurManager) {
        self->m_extBlurManager = static_cast<ext_background_effect_manager_v1 *>(
            wl_registry_bind(registry, name, &ext_background_effect_manager_v1_interface, 1));
        if (self->m_extBlurManager) {
            static const ext_background_effect_manager_v1_listener capListener = {
                &WaylandBlurManager::onExtCapabilities
            };
            ext_background_effect_manager_v1_add_listener(self->m_extBlurManager, &capListener, self);
        }
    } else if (std::strcmp(interface, org_kde_kwin_blur_manager_interface.name) == 0 && !self->m_kdeBlurManager) {
        self->m_kdeBlurManager = static_cast<org_kde_kwin_blur_manager *>(
            wl_registry_bind(registry, name, &org_kde_kwin_blur_manager_interface, 1));
    }
}

void WaylandBlurManager::onRegistryGlobalRemove(void *, wl_registry *, uint32_t)
{
}

WaylandBlurManager::WaylandBlurManager(QObject *parent)
    : QObject(parent)
{
    // Defer wl_display_roundtrip() and protocol binds until a window actually
    // requests ENABLE_BLUR_BEHIND_HINT=true so opaque apps pay zero startup cost.
    if (QGuiApplication::platformName().startsWith(QStringLiteral("wayland")) && qGuiApp) {
        qGuiApp->installEventFilter(this);
    }
}

WaylandBlurManager::~WaylandBlurManager()
{
    for (auto it = m_handles.begin(); it != m_handles.end(); ++it) {
        if (it->extEffect) ext_background_effect_surface_v1_destroy(it->extEffect);
        if (it->kdeBlur) org_kde_kwin_blur_release(it->kdeBlur);
    }
    m_handles.clear();

    if (m_extBlurManager) ext_background_effect_manager_v1_destroy(m_extBlurManager);
    if (m_kdeBlurManager) org_kde_kwin_blur_manager_destroy(m_kdeBlurManager);
    if (m_compositor) wl_compositor_destroy(m_compositor);
    if (m_registry) wl_registry_destroy(m_registry);
}

void WaylandBlurManager::initWaylandGlobals()
{
    if (m_globalsInitialized) {
        return;
    }
    m_globalsInitialized = true;
    QPlatformNativeInterface *native = QGuiApplication::platformNativeInterface();
    if (!native) {
        return;
    }
    m_display = static_cast<wl_display *>(native->nativeResourceForIntegration(QByteArrayLiteral("wl_display")));
    if (!m_display) {
        return;
    }

    static const wl_registry_listener listener = {
        &WaylandBlurManager::onRegistryGlobal,
        &WaylandBlurManager::onRegistryGlobalRemove
    };
    m_registry = wl_display_get_registry(m_display);
    if (!m_registry) {
        return;
    }
    wl_registry_add_listener(m_registry, &listener, this);
    wl_display_roundtrip(m_display);
    if (m_extBlurManager) {
        // Second roundtrip to receive ext_background_effect_manager_v1::capabilities
        wl_display_roundtrip(m_display);
    }
}

wl_surface *WaylandBlurManager::surfaceForWindow(QWindow *window)
{
    if (!window) {
        return nullptr;
    }
    QPlatformNativeInterface *native = QGuiApplication::platformNativeInterface();
    if (!native) {
        return nullptr;
    }
    return static_cast<wl_surface *>(native->nativeResourceForWindow(QByteArrayLiteral("surface"), window));
}

bool WaylandBlurManager::isAvailable() const
{
    return m_compositor != nullptr
           && ((m_extBlurManager != nullptr && m_extBlurSupported) || m_kdeBlurManager != nullptr);
}

void WaylandBlurManager::clearWindowBlur(QWindow *window)
{
    auto it = m_handles.find(window);
    if (it == m_handles.end()) {
        return;
    }
    if (it->extEffect) {
        ext_background_effect_surface_v1_set_blur_region(it->extEffect, nullptr);
        ext_background_effect_surface_v1_destroy(it->extEffect);
    }
    if (it->kdeBlur) {
        org_kde_kwin_blur_release(it->kdeBlur);
    }
    m_handles.erase(it);
}

void WaylandBlurManager::setBlurForWindow(QWindow *window, bool enabled)
{
    if (!window) {
        return;
    }
    if (enabled && !m_globalsInitialized) {
        initWaylandGlobals();
    }
    if (!isAvailable()) {
        return;
    }
    if (!enabled) {
        clearWindowBlur(window);
        return;
    }

    wl_surface *surface = surfaceForWindow(window);
    if (!surface) {
        return;
    }

    // If Qt recreated the underlying wl_surface across hide/show, release stale protocol objects first
    auto existing = m_handles.find(window);
    if (existing != m_handles.end() && existing->surface != surface) {
        clearWindowBlur(window);
    }

    wl_region *region = wl_compositor_create_region(m_compositor);
    if (!region) {
        return;
    }

    const int cornerRadius = window->property("KUTE_BLUR_CORNER_RADIUS").toInt();
    const QVector<QRect> strips = roundedBlurRegionRects(qMax(1, window->width()),
                                                         qMax(1, window->height()),
                                                         cornerRadius);
    for (const QRect &rc : strips) {
        wl_region_add(region, rc.x(), rc.y(), rc.width(), rc.height());
    }

    auto &handle = m_handles[window];
    handle.surface = surface;

    if (m_extBlurManager && m_extBlurSupported) {
        if (!handle.extEffect) {
            handle.extEffect = ext_background_effect_manager_v1_get_background_effect(m_extBlurManager, surface);
        }
        if (handle.extEffect) {
            ext_background_effect_surface_v1_set_blur_region(handle.extEffect, region);
        }
    } else if (m_kdeBlurManager) {
        if (!handle.kdeBlur) {
            handle.kdeBlur = org_kde_kwin_blur_manager_create(m_kdeBlurManager, surface);
        }
        if (handle.kdeBlur) {
            org_kde_kwin_blur_set_region(handle.kdeBlur, region);
            org_kde_kwin_blur_commit(handle.kdeBlur);
        }
    }

    wl_region_destroy(region);
    wl_surface_commit(surface);

    connect(window, &QObject::destroyed, this, [this, window]() {
        m_handles.remove(window);
    }, Qt::UniqueConnection);
}

bool WaylandBlurManager::eventFilter(QObject *obj, QEvent *event)
{
    auto *window = qobject_cast<QWindow *>(obj);
    if (!window) {
        return QObject::eventFilter(obj, event);
    }

    switch (event->type()) {
    case QEvent::Expose:
    case QEvent::Resize:
    case QEvent::Show: {
        const QVariant prop = window->property("ENABLE_BLUR_BEHIND_HINT");
        if (prop.isValid() && prop.toBool()) {
            setBlurForWindow(window, true);
        }
        break;
    }
    case QEvent::DynamicPropertyChange: {
        const auto *pe = static_cast<QDynamicPropertyChangeEvent *>(event);
        if (pe->propertyName() == "ENABLE_BLUR_BEHIND_HINT"
            || pe->propertyName() == "KUTE_BLUR_CORNER_RADIUS") {
            setBlurForWindow(window, window->property("ENABLE_BLUR_BEHIND_HINT").toBool());
        }
        break;
    }
    case QEvent::Hide:
        clearWindowBlur(window);
        break;
    default:
        break;
    }
    return QObject::eventFilter(obj, event);
}

#else

WaylandBlurManager::WaylandBlurManager(QObject *parent)
    : QObject(parent)
{
}

WaylandBlurManager::~WaylandBlurManager() = default;

bool WaylandBlurManager::isAvailable() const { return false; }
void WaylandBlurManager::setBlurForWindow(QWindow *, bool) {}
bool WaylandBlurManager::eventFilter(QObject *obj, QEvent *event) { return QObject::eventFilter(obj, event); }

#endif

} // namespace Kute
