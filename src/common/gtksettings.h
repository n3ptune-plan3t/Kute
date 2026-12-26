#pragma once

#include <QPalette>
#include <QString>
#include <QStringList>

namespace Kute {

// Native C++/Qt GTK 2/3/4 + gsettings + xsettingsd configuration manager
// (modeled on standard FreeDesktop / nwg-look config targets, zero GTK runtime dependency).
struct GtkSettings {
    bool syncWithKute = false; // Strictly opt-in; never modifies GTK configs unless enabled
    QString gtkTheme = QStringLiteral("Kute");
    QString iconTheme;
    QString cursorTheme = QStringLiteral("default");
    int cursorSize = 24;
    QString fontName = QStringLiteral("Sans 10");
    bool preferDark = true;
    QString fontHinting = QStringLiteral("slight");        // none | slight | medium | full
    QString fontAntialiasing = QStringLiteral("grayscale"); // none | grayscale | rgba
    QString fontRgbaOrder = QStringLiteral("rgb");         // rgb | bgr | vrgb | vbgr
    qreal textScalingFactor = 1.0;
    bool enableEventSounds = false;
};

class GtkSettingsManager {
public:
    static QString gtk3SettingsPath();
    static QString gtk4SettingsPath();
    static QString gtk2RcPath();
    static QString xsettingsdConfPath();
    static QString gtk3ColorsCssPath();
    static QString gtk4ColorsCssPath();

    static QStringList discoverGtkThemes();
    static QStringList discoverIconThemes();
    static QStringList discoverCursorThemes();

    static bool writeGtk3SettingsIni(const GtkSettings &s, const QString &path = QString());
    static bool writeGtk4SettingsIni(const GtkSettings &s, const QString &path = QString());
    static bool writeGtk2Rc(const GtkSettings &s, const QString &path = QString());
    static bool writeXsettingsdConf(const GtkSettings &s, const QString &path = QString());
    static bool writeKuteGtkColorsCss(const QPalette &pal,
                                      bool isDark,
                                      qreal cornerRadius,
                                      qreal selectionOpacity,
                                      const QString &path);
    static bool ensureGtkCssImport(const QString &gtkCssPath, const QString &importFileName);
    static bool applyGsettings(const GtkSettings &s);

    // Applies all GTK config files, dynamic kute-colors.css overrides, and gsettings.
    static bool applyAll(const GtkSettings &s,
                         const QPalette &pal,
                         bool isDark,
                         qreal cornerRadius,
                         qreal selectionOpacity,
                         bool runGsettings = true);

    static QString fontToGtkName(const QString &qtFontString);
};

} // namespace Kute
