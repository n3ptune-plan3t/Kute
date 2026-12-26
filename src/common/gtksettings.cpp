#include "gtksettings.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QProcess>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QTextStream>

namespace Kute {

namespace {

QString configHomeDir()
{
    const QString xdg = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    return xdg.isEmpty() ? (QDir::homePath() + QStringLiteral("/.config")) : xdg;
}

QString writeTextAtomically(const QString &filePath, const QString &content)
{
    const QFileInfo fi(filePath);
    QDir().mkpath(fi.path());
    QSaveFile f(filePath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return QStringLiteral("open failed");
    }
    const QByteArray bytes = content.toUtf8();
    if (f.write(bytes) != bytes.size()) {
        f.cancelWriting();
        return QStringLiteral("write failed");
    }
    return f.commit() ? QString() : QStringLiteral("commit failed");
}

QString writeGtkIniBody(const GtkSettings &s, bool includeLegacyKeys)
{
    QString out;
    QTextStream ts(&out);
    ts << "[Settings]\n";
    ts << "gtk-theme-name=" << s.gtkTheme << "\n";
    if (!s.iconTheme.isEmpty()) {
        ts << "gtk-icon-theme-name=" << s.iconTheme << "\n";
    }
    if (!s.fontName.isEmpty()) {
        ts << "gtk-font-name=" << s.fontName << "\n";
    }
    if (!s.cursorTheme.isEmpty()) {
        ts << "gtk-cursor-theme-name=" << s.cursorTheme << "\n";
    }
    ts << "gtk-cursor-theme-size=" << qBound(12, s.cursorSize, 96) << "\n";
    ts << "gtk-application-prefer-dark-theme=" << (s.preferDark ? 1 : 0) << "\n";
    ts << "gtk-xft-antialias=" << (s.fontAntialiasing == QStringLiteral("none") ? 0 : 1) << "\n";
    ts << "gtk-xft-hinting=" << (s.fontHinting == QStringLiteral("none") ? 0 : 1) << "\n";
    ts << "gtk-xft-hintstyle=hint" << s.fontHinting << "\n";
    ts << "gtk-xft-rgba=" << s.fontRgbaOrder << "\n";
    ts << "gtk-enable-event-sounds=" << (s.enableEventSounds ? 1 : 0) << "\n";
    if (includeLegacyKeys) {
        ts << "gtk-toolbar-style=GTK_TOOLBAR_BOTH_HORIZ\n";
        ts << "gtk-toolbar-icon-size=GTK_ICON_SIZE_LARGE_TOOLBAR\n";
        ts << "gtk-button-images=0\n";
        ts << "gtk-menu-images=1\n";
    }
    return out;
}

QStringList scanThemeDirs(const QStringList &roots, const QString &requiredEntry)
{
    QSet<QString> found;
    for (const QString &root : roots) {
        QDir dir(root);
        if (!dir.exists()) {
            continue;
        }
        const QStringList entries = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString &name : entries) {
            if (QFileInfo::exists(dir.filePath(name + QLatin1Char('/') + requiredEntry))) {
                found.insert(name);
            }
        }
    }
    QStringList list = found.values();
    list.sort(Qt::CaseInsensitive);
    return list;
}

} // namespace

QString GtkSettingsManager::gtk3SettingsPath()
{
    return configHomeDir() + QStringLiteral("/gtk-3.0/settings.ini");
}

QString GtkSettingsManager::gtk4SettingsPath()
{
    return configHomeDir() + QStringLiteral("/gtk-4.0/settings.ini");
}

QString GtkSettingsManager::gtk2RcPath()
{
    return QDir::homePath() + QStringLiteral("/.gtkrc-2.0");
}

QString GtkSettingsManager::xsettingsdConfPath()
{
    return configHomeDir() + QStringLiteral("/xsettingsd/xsettingsd.conf");
}

QString GtkSettingsManager::gtk3ColorsCssPath()
{
    return configHomeDir() + QStringLiteral("/gtk-3.0/kute-colors.css");
}

