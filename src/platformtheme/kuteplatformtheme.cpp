#include "kuteplatformtheme.h"
#include "kdecolorscheme.h"
#include "svgcoloriconengine.h"
#include "waylandblur.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QDynamicPropertyChangeEvent>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QGuiApplication>
#include <QPixmapCache>
#include <QIcon>
#include <QLibraryInfo>
#include <QMimeDatabase>
#include <QRegularExpression>
#include <QStyle>
#include <QStyleFactory>
#include <QWidget>
#include <qpa/qplatformthemefactory_p.h>
#include <qpa/qwindowsysteminterface.h>

#ifdef KUTE_HAS_DBUS
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#endif

#ifdef KUTE_HAS_QUICKCONTROLS2
#include <QQuickStyle>
#endif

#ifdef KUTE_HAS_KF6_ICONTHEMES
#include <KIconEngine>
#include <KIconLoader>
#endif

Q_LOGGING_CATEGORY(lcKute, "kute", QtWarningMsg)

namespace Kute {

namespace {

#ifdef KUTE_HAS_DBUS
QColor parsePortalAccent(const QVariant &v)
{
    if (v.canConvert<QDBusArgument>()) {
        const auto arg = v.value<QDBusArgument>();
        if (arg.currentType() == QDBusArgument::StructureType) {
            double r = 0.0, g = 0.0, b = 0.0;
            arg.beginStructure();
            arg >> r >> g >> b;
            arg.endStructure();
            if (r >= 0.0 && r <= 1.0 && g >= 0.0 && g <= 1.0 && b >= 0.0 && b <= 1.0) {
                return QColor::fromRgbF(float(r), float(g), float(b));
            }
        }
    }
    return {};
}
#endif

#ifdef KUTE_HAS_QUICKCONTROLS2
bool qmlStyleModuleExists(const QString &relPath)
{
    const QString qmlDir = QLibraryInfo::path(QLibraryInfo::QmlImportsPath);
    return QDir(qmlDir + relPath).exists();
}
#endif

} // namespace

KutePlatformTheme::KutePlatformTheme()
{
    if (const QFont *sys = QGenericUnixTheme::font(QPlatformTheme::SystemFont)) {
        m_generalFont = *sys;
        m_menuFont = *sys;
        m_smallFont = *sys;
        m_toolbarFont = *sys;
        m_titleBarFont = *sys;
    }
    if (const QFont *fix = QGenericUnixTheme::font(QPlatformTheme::FixedFont)) {
        m_fixedFont = *fix;
    }
    m_serifFont = QFont(QStringLiteral("serif"));

    m_reloadDebounce.setSingleShot(true);
    m_reloadDebounce.setInterval(150);
    connect(&m_reloadDebounce, &QTimer::timeout, this, &KutePlatformTheme::reloadFromDisk);

    if (QGuiApplication::desktopSettingsAware()) {
        readSettings();

        if (!m_isIgnored && m_settings.customPalette
            && KdeColorScheme::isKdeColorSchemeFile(m_settings.colorSchemePath)) {
            if (QCoreApplication *app = QCoreApplication::instance()) {
                app->setProperty("KDE_COLOR_SCHEME_PATH", m_settings.colorSchemePath);
            }
        }

        configureQuickControlsStyle();

        // Initialize Wayland ext-background-effect-v1 / kde-blur manager
        m_waylandBlur = std::make_unique<WaylandBlurManager>(this);

        QMetaObject::invokeMethod(this, &KutePlatformTheme::applySettings, Qt::QueuedConnection);
        QMetaObject::invokeMethod(this, &KutePlatformTheme::setupWatchersAndDbus, Qt::QueuedConnection);
    }

    if (QCoreApplication *app = QCoreApplication::instance()) {
        app->installEventFilter(this);
    }
    qCDebug(lcKute) << "Initialized Kute platform theme" << KUTE_VERSION;
}

KutePlatformTheme::~KutePlatformTheme() = default;

bool KutePlatformTheme::hasWidgets()
{
    return qobject_cast<QApplication *>(QCoreApplication::instance()) != nullptr;
}

QFont KutePlatformTheme::parseFontOrFallback(const QString &fontStr, const QFont &fallback)
{
    const QString trimmed = fontStr.trimmed();
    if (trimmed.isEmpty()) {
        return fallback;
    }
    QFont f = fallback;
    if (!trimmed.contains(QLatin1Char(','))) {
        f.setFamily(trimmed);
        return f;
    }
    if (f.fromString(trimmed) && !f.family().isEmpty()) {
        return f;
    }
    const QString bareFamily = trimmed.section(QLatin1Char(','), 0, 0).trimmed();
    if (!bareFamily.isEmpty()) {
        f = fallback;
        f.setFamily(bareFamily);
        return f;
    }
    return fallback;
}

void KutePlatformTheme::configureQuickControlsStyle()
{
#ifdef KUTE_HAS_QUICKCONTROLS2
    if (m_isIgnored) {
        return;
    }
    const QString current = QQuickStyle::name();
    if (!current.isEmpty() && current != QStringLiteral("Fusion")) {
        return; // Respect explicit QT_QUICK_CONTROLS_STYLE
    }

    if (m_settings.quickControlsStyle == QStringLiteral("auto") || m_settings.quickControlsStyle.isEmpty()) {
        if (m_settings.preferPlasmaUnion && qmlStyleModuleExists(QStringLiteral("/org/kde/union"))) {
            QQuickStyle::setStyle(QStringLiteral("org.kde.union"));
        } else if (qmlStyleModuleExists(QStringLiteral("/org/kde/desktop"))) {
            QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
        }
    } else {
        QQuickStyle::setStyle(m_settings.quickControlsStyle);
    }
#endif
}

QString KutePlatformTheme::effectiveIconFallbackTheme() const
{
    const QString fb = m_settings.iconFallbackTheme;
    if (m_palette.has_value() && KdeColorScheme::isDarkPalette(*m_palette)) {
        if (fb.isEmpty() || fb.compare(QStringLiteral("breeze"), Qt::CaseInsensitive) == 0) {
            return QStringLiteral("breeze-dark");
        }
    }
    return fb;
}

void KutePlatformTheme::ensureDialogTheme() const
{
    if (m_dialogThemeLoaded || m_isIgnored) {
        return;
    }
    m_dialogThemeLoaded = true;

    const QString dlg = m_settings.standardDialogs;
    if (dlg.isEmpty() || dlg == QStringLiteral("default")) {
        return;
    }

    // Prevent recursive deadlock when running inside xdg-desktop-portal-kde itself
    const QString appName = QCoreApplication::instance() ? QCoreApplication::applicationName() : QString();
    if (dlg.contains(QStringLiteral("portal"), Qt::CaseInsensitive)
        && appName.contains(QStringLiteral("xdg-desktop-portal"), Qt::CaseInsensitive)) {
        return;
    }

    const QStringList keys = QPlatformThemeFactory::keys();
    if (keys.contains(dlg)) {
        m_dialogTheme.reset(QPlatformThemeFactory::create(dlg));
    }
}

void KutePlatformTheme::queryPortalStartupSettingsAsync()
{
#ifdef KUTE_HAS_DBUS
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        return;
    }

