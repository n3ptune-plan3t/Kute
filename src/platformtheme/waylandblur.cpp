#include "waylandblur.h"

#include <QDynamicPropertyChangeEvent>
#include <QEvent>
#include <QGuiApplication>
#include <QWindow>

#ifdef KUTE_HAS_WAYLAND_BLUR
#include <cstring>
#include <qpa/qplatformnativeinterface.h>
#include <wayland-client.h>

#include "ext-background-effect-v1-client-protocol.h"
#include "kde-blur-client-protocol.h"
#endif

namespace Kute {

#ifdef KUTE_HAS_WAYLAND_BLUR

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
    if (QGuiApplication::platformName().startsWith(QStringLiteral("wayland"))) {
        initWaylandGlobals();
        if (isAvailable() && qGuiApp) {
            qGuiApp->installEventFilter(this);
        }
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
    return m_compositor != nullptr && (m_extBlurManager != nullptr || m_kdeBlurManager != nullptr);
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
    if (!window || !isAvailable()) {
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

    wl_region *region = wl_compositor_create_region(m_compositor);
    if (!region) {
        return;
    }
    wl_region_add(region, 0, 0, qMax(1, window->width()), qMax(1, window->height()));

    auto &handle = m_handles[window];
    if (m_extBlurManager) {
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
        if (pe->propertyName() == "ENABLE_BLUR_BEHIND_HINT") {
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