QString GtkSettingsManager::gtk4ColorsCssPath()
{
    return configHomeDir() + QStringLiteral("/gtk-4.0/kute-colors.css");
}

QStringList GtkSettingsManager::discoverGtkThemes()
{
    const QString home = QDir::homePath();
    const QStringList roots = {
        home + QStringLiteral("/.themes"),
        home + QStringLiteral("/.local/share/themes"),
        QStringLiteral("/usr/local/share/themes"),
        QStringLiteral("/usr/share/themes")
    };
    QStringList themes = scanThemeDirs(roots, QStringLiteral("gtk-3.0"));
    if (!themes.contains(QStringLiteral("Kute"), Qt::CaseInsensitive)) {
        themes.prepend(QStringLiteral("Kute"));
    }
    return themes;
}

QStringList GtkSettingsManager::discoverIconThemes()
{
    const QString home = QDir::homePath();
    const QStringList roots = {
        home + QStringLiteral("/.icons"),
        home + QStringLiteral("/.local/share/icons"),
        QStringLiteral("/usr/local/share/icons"),
        QStringLiteral("/usr/share/icons")
    };
    return scanThemeDirs(roots, QStringLiteral("index.theme"));
}

QStringList GtkSettingsManager::discoverCursorThemes()
{
    const QString home = QDir::homePath();
    const QStringList roots = {
        home + QStringLiteral("/.icons"),
        home + QStringLiteral("/.local/share/icons"),
        QStringLiteral("/usr/local/share/icons"),
        QStringLiteral("/usr/share/icons")
    };
    QStringList cursors = scanThemeDirs(roots, QStringLiteral("cursors"));
    if (!cursors.contains(QStringLiteral("default"), Qt::CaseInsensitive)) {
        cursors.prepend(QStringLiteral("default"));
    }
    return cursors;
}

bool GtkSettingsManager::writeGtk3SettingsIni(const GtkSettings &s, const QString &path)
{
    const QString target = path.isEmpty() ? gtk3SettingsPath() : path;
    return writeTextAtomically(target, writeGtkIniBody(s, true)).isEmpty();
}

bool GtkSettingsManager::writeGtk4SettingsIni(const GtkSettings &s, const QString &path)
{
    const QString target = path.isEmpty() ? gtk4SettingsPath() : path;
    return writeTextAtomically(target, writeGtkIniBody(s, false)).isEmpty();
}

bool GtkSettingsManager::writeGtk2Rc(const GtkSettings &s, const QString &path)
{
    const QString target = path.isEmpty() ? gtk2RcPath() : path;
    QString out;
    QTextStream ts(&out);
    ts << "# Auto-generated by Kute GTK Settings Sync\n";
    ts << "gtk-theme-name=\"" << s.gtkTheme << "\"\n";
    if (!s.iconTheme.isEmpty()) {
        ts << "gtk-icon-theme-name=\"" << s.iconTheme << "\"\n";
    }
    if (!s.fontName.isEmpty()) {
        ts << "gtk-font-name=\"" << s.fontName << "\"\n";
    }
    if (!s.cursorTheme.isEmpty()) {
        ts << "gtk-cursor-theme-name=\"" << s.cursorTheme << "\"\n";
    }
    ts << "gtk-cursor-theme-size=" << qBound(12, s.cursorSize, 96) << "\n";
    ts << "gtk-xft-antialias=" << (s.fontAntialiasing == QStringLiteral("none") ? 0 : 1) << "\n";
    ts << "gtk-xft-hinting=" << (s.fontHinting == QStringLiteral("none") ? 0 : 1) << "\n";
    ts << "gtk-xft-hintstyle=\"hint" << s.fontHinting << "\"\n";
    ts << "gtk-xft-rgba=\"" << s.fontRgbaOrder << "\"\n";
    ts << "gtk-enable-event-sounds=" << (s.enableEventSounds ? 1 : 0) << "\n";
    return writeTextAtomically(target, out).isEmpty();
}