    // Single non-blocking ReadAll call eliminates synchronous D-Bus startup latency/deadlocks
    QDBusMessage msg = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.portal.Desktop"),
        QStringLiteral("/org/freedesktop/portal/desktop"),
        QStringLiteral("org.freedesktop.portal.Settings"),
        QStringLiteral("ReadAll")
    );
    msg << QStringList{QStringLiteral("org.freedesktop.appearance")};

    QDBusPendingCall call = bus.asyncCall(msg);
    auto *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusMessage reply = w->reply();
        if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
            return;
        }

        const QVariant arg0 = reply.arguments().at(0);
        if (!arg0.canConvert<QDBusArgument>()) {
            return;
        }

        bool themeChanged = false;
        bool accentChanged = false;
        const auto outerMap = arg0.value<QDBusArgument>();
        outerMap.beginMap();
        while (!outerMap.atEnd()) {
            QString ns;
            QVariantMap entries;
            outerMap.beginMapEntry();
            outerMap >> ns >> entries;
            outerMap.endMapEntry();
            if (ns != QStringLiteral("org.freedesktop.appearance")) {
                continue;
            }

            auto unwrap = [](const QVariant &raw) -> QVariant {
                return raw.canConvert<QDBusVariant>() ? raw.value<QDBusVariant>().variant() : raw;
            };

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
            if (entries.contains(QStringLiteral("color-scheme"))) {
                const uint val = unwrap(entries.value(QStringLiteral("color-scheme"))).toUInt();
                const Qt::ColorScheme next = (val == 1) ? Qt::ColorScheme::Dark
                                                        : (val == 2 ? Qt::ColorScheme::Light : Qt::ColorScheme::Unknown);
                if (next != m_portalColorScheme) {
                    m_portalColorScheme = next;
                    themeChanged = true;
                }
            }
#endif
            if (entries.contains(QStringLiteral("contrast"))) {
                const bool hc = (unwrap(entries.value(QStringLiteral("contrast"))).toUInt() == 1);
                if (hc != m_portalHighContrast) {
                    m_portalHighContrast = hc;
                    themeChanged = true;
                }
            }
            if (entries.contains(QStringLiteral("reduced-motion"))) {
                const bool rm = (unwrap(entries.value(QStringLiteral("reduced-motion"))).toUInt() == 1);
                if (rm != m_portalReducedMotion) {
                    m_portalReducedMotion = rm;
                    themeChanged = true;
                }
            }
            if (entries.contains(QStringLiteral("accent-color"))) {
                const QColor acc = parsePortalAccent(unwrap(entries.value(QStringLiteral("accent-color"))));
                if (acc.isValid() && acc != m_portalAccentColor) {
                    m_portalAccentColor = acc;
                    accentChanged = true;
                }
            }
        }
        outerMap.endMap();

        if (accentChanged) {
            scheduleReload();
        } else if (themeChanged) {
            QWindowSystemInterface::handleThemeChange();
        }
    });
