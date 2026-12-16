#pragma once

#include "kuteconfig.h"

#include <QColor>
#include <QPalette>
#include <QString>
#include <QVector>
#include <optional>

namespace Kute {

struct ColorSchemeInfo {
    QString name;
    QString filePath;
    bool isKdeScheme = false;
    bool isDark = false;
    QColor previewWindow;
    QColor previewAccent;
};

struct KdeDecorationColors {
    QColor hover;
    QColor focus;
    QColor positive;
    QColor neutral;
    QColor negative;
    qreal frameContrast = 0.20;          // KDE [KDE] frameContrast (default 0.20)
    qreal animationDurationFactor = 1.0; // KDE [KDE] AnimationDurationFactor (0 = reduced motion)
};

struct DynamicPaletteSpec {
    QString name = QStringLiteral("CustomDynamic");
    QColor windowBg;
    QColor windowFg;
    QColor accent;
    QColor viewBg;   // Optional; derived from windowBg if invalid
    QColor buttonBg; // Optional; derived from windowBg if invalid
};

class KUTE_EXPORT KdeColorScheme {
public:
    static bool isKdeColorSchemeFile(const QString &filePath);
    static QString schemeDisplayName(const QString &filePath);

    // Loads either a KDE .colors / kdeglobals file (including ColorEffects:Inactive/Disabled
    // and frameContrast) or a qt6ct .conf file into a QPalette
    static std::optional<QPalette> loadPalette(const QString &filePath,
                                               KdeDecorationColors *outDecorations = nullptr);

    // Loads palette directly from ~/.config/kdeglobals if present
    static std::optional<QPalette> loadFromKdeGlobals(KdeDecorationColors *outDecorations = nullptr);

    // Reads KDE [KDE] AnimationDurationFactor from ~/.config/kdeglobals (0.0 => ReducedMotion)
    static qreal kdeAnimationDurationFactor();

    // Reads KDE [KDE] SingleClick from ~/.config/kdeglobals (Plasma 6 default: false)
    static bool kdeSingleClick();

    // Discovers all available KDE .colors and qt6ct .conf schemes across XDG paths
    static QVector<ColorSchemeInfo> discoverSchemes();

    // Generates a full KDE .colors file from minimal dynamic tokens (Noctalia/Matugen/CLI friendly)
    static bool generateSchemeFile(const DynamicPaletteSpec &spec, const QString &outFilePath);

    // Syncs active style, full KDE color groups, icon theme, and fonts to ~/.config/kdeglobals
    // and broadcasts D-Bus live-reload signals to running KDE/Kirigami apps
    static bool syncToKdeGlobals(const ThemeSettings &settings);

    // Broadcasts /KGlobalSettings notifyChange(0,0) and /KIconLoader iconChanged(0) on session D-Bus
    static void notifyKdeAppsChanged();

    // Determines if a palette is dark based on relative luminance of Window vs WindowText
    static bool isDarkPalette(const QPalette &palette);
};

} // namespace Kute