bool GtkSettingsManager::writeXsettingsdConf(const GtkSettings &s, const QString &path)
{
    const QString target = path.isEmpty() ? xsettingsdConfPath() : path;
    QString out;
    QTextStream ts(&out);
    ts << "# Auto-generated by Kute GTK Settings Sync\n";
    ts << "Net/ThemeName \"" << s.gtkTheme << "\"\n";
    if (!s.iconTheme.isEmpty()) {
        ts << "Net/IconThemeName \"" << s.iconTheme << "\"\n";
    }
    if (!s.cursorTheme.isEmpty()) {
        ts << "Gtk/CursorThemeName \"" << s.cursorTheme << "\"\n";
    }
    ts << "Gtk/CursorThemeSize " << qBound(12, s.cursorSize, 96) << "\n";
    if (!s.fontName.isEmpty()) {
        ts << "Gtk/FontName \"" << s.fontName << "\"\n";
    }
    ts << "Xft/Antialias " << (s.fontAntialiasing == QStringLiteral("none") ? 0 : 1) << "\n";
    ts << "Xft/Hinting " << (s.fontHinting == QStringLiteral("none") ? 0 : 1) << "\n";
    ts << "Xft/HintStyle \"hint" << s.fontHinting << "\"\n";
    ts << "Xft/RGBA \"" << s.fontRgbaOrder << "\"\n";
    return writeTextAtomically(target, out).isEmpty();
}

bool GtkSettingsManager::writeKuteGtkColorsCss(const QPalette &pal,
                                               bool isDark,
                                               qreal cornerRadius,
                                               qreal selectionOpacity,
                                               const QString &path)
{
    const QColor win = pal.color(QPalette::Window);
    const QColor fg = pal.color(QPalette::WindowText);
    const QColor base = pal.color(QPalette::Base);
    const QColor btn = pal.color(QPalette::Button);
    const QColor hl = pal.color(QPalette::Highlight);
    const QColor hlFg = pal.color(QPalette::HighlightedText);
    const qreal clampedR = qBound(0.0, cornerRadius, 14.0);
    const qreal selA = qBound(0.25, selectionOpacity, 1.0);

    QString out;
    QTextStream ts(&out);
    ts << "/* Auto-generated by Kute — synced with active Qt color scheme */\n";
    ts << "@define-color kute_sunken " << (isDark ? win.darker(118).name() : win.darker(105).name()) << ";\n";
    ts << "@define-color kute_base " << win.name() << ";\n";
    ts << "@define-color kute_raised " << base.name() << ";\n";
    ts << "@define-color kute_control " << btn.name() << ";\n";
    ts << "@define-color kute_text_primary " << fg.name() << ";\n";
    ts << "@define-color kute_accent " << hl.name() << ";\n";
    ts << "@define-color kute_accent_fg " << hlFg.name() << ";\n";
    ts << "@define-color kute_selection_bg rgba(" << hl.red() << ", " << hl.green() << ", " << hl.blue()
       << ", " << QString::number(selA, 'f', 2) << ");\n\n";
    ts << "@define-color window_bg_color @kute_base;\n";
    ts << "@define-color window_fg_color @kute_text_primary;\n";
    ts << "@define-color view_bg_color @kute_raised;\n";
    ts << "@define-color view_fg_color @kute_text_primary;\n";
    ts << "@define-color accent_bg_color @kute_accent;\n";
    ts << "@define-color accent_fg_color @kute_accent_fg;\n";
    ts << "@define-color theme_bg_color @kute_base;\n";
    ts << "@define-color theme_fg_color @kute_text_primary;\n";
    ts << "@define-color theme_base_color @kute_raised;\n";
    ts << "@define-color theme_text_color @kute_text_primary;\n";
    ts << "@define-color theme_selected_bg_color @kute_selection_bg;\n";
    ts << "@define-color theme_selected_fg_color @kute_accent_fg;\n\n";
    ts << "button, entry, spinbutton, popover > contents, menu { border-radius: "
       << QString::number(clampedR, 'f', 1) << "px; }\n";
    ts << "treeview.view:selected, list row:selected, iconview:selected, selection {\n";
    ts << "  background-color: @kute_selection_bg;\n";
    ts << "  color: @kute_accent_fg;\n";
    ts << "}\n";
    return writeTextAtomically(path, out).isEmpty();
}