#endif
}

bool KutePlatformTheme::usePlatformNativeDialog(DialogType type) const
{
    ensureDialogTheme();
    if (m_dialogTheme) {
        return m_dialogTheme->usePlatformNativeDialog(type);
    }
    return QGenericUnixTheme::usePlatformNativeDialog(type);
}

QPlatformDialogHelper *KutePlatformTheme::createPlatformDialogHelper(DialogType type) const
{
    ensureDialogTheme();
    if (m_dialogTheme) {
        return m_dialogTheme->createPlatformDialogHelper(type);
    }
    return QGenericUnixTheme::createPlatformDialogHelper(type);
}

const QPalette *KutePlatformTheme::palette(Palette type) const
{
    if (type == SystemPalette && !m_isIgnored && m_palette.has_value()) {
        return &(*m_palette);
    }
    return QGenericUnixTheme::palette(type);
}

const QFont *KutePlatformTheme::font(Font type) const
{
    if (m_isIgnored || !m_settings.overrideFonts) {
        return QGenericUnixTheme::font(type);
    }
    switch (type) {
    case FixedFont:
        return &m_fixedFont;
    case MenuFont:
    case MenuBarFont:
    case MenuItemFont:
        return &m_menuFont;
    case SmallFont:
    case MiniFont:
        return &m_smallFont;
    case ToolButtonFont:
        return &m_toolbarFont;
    case TitleBarFont:
    case MdiSubWindowTitleFont:
    case DockWidgetTitleFont:
        return &m_titleBarFont;
    default:
        return &m_generalFont;
    }
}

