#include "gtksettings.h"
#include "kdecolorscheme.h"
#include "kuteconfig.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLibraryInfo>
#include <QStandardPaths>
#include <QTextStream>

using namespace Kute;

static void printUsage(QTextStream &out)
{
    out << "kute-ctl " << KUTE_VERSION << " — Scriptable CLI for Kute\n\n"
        << "Usage:\n"
        << "  kute-ctl status\n"
        << "  kute-ctl doctor\n"
        << "  kute-ctl list-schemes\n"
        << "  kute-ctl apply-preset <kute-dark|kute-light|osaka-jade-metal|frosted-minimal|high-contrast-paper>\n"
        << "  kute-ctl toggle-theme\n"
        << "  kute-ctl set-accent <#RRGGBB|none>\n"
        << "  kute-ctl set-scheme <path-to-.colors-or-.conf>\n"
        << "  kute-ctl set-style <Kute|Fusion|Breeze|...>\n"
        << "  kute-ctl set-texture <none|paper_grain|brushed_metal|linen_weave|micro_dot|frosted_glass|custom_image> [opacity] [custom-path]\n"
        << "  kute-ctl set-blur <menus|windows> <on|off> [opacity]\n"
        << "  kute-ctl generate-scheme --name <Name> --bg <#RRGGBB> --fg <#RRGGBB> --accent <#RRGGBB> [--view <#RRGGBB>] [--button <#RRGGBB>] [--out <file.colors>] [--apply]\n"
        << "  kute-ctl generate-scheme --from-json <palette.json> [--name <Name>] [--out <file.colors>] [--apply]\n"
        << "  kute-ctl sync-kde\n"
        << "  kute-ctl sync-gtk [--force]\n"
        << "  kute-ctl sync-fontconfig [--force]\n";
}

static QString findSchemeByFileName(const QString &fileName)
{
    for (const QString &dir : Config::colorSchemeSearchPaths()) {
        const QString candidate = dir + QLatin1Char('/') + fileName;
        if (QFileInfo::exists(candidate)) {
            return QFileInfo(candidate).canonicalFilePath();
        }
    }
    return {};
}

