#pragma once

#include "gtksettings.h"

#include <QColor>
#include <QFont>
#include <QMap>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QtGlobal>
#include <optional>

#if defined(KUTE_COMMON_BUILD)
#define KUTE_EXPORT Q_DECL_EXPORT
#else
#define KUTE_EXPORT Q_DECL_IMPORT
#endif

namespace Kute {

enum class TextureType : int {
    None = 0,
    PaperGrain = 1,
    BrushedMetal = 2,
    LinenWeave = 3,
    MicroDot = 4,
    FrostedGlass = 5,
    CustomImage = 6
};

enum class TextureTiling : int {
    Tile = 0,
    Stretch = 1,
    NineSlice = 2
};

enum class TextureBlend : int {
    SourceOver = 0,
    Overlay = 1,
    SoftLight = 2,
    Multiply = 3
};

enum TextureSurfaceFlag : unsigned int {
    SurfaceNone     = 0x00,
    SurfaceWindow   = 0x01,
    SurfaceControls = 0x02,
    SurfaceMenus    = 0x04,
    SurfaceToolbars = 0x08,
    SurfaceInputs   = 0x10,
    SurfaceAll      = 0x1F
};

enum class ColorSchemePreference : int {
    AutoFromPalette = 0,
    FollowPortal = 1,
    ForceDark = 2,
    ForceLight = 3
};

enum class DisplayDensity : int {
    Compact = 0,
    Default = 1,
    Comfortable = 2
};

enum class TabBarStyle : int {
    Card = 0,
    Underline = 1,
    Pill = 2,
    Segmented = 3
};

enum class GradientFillMode : int {
    None = 0,
    Vertical = 1,
    Horizontal = 2,
    Diagonal = 3,
    Radial = 4
};

enum class SeasonalEffect : int {
    None = 0,
    WinterFrost = 1
};

// Material profile for either the global default or a specific surface override
struct TextureProfile {
    TextureType type = TextureType::PaperGrain;
    QString customImagePath;
    TextureTiling tiling = TextureTiling::Tile;
    TextureBlend blend = TextureBlend::SoftLight;
    qreal opacity = 0.08;
    qreal scale = 1.0;
};

struct TextureSettings {
    // Global default texture profile (0.4.0 Swiss Flat: flat monochrome surfaces by default; textures opt-in)
    TextureType type = TextureType::None;
    QString customImagePath;
    TextureTiling tiling = TextureTiling::Tile;
    TextureBlend blend = TextureBlend::SoftLight;
    qreal opacity = 0.08;
    qreal scale = 1.0;

    // Optional per-surface material overrides (keyed by TextureSurfaceFlag)
    QMap<unsigned int, TextureProfile> surfaceOverrides;

    unsigned int surfaceMask = SurfaceWindow | SurfaceControls | SurfaceMenus | SurfaceToolbars;
    int cornerRadius = 4;                                 // HIG v1.2 radius.sm = 4 px (0 = sharp .. 14 = rounded)
    int scrollbarRadius = 4;                              // HIG v1.2 12 px track / 8 px thumb
    qreal borderContrast = 1.15;                          // HIG v1.2 >= 3.0:1 WCAG border.crisp
    qreal sheenStrength = 0.04;                           // HIG v1.2 lightly sculpted 3-5% micro-gradient + top glint
    qreal surfaceTintStrength = 0.0;                      // 0.0 clean single-plane neutral canvas
    bool wellInnerShadows = true;                         // HIG v1.2 Tier 0 recessed input wells
    bool pointerGlow = true;                              // Pointer-following tile illumination (zero idle CPU)
    GradientFillMode gradientMode = GradientFillMode::None;
    qreal gradientStrength = 0.0;
    SeasonalEffect seasonalEffect = SeasonalEffect::None; // Opt-in zero-idle-cost edge frost & snow cap
    qreal seasonalIntensity = 0.70;                       // 0.20..1.20 seasonal frost strength multiplier
    bool seasonalSnowCap = true;                          // Wavy snow drift rim along top edges
    bool seasonalCornerFrost = true;                      // Corner frost glow & crystal rosettes
    bool flatToolbars = true;
    bool slimScrollBars = true;
    bool windowAnchoredTiling = true; // Seamless tiling across child widgets

    // Compositor blur & translucency (Wayland ext-background-effect-v1 / kde-blur)
    // Off by default per Kute Laptop HIG (docs/HIG.md): opaque, softly lit surfaces protect
    // legibility and zero compositor blur overhead; opt in via presets or settings.
    bool blurBehindMenus = false;
    bool blurBehindWindows = false;
    qreal menuOpacity = 1.0;
    qreal windowOpacity = 1.0;
    qreal selectionOpacity = 0.80; // 0.25..1.00 translucent item/row/menu selection fill

    // Micro-animations (automatically disabled if reducedMotion or AnimationDurationFactor == 0)
    bool enableAnimations = true;
    int animationDurationMs = 100; // HIG v1.2 two-phase: 60 ms press / 100 ms release / 80 ms hover