bool GtkSettingsManager::ensureGtkCssImport(const QString &gtkCssPath, const QString &importFileName)
{
    const QString importLine = QStringLiteral("@import url(\"%1\");").arg(importFileName);
    QFile f(gtkCssPath);
    QString content;
    if (f.exists()) {
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return false;
        }
        content = QString::fromUtf8(f.readAll());
        f.close();
        if (content.contains(importLine)) {
            return true;
        }
    }
    if (!content.isEmpty() && !content.endsWith(QLatin1Char('\n'))) {
        content.append(QLatin1Char('\n'));
    }
    content.append(importLine + QLatin1Char('\n'));
    return writeTextAtomically(gtkCssPath, content).isEmpty();
}

bool GtkSettingsManager::applyGsettings(const GtkSettings &s)
{
    const QString gsettingsExe = QStandardPaths::findExecutable(QStringLiteral("gsettings"));
    if (gsettingsExe.isEmpty()) {
        return false;
    }
    const QString schema = QStringLiteral("org.gnome.desktop.interface");
    auto runSet = [&](const QString &key, const QString &val) {
        QProcess::execute(gsettingsExe, {QStringLiteral("set"), schema, key, val});
    };
    runSet(QStringLiteral("gtk-theme"), s.gtkTheme);
    if (!s.iconTheme.isEmpty()) {
        runSet(QStringLiteral("icon-theme"), s.iconTheme);
    }
    if (!s.cursorTheme.isEmpty()) {
        runSet(QStringLiteral("cursor-theme"), s.cursorTheme);
    }
    runSet(QStringLiteral("cursor-size"), QString::number(qBound(12, s.cursorSize, 96)));
    if (!s.fontName.isEmpty()) {
        runSet(QStringLiteral("font-name"), s.fontName);
    }
    runSet(QStringLiteral("color-scheme"),
           s.preferDark ? QStringLiteral("prefer-dark") : QStringLiteral("prefer-light"));
    runSet(QStringLiteral("font-hinting"), s.fontHinting);
    runSet(QStringLiteral("font-antialiasing"), s.fontAntialiasing);
    runSet(QStringLiteral("font-rgba-order"), s.fontRgbaOrder);
    runSet(QStringLiteral("text-scaling-factor"), QString::number(qBound(0.5, s.textScalingFactor, 3.0), 'f', 2));
    return true;
}

bool GtkSettingsManager::applyAll(const GtkSettings &s,
                                  const QPalette &pal,
                                  bool isDark,
                                  qreal cornerRadius,
                                  qreal selectionOpacity,
                                  bool runGsettings)
{
    bool ok = true;
    ok &= writeGtk3SettingsIni(s);
    ok &= writeGtk4SettingsIni(s);
    ok &= writeGtk2Rc(s);
    ok &= writeXsettingsdConf(s);
    ok &= writeKuteGtkColorsCss(pal, isDark, cornerRadius, selectionOpacity, gtk3ColorsCssPath());
    ok &= writeKuteGtkColorsCss(pal, isDark, cornerRadius, selectionOpacity, gtk4ColorsCssPath());
    ok &= ensureGtkCssImport(configHomeDir() + QStringLiteral("/gtk-3.0/gtk.css"),
                             QStringLiteral("kute-colors.css"));
    ok &= ensureGtkCssImport(configHomeDir() + QStringLiteral("/gtk-4.0/gtk.css"),
                             QStringLiteral("kute-colors.css"));
    if (runGsettings) {
        applyGsettings(s);
    }
    return ok;
}

QString GtkSettingsManager::fontToGtkName(const QString &qtFontString)
{
    QFont f;
    if (!qtFontString.isEmpty() && f.fromString(qtFontString)) {
        const int pt = (f.pointSize() > 0) ? f.pointSize() : 10;
        return QStringLiteral("%1 %2").arg(f.family()).arg(pt);
    }
    return QStringLiteral("Sans 10");
}

} // namespace Kute