QVariant KutePlatformTheme::themeHint(ThemeHint hint) const
{
    if (m_isIgnored) {
        return QGenericUnixTheme::themeHint(hint);
    }

    switch (hint) {
    case StyleNames:
        return QStringList{QStringLiteral("kute-proxy"), QStringLiteral("Kute"), QStringLiteral("Fusion")};
    case SystemIconThemeName:
        if (!m_settings.iconTheme.isEmpty()) {
            return m_settings.iconTheme;
        }
        break;
    case SystemIconFallbackThemeName: {
        const QString fb = effectiveIconFallbackTheme();
        if (!fb.isEmpty()) {
            return fb;
        }
        break;
    }
    case IconThemeSearchPaths:
        return Config::iconThemeSearchPaths();
    case CursorFlashTime:
        return m_settings.cursorFlashTime;
    case MouseDoubleClickInterval:
        return m_settings.doubleClickInterval;
    case WheelScrollLines:
        return m_settings.wheelScrollLines;
    case ToolButtonStyle:
        return m_settings.toolButtonStyle;
    case DialogButtonBoxLayout:
        return m_settings.buttonBoxLayout;
    case DialogButtonBoxButtonsHaveIcons:
        return m_settings.dialogButtonsHaveIcons;
    case KeyboardScheme:
        return m_settings.keyboardScheme;
    case ShowShortcutsInContextMenus:
        return m_settings.showShortcutsInContextMenus;
    case UiEffects: {
        int fx = GeneralUiEffect | AnimateMenuUiEffect | AnimateComboUiEffect | AnimateTooltipUiEffect;
        if (m_settings.hoverEffect) {
            fx |= HoverEffect;
        }
        if (m_settings.reducedMotion || m_portalReducedMotion || qFuzzyIsNull(m_kdeAnimDurationFactor)) {
            fx &= ~(AnimateMenuUiEffect | AnimateComboUiEffect | AnimateTooltipUiEffect | AnimateToolBoxUiEffect);
        }
        return fx;
    }
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    case MouseCursorTheme:
        if (!m_settings.cursorTheme.isEmpty()) {
            return m_settings.cursorTheme;
        }
        break;
    case MouseCursorSize:
        if (m_settings.cursorSize > 0) {
            return QSize(m_settings.cursorSize, m_settings.cursorSize);
        }
        break;
#endif
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
    case ShowIconsInMenus:
        return m_settings.menusHaveIcons;
#endif
    default:
        break;
    }

    return QGenericUnixTheme::themeHint(hint);
}

QIcon KutePlatformTheme::fileIcon(const QFileInfo &fileInfo, QPlatformTheme::IconOptions iconOptions) const
{
    if ((iconOptions & DontUseCustomDirectoryIcons) && fileInfo.isDir()) {
        return QIcon::fromTheme(QStringLiteral("inode-directory"));
    }
    QMimeDatabase db;
    const QMimeType mime = db.mimeTypeForFile(fileInfo);
    return QIcon::fromTheme(mime.iconName());
}

