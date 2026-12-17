#pragma once

#include "kuteconfig.h"

#include <QColor>
#include <QFont>
#include <QLoggingCategory>
#include <QObject>
#include <QPalette>
#include <QTimer>
#include <memory>
#include <optional>

#ifdef KUTE_HAS_DBUS
#include <QDBusVariant>
#endif

#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
#include <private/qgenericunixtheme_p.h>
#else
#include <private/qgenericunixthemes_p.h>
#endif

Q_DECLARE_LOGGING_CATEGORY(lcKute)

class QFileSystemWatcher;

namespace Kute {

class WaylandBlurManager;

class KutePlatformTheme : public QObject, public QGenericUnixTheme {
    Q_OBJECT

public:
    KutePlatformTheme();
    ~KutePlatformTheme() override;

    bool usePlatformNativeDialog(DialogType type) const override;
    QPlatformDialogHelper *createPlatformDialogHelper(DialogType type) const override;

    const QPalette *palette(Palette type = SystemPalette) const override;
    const QFont *font(Font type = SystemFont) const override;
    QVariant themeHint(ThemeHint hint) const override;

    QIcon fileIcon(const QFileInfo &fileInfo,
                   QPlatformTheme::IconOptions iconOptions = {}) const override;
    QIconEngine *createIconEngine(const QString &iconName) const override;

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    Qt::ColorScheme colorScheme() const override;
#endif
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    void requestColorScheme(Qt::ColorScheme scheme) override;
#endif
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    Qt::ContrastPreference contrastPreference() const override;
#endif
#if QT_VERSION >= QT_VERSION_CHECK(6, 12, 0)
    Qt::MotionPreference motionPreference() const override;
#endif

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void applySettings();
    void setupWatchersAndDbus();
    void scheduleReload();
    void reloadFromDisk();
#ifdef KUTE_HAS_DBUS
    void onPortalSettingChanged(const QString &ns, const QString &key, const QDBusVariant &value);
    void onKdeGlobalSettingsChanged(int changeType, int arg);
#endif

private:
    void readSettings();
    void queryPortalStartupSettingsAsync();
    void ensureDialogTheme() const;
    void configureQuickControlsStyle();
    QString effectiveIconFallbackTheme() const;
    QString loadStyleSheets(const QStringList &paths) const;
    static bool hasWidgets();
    static QFont parseFontOrFallback(const QString &fontStr, const QFont &fallback);

    ThemeSettings m_settings;
    std::optional<QPalette> m_palette;
    QFont m_generalFont;
    QFont m_fixedFont;
    QFont m_serifFont;
    QFont m_menuFont;
    QFont m_smallFont;
    QFont m_toolbarFont;
    QFont m_titleBarFont;

    QString m_userStyleSheet;
    QString m_prevStyleSheet;
    bool m_isIgnored = false;
    bool m_initialized = false;
    mutable bool m_inColorScheme = false;

    bool m_portalHighContrast = false;
    bool m_portalReducedMotion = false;
    qreal m_kdeAnimDurationFactor = 1.0;
    QColor m_portalAccentColor;

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    Qt::ColorScheme m_portalColorScheme = Qt::ColorScheme::Unknown;
    std::optional<Qt::ColorScheme> m_requestedColorScheme;
#endif

    mutable std::unique_ptr<QPlatformTheme> m_dialogTheme;
    mutable bool m_dialogThemeLoaded = false;
    std::unique_ptr<WaylandBlurManager> m_waylandBlur;
    QFileSystemWatcher *m_watcher = nullptr;
    QTimer m_reloadDebounce;
};

} // namespace Kute