static int runDoctor(QTextStream &out)
{
    out << "Kute " << KUTE_VERSION << " Diagnostics\n";
    out << "----------------------------------------\n";

    // 1. QT_QPA_PLATFORMTHEME
    const QString platformTheme = qEnvironmentVariable("QT_QPA_PLATFORMTHEME");
    if (platformTheme == QStringLiteral("kute")) {
        out << "[OK]   QT_QPA_PLATFORMTHEME=kute\n";
    } else if (platformTheme.isEmpty()) {
        out << "[WARN] QT_QPA_PLATFORMTHEME is unset (run: export QT_QPA_PLATFORMTHEME=kute)\n";
    } else {
        out << "[WARN] QT_QPA_PLATFORMTHEME=" << platformTheme << " (expected: kute)\n";
    }

    // 1b. QT_QUICK_CONTROLS_STYLE check
    const QString qcStyle = qEnvironmentVariable("QT_QUICK_CONTROLS_STYLE");
    if (qcStyle.isEmpty()) {
        out << "[INFO] QT_QUICK_CONTROLS_STYLE is unset (QML apps use Kute default or system style)\n";
    } else {
        out << "[OK]   QT_QUICK_CONTROLS_STYLE=" << qcStyle << "\n";
    }

    // 2. Qt6 compiled vs runtime ABI
    const QString compiledQt = QStringLiteral(QT_VERSION_STR);
    const QString runtimeQt = QString::fromLatin1(qVersion());
    if (compiledQt == runtimeQt) {
        out << "[OK]   Qt6 ABI match: compiled=" << compiledQt << ", runtime=" << runtimeQt << "\n";
    } else {
        out << "[WARN] Qt6 version drift: compiled=" << compiledQt << ", runtime=" << runtimeQt
            << " (rebuild Kute after Qt minor upgrades)\n";
    }

    // 3. Config file
    const QString cfgPath = Config::configFile();
    const ThemeSettings s = Config::load();
    if (QFileInfo::exists(cfgPath)) {
        out << "[OK]   Config file: " << cfgPath << " (style=" << s.style << ")\n";
    } else {
        out << "[INFO] Config file not yet created (" << cfgPath << "); using defaults\n";
    }

    // 4. kdeglobals sync state
    const QString kdeGlobals = Config::kdeGlobalsFile();
    if (QFileInfo::exists(kdeGlobals)) {
        QFile f(kdeGlobals);
        QString content;
        if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            content = QString::fromUtf8(f.readAll());
        }
        const bool hasWindowColors = content.contains(QStringLiteral("[Colors:Window]"));
        const bool hasWidgetStyle = content.contains(QStringLiteral("widgetStyle="));
        if (hasWindowColors && hasWidgetStyle) {
            out << "[OK]   kdeglobals synced (" << kdeGlobals << " with [Colors:Window])\n";
        } else {
            out << "[WARN] kdeglobals missing full color groups (run: kute-ctl sync-kde)\n";
        }
    } else {
        out << "[WARN] ~/.config/kdeglobals missing (run: kute-ctl sync-kde for Dolphin/Kirigami)\n";
    }

    // 5. QML QuickControls2 styles
    const QString qmlDir = QLibraryInfo::path(QLibraryInfo::QmlImportsPath);
    const bool hasUnion = QDir(qmlDir + QStringLiteral("/org/kde/union")).exists();
    const bool hasDesktop = QDir(qmlDir + QStringLiteral("/org/kde/desktop")).exists();
    out << "[INFO] QML styles: org.kde.union=" << (hasUnion ? "available" : "not installed")
        << ", org.kde.desktop=" << (hasDesktop ? "available" : "not installed") << "\n";

    // 6. Wayland session & CSD
    const QString waylandDisplay = qEnvironmentVariable("WAYLAND_DISPLAY");
    const QString waylandDeco = qEnvironmentVariable("QT_WAYLAND_DECORATION");
    if (!waylandDisplay.isEmpty()) {
        out << "[OK]   Wayland session active (WAYLAND_DISPLAY=" << waylandDisplay << ")\n";
    } else {
        out << "[INFO] WAYLAND_DISPLAY is unset (non-Wayland or headless session)\n";
    }
    out << "[INFO] QT_WAYLAND_DECORATION=" << (waylandDeco.isEmpty() ? QStringLiteral("(default)") : waylandDeco)
        << " | KDE SingleClick=" << (KdeColorScheme::kdeSingleClick() ? "true" : "false")
        << " | AnimFactor=" << KdeColorScheme::kdeAnimationDurationFactor() << "\n";

    return 0;
}