QIconEngine *KutePlatformTheme::createIconEngine(const QString &iconName) const
{
#ifdef KUTE_HAS_KF6_ICONTHEMES
    return new KIconEngine(iconName, KIconLoader::global());
#else
    return new SvgColorIconEngine(iconName);
#endif
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
Qt::ColorScheme KutePlatformTheme::colorScheme() const
{
    if (m_isIgnored || m_inColorScheme) {
        return QGenericUnixTheme::colorScheme();
    }
    if (m_requestedColorScheme.has_value() && *m_requestedColorScheme != Qt::ColorScheme::Unknown) {
        return *m_requestedColorScheme;
    }
    switch (m_settings.colorSchemePreference) {
    case ColorSchemePreference::ForceDark:
        return Qt::ColorScheme::Dark;
    case ColorSchemePreference::ForceLight:
        return Qt::ColorScheme::Light;
    case ColorSchemePreference::FollowPortal:
        if (m_portalColorScheme != Qt::ColorScheme::Unknown) {
            return m_portalColorScheme;
        }
        break;
    case ColorSchemePreference::AutoFromPalette:
        break;
    }

    m_inColorScheme = true;
    Qt::ColorScheme detected = Qt::ColorScheme::Unknown;
    if (m_palette.has_value()) {
        detected = KdeColorScheme::isDarkPalette(*m_palette) ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light;
    } else {
        detected = QGenericUnixTheme::colorScheme();
    }
    m_inColorScheme = false;
    return detected;
}
#endif

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
void KutePlatformTheme::requestColorScheme(Qt::ColorScheme scheme)
{
    m_requestedColorScheme = scheme;
    QWindowSystemInterface::handleThemeChange();
}
#endif

#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
Qt::ContrastPreference KutePlatformTheme::contrastPreference() const
{
    return (m_settings.highContrast || m_portalHighContrast)
               ? Qt::ContrastPreference::HighContrast
               : Qt::ContrastPreference::NoPreference;
}
#endif

#if QT_VERSION >= QT_VERSION_CHECK(6, 12, 0)
Qt::MotionPreference KutePlatformTheme::motionPreference() const
{
    const bool reduced = m_settings.reducedMotion
                         || m_portalReducedMotion
                         || qFuzzyIsNull(m_kdeAnimDurationFactor);
    return reduced ? Qt::MotionPreference::ReducedMotion : Qt::MotionPreference::NoPreference;
}
#endif

bool KutePlatformTheme::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == QCoreApplication::instance()
        && event->type() == QEvent::DynamicPropertyChange
        && !m_isIgnored
        && m_settings.customPalette
        && KdeColorScheme::isKdeColorSchemeFile(m_settings.colorSchemePath)) {
        const auto *propEvent = static_cast<QDynamicPropertyChangeEvent *>(event);
        if (propEvent->propertyName() == "KDE_COLOR_SCHEME_PATH"
            && obj->property("KDE_COLOR_SCHEME_PATH").toString().isEmpty()) {
            obj->setProperty("KDE_COLOR_SCHEME_PATH", m_settings.colorSchemePath);
            scheduleReload();
        }
    }
    return QObject::eventFilter(obj, event);
}