    TextureProfile profileForSurface(TextureSurfaceFlag flag) const
    {
        const auto it = surfaceOverrides.constFind(static_cast<unsigned int>(flag));
        if (it != surfaceOverrides.constEnd()) {
            return *it;
        }
        TextureProfile p;
        p.type = type;
        p.customImagePath = customImagePath;
        p.tiling = tiling;
        p.blend = blend;
        p.opacity = opacity;
        p.scale = scale;
        return p;
    }
};

struct ThemeSettings {
    static constexpr int kCurrentConfigVersion = 5;
    int configVersion = kCurrentConfigVersion;

    // Appearance
    QString style = QStringLiteral("Kute");
    bool customPalette = false;
    QString colorSchemePath;
    QString iconTheme;
    QString iconFallbackTheme = QStringLiteral("breeze");
    QString standardDialogs = QStringLiteral("xdgdesktopportal");
    QString quickControlsStyle = QStringLiteral("auto"); // "auto" prefers org.kde.desktop or org.kde.union
    bool preferPlasmaUnion = false;                      // Plasma 6.7+ Union engine for QML
    bool syncKdeGlobals = true;
    ColorSchemePreference colorSchemePreference = ColorSchemePreference::AutoFromPalette;
    QString accentColorOverride;                         // Optional #RRGGBB override on top of active scheme

    // Fonts
    bool overrideFonts = true;
    QString generalFont;
    QString fixedFont;
    QString serifFont;
    QString menuFont;
    QString smallFont;
    QString toolbarFont;
    QString titleBarFont;

    // Fontconfig / Rendering
    bool fontAntialiasing = true;
    QString fontHinting;         // "", "hintnone", "hintslight", "hintmedium", "hintfull"
    QString fontSubpixelRgb;     // "", "none", "rgb", "bgr", "vrgb", "vbgr"
    int fontDpi = 0;                  // 0 = system/screen default, else 72-240
    bool fontLiftRegularToMedium = false; // Lift Regular (400) -> Medium (500) on general font (1.25x fractional scaling)
    bool syncFontconfig = false;      // Replace ~/.config/fontconfig/fonts.conf

    // Cursor
    QString cursorTheme;
    int cursorSize = 24;

    // Interface & Accessibility
    int doubleClickInterval = 400;
    int cursorFlashTime = 1000;
    int wheelScrollLines = 3;
    int toolButtonStyle = 4; // Qt::ToolButtonFollowStyle
    int buttonBoxLayout = 3; // QDialogButtonBox::KdeLayout
    int keyboardScheme = 3;  // QPlatformTheme::KdeKeyboardScheme
    bool menusHaveIcons = true;
    bool dialogButtonsHaveIcons = true;
    bool showShortcutsInContextMenus = true;
    bool hoverEffect = true;
    bool preventUnfocusedWheelScroll = true;
    DisplayDensity displayDensity = DisplayDensity::Default; // HIG v1.2 Spacious 36 px controls / 40 px rows
    TabBarStyle tabBarStyle = TabBarStyle::Underline;
    bool reducedMotion = false;
    bool highContrast = false;
    QStringList styleSheets;
    QStringList ignoredApplications;

    // Kute texture, blur & animation parameters
    TextureSettings texture;
    GtkSettings gtk;
};

class KUTE_EXPORT StyleInstance {
public:
    virtual ~StyleInstance() = default;
    virtual void reloadSettings() = 0;
};

class KUTE_EXPORT Config {
public:
    static QString configDir();
    static QString configFile();
    static QString kdeGlobalsFile();
    static QString fontconfigFile();
    static QString generateFontconfigXml(const ThemeSettings &settings);
    static bool syncFontconfig(const ThemeSettings &settings, bool force = false, bool refreshCache = true);
    static QString resolvePath(const QString &path);

    static QStringList colorSchemeSearchPaths();
    static QStringList textureSearchPaths();
    static QStringList iconThemeSearchPaths();
    static QStringList discoverIconThemes();
    static QStringList discoverCursorThemes();

    static ThemeSettings load();
    static ThemeSettings loadForApplication(const QString &appName);
    static bool save(const ThemeSettings &settings);

    static QString textureTypeToString(TextureType type);
    static TextureType textureTypeFromString(const QString &name);
    static QString textureBlendToString(TextureBlend blend);
    static TextureBlend textureBlendFromString(const QString &name);
    static QString textureTilingToString(TextureTiling tiling);
    static TextureTiling textureTilingFromString(const QString &name);
    static QString gradientModeToString(GradientFillMode mode);
    static GradientFillMode gradientModeFromString(const QString &name);
    static QString seasonalEffectToString(SeasonalEffect effect);
    static SeasonalEffect seasonalEffectFromString(const QString &name);
    static QString surfaceFlagToKey(TextureSurfaceFlag flag);

    static void registerStyleInstance(StyleInstance *instance);
    static void unregisterStyleInstance(StyleInstance *instance);
    static void reloadStyleInstances();

private:
    static QSet<StyleInstance *> s_styleInstances;
};

} // namespace Kute