static int applyPreset(const QString &presetName, QTextStream &out, QTextStream &err)
{
    ThemeSettings s = Config::load();
    const QString p = presetName.toLower();

    if (p == QStringLiteral("kute-dark")) {
        s.style = QStringLiteral("Kute");
        s.texture.type = TextureType::PaperGrain;
        s.texture.opacity = 0.06;
        s.texture.scale = 1.0;
        s.texture.cornerRadius = 7;
        s.texture.blend = TextureBlend::SoftLight;
        s.texture.borderContrast = 1.0;
        s.texture.windowAnchoredTiling = true;
        s.texture.blurBehindMenus = false;
        s.texture.menuOpacity = 1.0;
        s.texture.blurBehindWindows = false;
        s.texture.windowOpacity = 1.0;
        s.texture.enableAnimations = true;
        s.texture.animationDurationMs = 115;
        s.highContrast = false;
        const QString scheme = findSchemeByFileName(QStringLiteral("KuteDark.colors"));
        if (!scheme.isEmpty()) {
            s.customPalette = true;
            s.colorSchemePath = scheme;
        }
    } else if (p == QStringLiteral("kute-light")) {
        s.style = QStringLiteral("Kute");
        s.texture.type = TextureType::PaperGrain;
        s.texture.opacity = 0.05;
        s.texture.scale = 1.0;
        s.texture.cornerRadius = 7;
        s.texture.blend = TextureBlend::SoftLight;
        s.texture.borderContrast = 1.0;
        s.texture.windowAnchoredTiling = true;
        s.texture.blurBehindMenus = false;
        s.texture.menuOpacity = 1.0;
        s.texture.blurBehindWindows = false;
        s.texture.windowOpacity = 1.0;
        s.texture.enableAnimations = true;
        s.texture.animationDurationMs = 115;
        s.highContrast = false;
        const QString scheme = findSchemeByFileName(QStringLiteral("KuteLight.colors"));
        if (!scheme.isEmpty()) {
            s.customPalette = true;
            s.colorSchemePath = scheme;
        }
    } else if (p == QStringLiteral("osaka-jade-metal")) {
        s.style = QStringLiteral("Kute");
        s.texture.type = TextureType::BrushedMetal;
        s.texture.opacity = 0.14;
        s.texture.scale = 1.0;
        s.texture.cornerRadius = 7;
        s.texture.blend = TextureBlend::SoftLight;
        s.texture.borderContrast = 1.0;
        s.texture.windowAnchoredTiling = true;
        s.texture.blurBehindMenus = false;
        s.texture.menuOpacity = 1.0;
        s.texture.blurBehindWindows = false;
        s.texture.windowOpacity = 1.0;
        s.texture.enableAnimations = true;
        s.texture.animationDurationMs = 110;
        s.highContrast = false;
        const QString jade = findSchemeByFileName(QStringLiteral("OsakaJade.colors"));
        if (!jade.isEmpty()) {
            s.customPalette = true;
            s.colorSchemePath = jade;
        }
    } else if (p == QStringLiteral("frosted-minimal")) {
        s.style = QStringLiteral("Kute");
        s.texture.type = TextureType::FrostedGlass;
        s.texture.opacity = 0.10;
        s.texture.scale = 1.0;
        s.texture.cornerRadius = 8;
        s.texture.blend = TextureBlend::SourceOver;
        s.texture.borderContrast = 1.0;
        s.texture.windowAnchoredTiling = true;
        s.texture.blurBehindMenus = true;
        s.texture.menuOpacity = 0.86;
        s.texture.blurBehindWindows = true;
        s.texture.windowOpacity = 0.94;
        s.texture.enableAnimations = true;
        s.texture.animationDurationMs = 120;
        s.highContrast = false;
    } else if (p == QStringLiteral("high-contrast-paper")) {
        s.style = QStringLiteral("Kute");
        s.texture.type = TextureType::PaperGrain;
        s.texture.opacity = 0.06;
        s.texture.scale = 1.0;
        s.texture.cornerRadius = 6;
        s.texture.blend = TextureBlend::SoftLight;
        s.texture.borderContrast = 1.35;
        s.texture.windowAnchoredTiling = true;
        s.texture.blurBehindMenus = false;
        s.texture.blurBehindWindows = false;
        s.texture.enableAnimations = true;
        s.texture.animationDurationMs = 90;
        s.highContrast = true;
        const QString paper = findSchemeByFileName(QStringLiteral("KuteLight.colors"));
        if (!paper.isEmpty()) {
            s.customPalette = true;
            s.colorSchemePath = paper;
        }
    } else {
        err << "Unknown preset: " << presetName
            << "\nAvailable presets: kute-dark, kute-light, osaka-jade-metal, frosted-minimal, high-contrast-paper\n";
        return 1;
    }

    if (!Config::save(s)) {
        err << "Failed to save config\n";
        return 1;
    }
    if (s.syncKdeGlobals) {
        KdeColorScheme::syncToKdeGlobals(s);
    }
    out << "Applied preset: " << p << "\n";
    return 0;
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("kute-ctl"));
    app.setApplicationVersion(QStringLiteral(KUTE_VERSION));

    QTextStream out(stdout);
    QTextStream err(stderr);
    const QStringList args = app.arguments();

    if (args.size() < 2) {
        printUsage(out);
        return 0;
    }

    const QString cmd = args.at(1);
    if (cmd == QStringLiteral("doctor")) {
        return runDoctor(out);
    }

    if (cmd == QStringLiteral("apply-preset") && args.size() >= 3) {
        return applyPreset(args.at(2), out, err);
    }

    if (cmd == QStringLiteral("toggle-theme")) {
        const ThemeSettings s = Config::load();
        bool currentlyDark = true;
        if (s.customPalette && !s.colorSchemePath.isEmpty()) {
            if (const auto pal = KdeColorScheme::loadPalette(s.colorSchemePath)) {
                currentlyDark = KdeColorScheme::isDarkPalette(*pal);
            }
        } else if (const auto pal = KdeColorScheme::loadFromKdeGlobals()) {
            currentlyDark = KdeColorScheme::isDarkPalette(*pal);
        }
        return applyPreset(currentlyDark ? QStringLiteral("kute-light") : QStringLiteral("kute-dark"), out, err);
    }

    if (cmd == QStringLiteral("set-accent") && args.size() >= 3) {
        ThemeSettings s = Config::load();
        const QString val = args.at(2).trimmed();
        if (val.compare(QStringLiteral("none"), Qt::CaseInsensitive) == 0
            || val.compare(QStringLiteral("default"), Qt::CaseInsensitive) == 0) {
            s.accentColorOverride.clear();
        } else {
            const QColor c(val);
            if (!c.isValid()) {
                err << "Invalid color (expected #RRGGBB or 'none'): " << val << "\n";
                return 1;
            }
            s.accentColorOverride = c.name(QColor::HexRgb);
        }
        if (!Config::save(s)) {
            err << "Failed to save config\n";
            return 1;
        }
        out << "Accent override: " << (s.accentColorOverride.isEmpty() ? QStringLiteral("(scheme default)") : s.accentColorOverride) << "\n";
        return 0;
    }

    if (cmd == QStringLiteral("status")) {
        const ThemeSettings s = Config::load();
        out << "Config file      : " << Config::configFile() << "\n"
            << "Style            : " << s.style << "\n"
            << "Custom palette   : " << (s.customPalette ? "yes" : "no") << "\n"
            << "Color scheme     : " << (s.colorSchemePath.isEmpty() ? QStringLiteral("(kdeglobals/system)") : s.colorSchemePath) << "\n"
            << "Icon theme       : " << (s.iconTheme.isEmpty() ? QStringLiteral("(system)") : s.iconTheme) << "\n"
            << "QuickControls2   : " << s.quickControlsStyle
            << (s.preferPlasmaUnion ? " (prefer org.kde.union)" : "") << "\n"
            << "Texture          : " << Config::textureTypeToString(s.texture.type)
            << " (opacity=" << s.texture.opacity << ", scale=" << s.texture.scale
            << ", radius=" << s.texture.cornerRadius << "px, anchored=" << (s.texture.windowAnchoredTiling ? "on" : "off")
            << ", overrides=" << s.texture.surfaceOverrides.size() << ")\n"
            << "Wayland blur     : menus=" << (s.texture.blurBehindMenus ? "on" : "off")
            << " (" << s.texture.menuOpacity << "), windows=" << (s.texture.blurBehindWindows ? "on" : "off")
            << " (" << s.texture.windowOpacity << ")\n"
            << "Animations       : " << (s.texture.enableAnimations && !s.reducedMotion ? "on" : "off")
            << " (" << s.texture.animationDurationMs << "ms, reducedMotion=" << (s.reducedMotion ? "yes" : "no") << ")\n";
        return 0;
    }

    if (cmd == QStringLiteral("list-schemes")) {
        const auto schemes = KdeColorScheme::discoverSchemes();
        for (const ColorSchemeInfo &info : schemes) {
            out << (info.isDark ? "[dark]  " : "[light] ")
                << (info.isKdeScheme ? "[KDE]   " : "[qt6ct] ")
                << info.name << " -> " << info.filePath << "\n";
        }
        return 0;
    }

    if (cmd == QStringLiteral("set-scheme") && args.size() >= 3) {
        const QString path = Config::resolvePath(args.at(2));
        if (!QFileInfo::exists(path)) {
            err << "Color scheme not found: " << path << "\n";
            return 1;
        }
        ThemeSettings s = Config::load();
        s.customPalette = true;
        s.colorSchemePath = QFileInfo(path).canonicalFilePath();
        if (!Config::save(s)) {
            err << "Failed to save config\n";
            return 1;
        }
        if (s.syncKdeGlobals) {
            KdeColorScheme::syncToKdeGlobals(s);
        }
        out << "Applied color scheme: " << KdeColorScheme::schemeDisplayName(s.colorSchemePath) << "\n";
        return 0;
    }

    if (cmd == QStringLiteral("set-style") && args.size() >= 3) {
        ThemeSettings s = Config::load();
        s.style = args.at(2);
        if (!Config::save(s)) {
            err << "Failed to save config\n";
            return 1;
        }
        if (s.syncKdeGlobals) {
            KdeColorScheme::syncToKdeGlobals(s);
        }
        out << "Set widget style: " << s.style << "\n";
        return 0;
    }

    if (cmd == QStringLiteral("set-texture") && args.size() >= 3) {
        ThemeSettings s = Config::load();
        s.texture.type = Config::textureTypeFromString(args.at(2));
        if (args.size() >= 4) {
            bool ok = false;
            const double op = args.at(3).toDouble(&ok);
            if (ok) {
                s.texture.opacity = qBound(0.0, op, 1.0);
            }
        }
        if (args.size() >= 5) {
            s.texture.customImagePath = Config::resolvePath(args.at(4));
        }
        if (!Config::save(s)) {
            err << "Failed to save config\n";
            return 1;
        }
        out << "Set texture: " << Config::textureTypeToString(s.texture.type)
            << " (opacity=" << s.texture.opacity << ")\n";
        return 0;
    }

    if (cmd == QStringLiteral("set-blur") && args.size() >= 4) {
        ThemeSettings s = Config::load();
        const QString target = args.at(2).toLower();
        const QString toggle = args.at(3).toLower();
        const bool enabled = (toggle == QStringLiteral("on") || toggle == QStringLiteral("true") || toggle == QStringLiteral("1"));

        double opacity = -1.0;
        if (args.size() >= 5) {
            bool ok = false;
            const double parsed = args.at(4).toDouble(&ok);
            if (ok) {
                opacity = qBound(0.50, parsed, 1.0);
            }
        }

        if (target == QStringLiteral("menus")) {
            s.texture.blurBehindMenus = enabled;
            if (opacity >= 0.0) {
                s.texture.menuOpacity = opacity;
            }
        } else if (target == QStringLiteral("windows")) {
            s.texture.blurBehindWindows = enabled;
            if (opacity >= 0.0) {
                s.texture.windowOpacity = opacity;
            }
        } else {
            err << "Invalid blur target (expected 'menus' or 'windows'): " << target << "\n";
            return 1;
        }

        if (!Config::save(s)) {
            err << "Failed to save config\n";
            return 1;
        }
        out << "Updated Wayland blur for " << target << ": " << (enabled ? "on" : "off") << "\n";
        return 0;
    }

    if (cmd == QStringLiteral("generate-scheme")) {
        DynamicPaletteSpec spec;
        QString outPath;
        QString jsonPath;
        bool applyNow = false;

        for (int i = 2; i < args.size(); ++i) {
            const QString &arg = args.at(i);
            auto nextVal = [&]() -> QString {
                return (i + 1 < args.size()) ? args.at(++i) : QString();
            };
            if (arg == QStringLiteral("--name")) {
                spec.name = nextVal();
            } else if (arg == QStringLiteral("--bg")) {
                spec.windowBg = QColor(nextVal());
            } else if (arg == QStringLiteral("--fg")) {
                spec.windowFg = QColor(nextVal());
            } else if (arg == QStringLiteral("--accent")) {
                spec.accent = QColor(nextVal());
            } else if (arg == QStringLiteral("--view")) {
                spec.viewBg = QColor(nextVal());
            } else if (arg == QStringLiteral("--button")) {
                spec.buttonBg = QColor(nextVal());
            } else if (arg == QStringLiteral("--out")) {
                outPath = Config::resolvePath(nextVal());
            } else if (arg == QStringLiteral("--from-json")) {
                jsonPath = Config::resolvePath(nextVal());
            } else if (arg == QStringLiteral("--apply")) {
                applyNow = true;
            }
        }

        if (!jsonPath.isEmpty()) {
            QFile f(jsonPath);
            if (!f.open(QIODevice::ReadOnly)) {
                err << "Cannot open JSON palette file: " << jsonPath << "\n";
                return 1;
            }
            const QJsonObject root = QJsonDocument::fromJson(f.readAll()).object();
            const QJsonObject obj = root.contains(QStringLiteral("colors")) && root.value(QStringLiteral("colors")).isObject()
                                        ? root.value(QStringLiteral("colors")).toObject()
                                        : root;

            auto pickColor = [&](const QStringList &keys) -> QColor {
                for (const QString &k : keys) {
                    const QString v = obj.value(k).toString();
                    if (!v.isEmpty()) {
                        QColor c(v);
                        if (c.isValid()) return c;
                    }
                }
                return QColor();
            };

            if (spec.name == QStringLiteral("CustomDynamic") && root.contains(QStringLiteral("name"))) {
                spec.name = root.value(QStringLiteral("name")).toString();
            }
            if (!spec.windowBg.isValid()) {
                spec.windowBg = pickColor({QStringLiteral("background"), QStringLiteral("surface"), QStringLiteral("mSurface"), QStringLiteral("bg")});
            }
            if (!spec.windowFg.isValid()) {
                spec.windowFg = pickColor({QStringLiteral("foreground"), QStringLiteral("on_surface"), QStringLiteral("mOnSurface"), QStringLiteral("fg")});
            }
            if (!spec.accent.isValid()) {
                spec.accent = pickColor({QStringLiteral("accent"), QStringLiteral("primary"), QStringLiteral("mPrimary")});
            }
            if (!spec.viewBg.isValid()) {
                spec.viewBg = pickColor({QStringLiteral("surface_container_low"), QStringLiteral("mSurfaceVariant"), QStringLiteral("view")});
            }
            if (!spec.buttonBg.isValid()) {
                spec.buttonBg = pickColor({QStringLiteral("surface_container_high"), QStringLiteral("button")});
            }
        }

        if (!spec.windowBg.isValid() || !spec.windowFg.isValid() || !spec.accent.isValid()) {
            err << "Missing required colors (--bg, --fg, --accent or --from-json).\n";
            return 1;
        }

        if (outPath.isEmpty()) {
            const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
                                + QStringLiteral("/color-schemes");
            QDir().mkpath(dir);
            QString safeName = spec.name;
            safeName.remove(QLatin1Char(' '));
            outPath = dir + QLatin1Char('/') + safeName + QStringLiteral(".colors");
        }

        if (!KdeColorScheme::generateSchemeFile(spec, outPath)) {
            err << "Failed to write KDE color scheme to: " << outPath << "\n";
            return 1;
        }
        out << "Generated KDE color scheme: " << outPath << "\n";

        if (applyNow) {
            ThemeSettings s = Config::load();
            s.customPalette = true;
            s.colorSchemePath = QFileInfo(outPath).canonicalFilePath();
            if (!Config::save(s)) {
                err << "Generated scheme, but failed to save config.\n";
                return 1;
            }
            if (s.syncKdeGlobals) {
                KdeColorScheme::syncToKdeGlobals(s);
            }
            out << "Applied generated scheme: " << spec.name << "\n";
        }
        return 0;
    }

    if (cmd == QStringLiteral("sync-fontconfig")) {
        ThemeSettings s = Config::load();
        const bool force = args.contains(QStringLiteral("--force"));
        if (!s.syncFontconfig && !force) {
            out << "Fontconfig sync is disabled. Enable sync_fontconfig=true or pass --force.\n";
            return 0;
        }
        const bool ok = Config::syncFontconfig(s, force, true);
        out << (ok ? (QStringLiteral("Wrote ") + Config::fontconfigFile() + QStringLiteral(" and triggered fc-cache -f\n"))
                   : (QStringLiteral("Failed to write ") + Config::fontconfigFile() + QStringLiteral("\n")));
        return ok ? 0 : 1;
    }

    if (cmd == QStringLiteral("sync-gtk")) {
        ThemeSettings s = Config::load();
        const bool force = args.contains(QStringLiteral("--force"));
        if (!s.gtk.syncWithKute && !force) {
            out << "GTK sync is disabled (opt-in). Enable [Gtk] sync_with_kute=true or pass --force.\n";
            return 0;
        }
        QPalette pal;
        if (!s.colorSchemePath.isEmpty()) {
            if (const auto loaded = KdeColorScheme::loadPalette(s.colorSchemePath)) {
                pal = *loaded;
            }
        }
        const bool isDark = pal.color(QPalette::Window).lightnessF() < 0.5;
        GtkSettings gtk = s.gtk;
        if (gtk.iconTheme.isEmpty()) {
            gtk.iconTheme = s.iconTheme;
        }
        if (gtk.syncWithKute) {
            gtk.preferDark = isDark;
            gtk.fontName = GtkSettingsManager::fontToGtkName(s.generalFont);
        }
        const bool ok = GtkSettingsManager::applyAll(gtk, pal, isDark, s.texture.cornerRadius, s.texture.selectionOpacity, true);
        out << (ok ? "Synced GTK 2/3/4 settings & kute-colors.css\n" : "Failed to sync GTK settings\n");
        return ok ? 0 : 1;
    }

    if (cmd == QStringLiteral("sync-kde")) {
        ThemeSettings s = Config::load();
        s.syncKdeGlobals = true;
        if (KdeColorScheme::syncToKdeGlobals(s)) {
            out << "Synced settings to " << Config::kdeGlobalsFile() << "\n";
            return 0;
        }
        err << "Failed to sync kdeglobals\n";
        return 1;
    }

    printUsage(err);
    return 1;
}