void KutePlatformTheme::readSettings()
{
    const QString appName = QCoreApplication::instance() ? QCoreApplication::applicationName() : QString();
    m_settings = Config::loadForApplication(appName);
    m_kdeAnimDurationFactor = KdeColorScheme::kdeAnimationDurationFactor();

    if (!m_initialized) {
        const QString appPath = QCoreApplication::applicationFilePath();
        m_isIgnored = m_settings.ignoredApplications.contains(appPath)
                      || m_settings.ignoredApplications.contains(appName);
    }

    if (m_isIgnored) {
        m_palette.reset();
        return;
    }

    if (m_settings.customPalette && !m_settings.colorSchemePath.isEmpty()) {
        m_palette = KdeColorScheme::loadPalette(m_settings.colorSchemePath);
    } else {
        m_palette = KdeColorScheme::loadFromKdeGlobals();
    }

    // Apply explicit user accent override or XDG Portal accent color
    QColor customAccent;
    if (!m_settings.accentColorOverride.isEmpty()) {
        const QColor parsed(m_settings.accentColorOverride);
        if (parsed.isValid()) {
            customAccent = parsed;
        }
    } else if (m_settings.colorSchemePreference == ColorSchemePreference::FollowPortal
               && m_portalAccentColor.isValid()) {
        customAccent = m_portalAccentColor;
    }
    if (customAccent.isValid() && m_palette.has_value()) {
        const QColor hlText = (customAccent.lightnessF() < 0.56) ? QColor(245, 247, 249) : QColor(28, 32, 36);
        m_palette->setColor(QPalette::Active, QPalette::Highlight, customAccent);
        m_palette->setColor(QPalette::Inactive, QPalette::Highlight, customAccent);
        m_palette->setColor(QPalette::Active, QPalette::HighlightedText, hlText);
        m_palette->setColor(QPalette::Inactive, QPalette::HighlightedText, hlText);
        m_palette->setColor(QPalette::Active, QPalette::Link, customAccent);
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
        m_palette->setColor(QPalette::Active, QPalette::Accent, customAccent);
        m_palette->setColor(QPalette::Inactive, QPalette::Accent, customAccent);
#endif
    }

    const QFont sysFont = QGenericUnixTheme::font(SystemFont) ? *QGenericUnixTheme::font(SystemFont) : QFont();
    const QFont fixFont = QGenericUnixTheme::font(FixedFont) ? *QGenericUnixTheme::font(FixedFont) : QFont(QStringLiteral("monospace"));

    QFont comfortableBase = sysFont;
    if (m_settings.generalFont.trimmed().isEmpty()
        && m_settings.displayDensity == DisplayDensity::Comfortable
        && comfortableBase.pointSizeF() > 0.0
        && comfortableBase.pointSizeF() < 11.0) {
        comfortableBase.setPointSizeF(11.0);
    }
    m_generalFont = parseFontOrFallback(m_settings.generalFont, comfortableBase);
    m_fixedFont = parseFontOrFallback(m_settings.fixedFont, fixFont);
    m_serifFont = parseFontOrFallback(m_settings.serifFont, QFont(QStringLiteral("serif")));
    m_menuFont = parseFontOrFallback(m_settings.menuFont, m_generalFont);
    m_smallFont = parseFontOrFallback(m_settings.smallFont, m_generalFont);
    m_toolbarFont = parseFontOrFallback(m_settings.toolbarFont, m_generalFont);
    QFont defaultTitle = m_generalFont;
    if (m_settings.titleBarFont.trimmed().isEmpty() && m_settings.texture.cornerRadius <= 0) {
        if (defaultTitle.pointSizeF() > 0.0) {
            defaultTitle.setPointSizeF(qBound(12.5, defaultTitle.pointSizeF() * 1.32, 20.0));
        }
        defaultTitle.setWeight(QFont::Light);
    }
    m_titleBarFont = parseFontOrFallback(m_settings.titleBarFont, defaultTitle);

    auto syncSub = [&](const QString &alias, const QString &family) {
        QFont::removeSubstitutions(alias);
        if (m_settings.overrideFonts && !family.isEmpty()) {
            QFont::insertSubstitution(alias, family);
        }
    };
    const QString sansFam = m_settings.generalFont.trimmed().section(QLatin1Char(','), 0, 0).trimmed();
    const QString serifFam = m_settings.serifFont.trimmed().section(QLatin1Char(','), 0, 0).trimmed();
    const QString monoFam = m_settings.fixedFont.trimmed().section(QLatin1Char(','), 0, 0).trimmed();
    syncSub(QStringLiteral("sans-serif"), sansFam);
    syncSub(QStringLiteral("system-ui"), sansFam);
    syncSub(QStringLiteral("ui-sans-serif"), sansFam);
    syncSub(QStringLiteral("serif"), serifFam);
    syncSub(QStringLiteral("ui-serif"), serifFam);
    syncSub(QStringLiteral("monospace"), monoFam);
    syncSub(QStringLiteral("ui-monospace"), monoFam);

    auto applyRenderPrefs = [&](QFont &f) {
        QFont::StyleStrategy strat = static_cast<QFont::StyleStrategy>(
            f.styleStrategy() & ~(QFont::NoAntialias | QFont::PreferAntialias));
        if (!m_settings.fontAntialiasing) {
            strat = static_cast<QFont::StyleStrategy>(strat | QFont::NoAntialias);
        } else {
            strat = static_cast<QFont::StyleStrategy>(strat | QFont::PreferAntialias);
        }
        f.setStyleStrategy(strat);

        if (m_settings.fontHinting == QStringLiteral("hintnone")) {
            f.setHintingPreference(QFont::PreferNoHinting);
        } else if (m_settings.fontHinting == QStringLiteral("hintslight")
                   || m_settings.fontHinting == QStringLiteral("hintmedium")) {
            f.setHintingPreference(QFont::PreferVerticalHinting);
        } else if (m_settings.fontHinting == QStringLiteral("hintfull")) {
            f.setHintingPreference(QFont::PreferFullHinting);
        } else {
            f.setHintingPreference(QFont::PreferDefaultHinting);
        }
    };
    applyRenderPrefs(m_generalFont);
    applyRenderPrefs(m_fixedFont);
    applyRenderPrefs(m_serifFont);
    applyRenderPrefs(m_menuFont);
    applyRenderPrefs(m_smallFont);
    applyRenderPrefs(m_toolbarFont);
    applyRenderPrefs(m_titleBarFont);

    QCoreApplication::setAttribute(Qt::AA_DontShowIconsInMenus, !m_settings.menusHaveIcons);

    if (hasWidgets()) {
        m_userStyleSheet = loadStyleSheets(m_settings.styleSheets);
    }
}

void KutePlatformTheme::applySettings()
{
    if (!QGuiApplication::desktopSettingsAware() || m_isIgnored) {
        m_initialized = true;
        return;
    }

    if (QCoreApplication *app = QCoreApplication::instance()) {
        if (m_settings.customPalette && KdeColorScheme::isKdeColorSchemeFile(m_settings.colorSchemePath)) {
            app->setProperty("KDE_COLOR_SCHEME_PATH", m_settings.colorSchemePath);
        } else if (m_initialized) {
            app->setProperty("KDE_COLOR_SCHEME_PATH", QVariant());
        }
    }

    if (!m_settings.iconTheme.isEmpty()) {
        QIcon::setThemeName(m_settings.iconTheme);
    }
    const QString fb = effectiveIconFallbackTheme();
    if (!fb.isEmpty()) {
        QIcon::setFallbackThemeName(fb);
    }

    if (m_settings.overrideFonts) {
        QGuiApplication::setFont(m_generalFont);
    }
    if (hasWidgets()) {
        if (m_settings.overrideFonts) {
            QApplication::setFont(m_generalFont);
            QApplication::setFont(m_menuFont, "QMenu");
            QApplication::setFont(m_menuFont, "QMenuBar");
            QApplication::setFont(m_smallFont, "QStatusBar");
            QApplication::setFont(m_smallFont, "QTipLabel");
            QApplication::setFont(m_toolbarFont, "QToolBar");
            QApplication::setFont(m_toolbarFont, "QToolButton");
            QApplication::setFont(m_titleBarFont, "QDockWidgetTitle");
            QApplication::setFont(m_fixedFont, "QPlainTextEdit");
        }
        if (m_initialized) {
            QApplication::setWheelScrollLines(m_settings.wheelScrollLines);
            Config::reloadStyleInstances();
        }

        if (m_userStyleSheet != m_prevStyleSheet) {
            QString appCss = qApp->styleSheet();
            if (!m_prevStyleSheet.isEmpty()) {
                const int idx = appCss.indexOf(m_prevStyleSheet);
                if (idx >= 0) {
                    appCss.remove(idx, m_prevStyleSheet.size());
                }
            }
            qApp->setStyleSheet(m_userStyleSheet + appCss);
            m_prevStyleSheet = m_userStyleSheet;
        }
    }

    if (m_initialized) {
        QWindowSystemInterface::handleThemeChange();
        QCoreApplication::postEvent(qGuiApp, new QEvent(QEvent::ApplicationFontChange));
        if (hasWidgets()) {
            for (QWidget *w : QApplication::allWidgets()) {
                QCoreApplication::postEvent(w, new QEvent(QEvent::ThemeChange));
            }
        }
    }

    m_initialized = true;
}

void KutePlatformTheme::setupWatchersAndDbus()
{
    if (m_isIgnored) {
        return;
    }

    m_watcher = new QFileSystemWatcher(this);
    QDir().mkpath(Config::configDir());
    m_watcher->addPath(Config::configDir());
    if (QFileInfo::exists(Config::configFile())) {
        m_watcher->addPath(Config::configFile());
    }
    if (QFileInfo::exists(Config::kdeGlobalsFile())) {
        m_watcher->addPath(Config::kdeGlobalsFile());
    }
    connect(m_watcher, &QFileSystemWatcher::fileChanged, this, [this](const QString &path) {
        if (QFileInfo::exists(path) && !m_watcher->files().contains(path)) {
            m_watcher->addPath(path);
        }
        scheduleReload();
    });
    connect(m_watcher, &QFileSystemWatcher::directoryChanged, this, &KutePlatformTheme::scheduleReload);

#ifdef KUTE_HAS_DBUS
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.isConnected()) {
        bus.connect(
            QStringLiteral("org.freedesktop.portal.Desktop"),
            QStringLiteral("/org/freedesktop/portal/desktop"),
            QStringLiteral("org.freedesktop.portal.Settings"),
            QStringLiteral("SettingChanged"),
            this,
            SLOT(onPortalSettingChanged(QString,QString,QDBusVariant))
        );

        bus.connect(
            QString(),
            QStringLiteral("/KGlobalSettings"),
            QStringLiteral("org.kde.KGlobalSettings"),
            QStringLiteral("notifyChange"),
            this,
            SLOT(onKdeGlobalSettingsChanged(int,int))
        );

        queryPortalStartupSettingsAsync();
    }
#endif
}

void KutePlatformTheme::scheduleReload()
{
    m_reloadDebounce.start();
}

void KutePlatformTheme::reloadFromDisk()
{
    qCDebug(lcKute) << "Hot-reloading Kute settings";
    QPixmapCache::clear();
    readSettings();
    applySettings();
}

#ifdef KUTE_HAS_DBUS
void KutePlatformTheme::onPortalSettingChanged(const QString &ns, const QString &key, const QDBusVariant &value)
{
    if (ns != QStringLiteral("org.freedesktop.appearance")) {
        return;
    }
    const QVariant v = value.variant();
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    if (key == QStringLiteral("color-scheme")) {
        const uint val = v.toUInt();
        m_portalColorScheme = (val == 1) ? Qt::ColorScheme::Dark
                                         : (val == 2 ? Qt::ColorScheme::Light : Qt::ColorScheme::Unknown);
        QWindowSystemInterface::handleThemeChange();
    } else
#endif
    if (key == QStringLiteral("contrast")) {
        m_portalHighContrast = (v.toUInt() == 1);
        QWindowSystemInterface::handleThemeChange();
    } else if (key == QStringLiteral("reduced-motion")) {
        m_portalReducedMotion = (v.toUInt() == 1);
        QWindowSystemInterface::handleThemeChange();
    } else if (key == QStringLiteral("accent-color")) {
        m_portalAccentColor = parsePortalAccent(v);
        scheduleReload();
    }
}

void KutePlatformTheme::onKdeGlobalSettingsChanged(int changeType, int /*arg*/)
{
    if (changeType == 0 || changeType == 1 || changeType == 2 || changeType == 4) {
        scheduleReload();
    }
}
#endif

QString KutePlatformTheme::loadStyleSheets(const QStringList &paths) const
{
    QString out;
    for (const QString &raw : paths) {
        const QString p = Config::resolvePath(raw);
        QFile f(p);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            continue;
        }
        out.append(QString::fromUtf8(f.readAll()));
        if (!out.endsWith(QLatin1Char('\n'))) {
            out.append(QLatin1Char('\n'));
        }
    }
    static const QRegularExpression commentRe(QStringLiteral("//[^\n]*\n"));
    out.replace(commentRe, QStringLiteral("\n"));
    return out;
}

} // namespace Kute
