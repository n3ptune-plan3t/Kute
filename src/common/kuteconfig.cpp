#include "kuteconfig.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QSaveFile>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>

namespace Kute {

QSet<StyleInstance *> Config::s_styleInstances;

QString Config::configDir()
{
    const QString envDir = qEnvironmentVariable("KUTE_CONFIG_DIR");
    if (!envDir.isEmpty()) {
        return envDir;
    }
    return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation)
           + QStringLiteral("/kute");
}

QString Config::configFile()
{
    return configDir() + QStringLiteral("/kute.conf");
}

QString Config::kdeGlobalsFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation)
           + QStringLiteral("/kdeglobals");
}

QString Config::resolvePath(const QString &path)
{
    if (path.isEmpty()) {
        return path;
    }
    QString out = path;
    if (out.startsWith(QLatin1Char('~'))) {
        out.replace(0, 1, QStandardPaths::writableLocation(QStandardPaths::HomeLocation));
    }
    if (out.contains(QLatin1Char('$'))) {
        static const QRegularExpression envRe(QStringLiteral(R"(\$(?:\{([A-Za-z_][A-Za-z0-9_]*)\}|([A-Za-z_][A-Za-z0-9_]*)))"));
        auto it = envRe.globalMatch(out);
        while (it.hasNext()) {
            const auto match = it.next();
            const QString varName = !match.captured(1).isEmpty() ? match.captured(1) : match.captured(2);
            const QString val = qEnvironmentVariable(varName.toUtf8().constData());
            if (!val.isEmpty()) {
                out.replace(match.captured(0), val);
            }
        }
    }
    return out;
}

QStringList Config::colorSchemeSearchPaths()
{
    QStringList paths;
    paths << (configDir() + QStringLiteral("/colors"));
    for (const QString &base : QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation)) {
        paths << (base + QStringLiteral("/color-schemes"));
        paths << (base + QStringLiteral("/kute/colors"));
        paths << (base + QStringLiteral("/qt6ct/colors"));
    }
    paths << QStringLiteral(KUTE_DATADIR "/colors");
    paths.removeDuplicates();
    return paths;
}

QStringList Config::textureSearchPaths()
{
    QStringList paths;
    paths << (configDir() + QStringLiteral("/textures"));
    for (const QString &base : QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation)) {
        paths << (base + QStringLiteral("/kute/textures"));
    }
    paths << QStringLiteral(KUTE_DATADIR "/textures");
    paths.removeDuplicates();
    return paths;
}

QStringList Config::iconThemeSearchPaths()
{
    QStringList paths;
    const QString home = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    paths << (home + QStringLiteral("/.icons"));
    for (const QString &base : QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation)) {
        paths << (base + QStringLiteral("/icons"));
    }
    paths << QStringLiteral("/usr/share/pixmaps");
    paths.removeDuplicates();

    QStringList existing;
    for (const QString &p : paths) {
        if (QDir(p).exists()) {
            existing << p;
        }
    }
    return existing;
}

QString Config::textureTypeToString(TextureType type)
{
    switch (type) {
    case TextureType::None:         return QStringLiteral("none");
    case TextureType::PaperGrain:   return QStringLiteral("paper_grain");
    case TextureType::BrushedMetal: return QStringLiteral("brushed_metal");
    case TextureType::LinenWeave:   return QStringLiteral("linen_weave");
    case TextureType::MicroDot:     return QStringLiteral("micro_dot");
    case TextureType::FrostedGlass: return QStringLiteral("frosted_glass");
    case TextureType::CustomImage:  return QStringLiteral("custom_image");
    }
    return QStringLiteral("none");
}

TextureType Config::textureTypeFromString(const QString &name)
{
    const QString n = name.trimmed().toLower();
    if (n == QStringLiteral("paper_grain") || n == QStringLiteral("paper"))
        return TextureType::PaperGrain;
    if (n == QStringLiteral("brushed_metal") || n == QStringLiteral("brushed"))
        return TextureType::BrushedMetal;
    if (n == QStringLiteral("linen_weave") || n == QStringLiteral("linen"))
        return TextureType::LinenWeave;
    if (n == QStringLiteral("micro_dot") || n == QStringLiteral("dots"))
        return TextureType::MicroDot;
    if (n == QStringLiteral("frosted_glass") || n == QStringLiteral("frosted"))
        return TextureType::FrostedGlass;
    if (n == QStringLiteral("custom_image") || n == QStringLiteral("custom"))
        return TextureType::CustomImage;
    return TextureType::None;
}

QString Config::textureBlendToString(TextureBlend blend)
{
    switch (blend) {
    case TextureBlend::SourceOver: return QStringLiteral("source_over");
    case TextureBlend::Overlay:    return QStringLiteral("overlay");
    case TextureBlend::SoftLight:  return QStringLiteral("soft_light");
    case TextureBlend::Multiply:   return QStringLiteral("multiply");
    }
    return QStringLiteral("soft_light");
}

TextureBlend Config::textureBlendFromString(const QString &name)
{
    const QString n = name.trimmed().toLower();
    if (n == QStringLiteral("source_over") || n == QStringLiteral("normal"))
        return TextureBlend::SourceOver;
    if (n == QStringLiteral("overlay"))
        return TextureBlend::Overlay;
    if (n == QStringLiteral("multiply"))
        return TextureBlend::Multiply;
    return TextureBlend::SoftLight;
}

QString Config::textureTilingToString(TextureTiling tiling)
{
    switch (tiling) {
    case TextureTiling::Tile:      return QStringLiteral("tile");
    case TextureTiling::Stretch:   return QStringLiteral("stretch");
    case TextureTiling::NineSlice: return QStringLiteral("nine_slice");
    }
    return QStringLiteral("tile");
}

TextureTiling Config::textureTilingFromString(const QString &name)
{
    const QString n = name.trimmed().toLower();
    if (n == QStringLiteral("stretch"))
        return TextureTiling::Stretch;
    if (n == QStringLiteral("nine_slice") || n == QStringLiteral("9slice"))
        return TextureTiling::NineSlice;
    return TextureTiling::Tile;
}

QString Config::gradientModeToString(GradientFillMode mode)
{
    switch (mode) {
    case GradientFillMode::None:       return QStringLiteral("none");
    case GradientFillMode::Vertical:   return QStringLiteral("vertical");
    case GradientFillMode::Horizontal: return QStringLiteral("horizontal");
    case GradientFillMode::Diagonal:   return QStringLiteral("diagonal");
    case GradientFillMode::Radial:     return QStringLiteral("radial");
    }
    return QStringLiteral("vertical");
}

GradientFillMode Config::gradientModeFromString(const QString &name)
{
    const QString n = name.trimmed().toLower();
    if (n == QStringLiteral("none") || n == QStringLiteral("flat") || n == QStringLiteral("off")) {
        return GradientFillMode::None;
    }
    if (n == QStringLiteral("horizontal")) {
        return GradientFillMode::Horizontal;
    }
    if (n == QStringLiteral("diagonal")) {
        return GradientFillMode::Diagonal;
    }
    if (n == QStringLiteral("radial")) {
        return GradientFillMode::Radial;
    }
    return GradientFillMode::Vertical;
}

QString Config::seasonalEffectToString(SeasonalEffect effect)
{
    switch (effect) {
    case SeasonalEffect::None:        return QStringLiteral("none");
    case SeasonalEffect::WinterFrost: return QStringLiteral("winter_frost");
    }
    return QStringLiteral("none");
}

SeasonalEffect Config::seasonalEffectFromString(const QString &name)
{
    const QString n = name.trimmed().toLower();
    if (n == QStringLiteral("winter_frost") || n == QStringLiteral("frost") || n == QStringLiteral("winter")) {
        return SeasonalEffect::WinterFrost;
    }
    return SeasonalEffect::None;
}

QString Config::surfaceFlagToKey(TextureSurfaceFlag flag)
{
    switch (flag) {
    case SurfaceWindow:   return QStringLiteral("Window");
    case SurfaceControls: return QStringLiteral("Controls");
    case SurfaceMenus:    return QStringLiteral("Menus");
    case SurfaceToolbars: return QStringLiteral("Toolbars");
    case SurfaceInputs:   return QStringLiteral("Inputs");
    default:              return QStringLiteral("Default");
    }
}

ThemeSettings Config::load()
{
    ThemeSettings s;
    const QString cfgPath = configFile();
    const bool cfgExists = QFileInfo::exists(cfgPath);
    QSettings ini(cfgPath, QSettings::IniFormat);

    ini.beginGroup(QStringLiteral("General"));
    const int loadedVersion = ini.value(QStringLiteral("config_version"), 0).toInt();
    ini.endGroup();
    s.configVersion = loadedVersion;

    ini.beginGroup(QStringLiteral("Appearance"));
    s.style = ini.value(QStringLiteral("style"), s.style).toString();
    s.customPalette = ini.value(QStringLiteral("custom_palette"), s.customPalette).toBool();
    s.colorSchemePath = resolvePath(ini.value(QStringLiteral("color_scheme_path"), s.colorSchemePath).toString());
    s.iconTheme = ini.value(QStringLiteral("icon_theme"), s.iconTheme).toString();
    s.iconFallbackTheme = ini.value(QStringLiteral("icon_fallback_theme"), s.iconFallbackTheme).toString();
    s.standardDialogs = ini.value(QStringLiteral("standard_dialogs"), s.standardDialogs).toString();
    s.quickControlsStyle = ini.value(QStringLiteral("quick_controls_style"), s.quickControlsStyle).toString();
    s.preferPlasmaUnion = ini.value(QStringLiteral("prefer_plasma_union"), s.preferPlasmaUnion).toBool();
    s.syncKdeGlobals = ini.value(QStringLiteral("sync_kdeglobals"), s.syncKdeGlobals).toBool();
    s.colorSchemePreference = static_cast<ColorSchemePreference>(
        ini.value(QStringLiteral("color_scheme_preference"), static_cast<int>(s.colorSchemePreference)).toInt());
    s.accentColorOverride = ini.value(QStringLiteral("accent_color_override"), s.accentColorOverride).toString().trimmed();
    ini.endGroup();

    ini.beginGroup(QStringLiteral("Fonts"));
    s.overrideFonts = ini.value(QStringLiteral("override_fonts"), s.overrideFonts).toBool();
    s.generalFont = ini.value(QStringLiteral("general")).toString();
    s.fixedFont = ini.value(QStringLiteral("fixed")).toString();
    s.serifFont = ini.value(QStringLiteral("serif")).toString();
    s.menuFont = ini.value(QStringLiteral("menu")).toString();
    s.smallFont = ini.value(QStringLiteral("small")).toString();
    s.toolbarFont = ini.value(QStringLiteral("toolbar")).toString();
    s.titleBarFont = ini.value(QStringLiteral("titlebar")).toString();
    s.fontAntialiasing = ini.value(QStringLiteral("antialiasing"), s.fontAntialiasing).toBool();
    s.fontHinting = ini.value(QStringLiteral("hinting"), s.fontHinting).toString().trimmed().toLower();
    s.fontSubpixelRgb = ini.value(QStringLiteral("subpixel_rgb"), s.fontSubpixelRgb).toString().trimmed().toLower();
    const int loadedDpi = ini.value(QStringLiteral("dpi"), s.fontDpi).toInt();
    s.fontDpi = (loadedDpi <= 0) ? 0 : qBound(72, loadedDpi, 240);
    s.fontLiftRegularToMedium = ini.value(QStringLiteral("lift_regular_to_medium"), s.fontLiftRegularToMedium).toBool();
    s.syncFontconfig = ini.value(QStringLiteral("sync_fontconfig"), s.syncFontconfig).toBool();
    ini.endGroup();

    ini.beginGroup(QStringLiteral("Cursor"));
    s.cursorTheme = ini.value(QStringLiteral("theme")).toString();
    s.cursorSize = ini.value(QStringLiteral("size"), s.cursorSize).toInt();
    ini.endGroup();

    ini.beginGroup(QStringLiteral("Interface"));
    s.doubleClickInterval = ini.value(QStringLiteral("double_click_interval"), s.doubleClickInterval).toInt();
    s.cursorFlashTime = ini.value(QStringLiteral("cursor_flash_time"), s.cursorFlashTime).toInt();
    s.wheelScrollLines = ini.value(QStringLiteral("wheel_scroll_lines"), s.wheelScrollLines).toInt();
    s.toolButtonStyle = ini.value(QStringLiteral("toolbutton_style"), s.toolButtonStyle).toInt();
    s.buttonBoxLayout = ini.value(QStringLiteral("buttonbox_layout"), s.buttonBoxLayout).toInt();
    s.keyboardScheme = ini.value(QStringLiteral("keyboard_scheme"), s.keyboardScheme).toInt();
    s.menusHaveIcons = ini.value(QStringLiteral("menus_have_icons"), s.menusHaveIcons).toBool();
    s.dialogButtonsHaveIcons = ini.value(QStringLiteral("dialog_buttons_have_icons"), s.dialogButtonsHaveIcons).toBool();
    s.showShortcutsInContextMenus = ini.value(QStringLiteral("show_shortcuts_in_context_menus"), s.showShortcutsInContextMenus).toBool();
    s.hoverEffect = ini.value(QStringLiteral("hover_effect"), s.hoverEffect).toBool();
    s.preventUnfocusedWheelScroll = ini.value(QStringLiteral("prevent_unfocused_wheel_scroll"), s.preventUnfocusedWheelScroll).toBool();
    s.displayDensity = static_cast<DisplayDensity>(ini.value(QStringLiteral("display_density"), static_cast<int>(s.displayDensity)).toInt());
    s.tabBarStyle = static_cast<TabBarStyle>(ini.value(QStringLiteral("tab_bar_style"), static_cast<int>(s.tabBarStyle)).toInt());
    s.reducedMotion = ini.value(QStringLiteral("reduced_motion"), s.reducedMotion).toBool();
    s.highContrast = ini.value(QStringLiteral("high_contrast"), s.highContrast).toBool();
    s.styleSheets = ini.value(QStringLiteral("stylesheets")).toStringList();
    ini.endGroup();

    ini.beginGroup(QStringLiteral("Troubleshooting"));
    s.ignoredApplications = ini.value(QStringLiteral("ignored_applications")).toStringList();
    ini.endGroup();

    ini.beginGroup(QStringLiteral("Texture"));
    s.texture.type = textureTypeFromString(
        ini.value(QStringLiteral("type"), textureTypeToString(s.texture.type)).toString());
    s.texture.customImagePath = resolvePath(ini.value(QStringLiteral("custom_image_path")).toString());
    s.texture.tiling = textureTilingFromString(
        ini.value(QStringLiteral("tiling"), textureTilingToString(s.texture.tiling)).toString());
    s.texture.blend = textureBlendFromString(
        ini.value(QStringLiteral("blend"), textureBlendToString(s.texture.blend)).toString());
    s.texture.opacity = qBound(0.0, ini.value(QStringLiteral("opacity"), s.texture.opacity).toDouble(), 1.0);
    s.texture.scale = qBound(0.25, ini.value(QStringLiteral("scale"), s.texture.scale).toDouble(), 4.0);
    s.texture.surfaceMask = ini.value(QStringLiteral("surface_mask"), s.texture.surfaceMask).toUInt();
    s.texture.cornerRadius = qBound(0, ini.value(QStringLiteral("corner_radius"), s.texture.cornerRadius).toInt(), 16);
    s.texture.scrollbarRadius = qBound(0, ini.value(QStringLiteral("scrollbar_radius"), s.texture.scrollbarRadius).toInt(), 16);
    s.texture.borderContrast = qBound(0.3, ini.value(QStringLiteral("border_contrast"), s.texture.borderContrast).toDouble(), 2.0);
    s.texture.sheenStrength = qBound(0.0, ini.value(QStringLiteral("sheen_strength"), s.texture.sheenStrength).toDouble(), 0.35);
    s.texture.surfaceTintStrength = qBound(0.0, ini.value(QStringLiteral("surface_tint_strength"), s.texture.surfaceTintStrength).toDouble(), 0.12);
    s.texture.wellInnerShadows = ini.value(QStringLiteral("well_inner_shadows"), s.texture.wellInnerShadows).toBool();
    s.texture.pointerGlow = ini.value(QStringLiteral("pointer_glow"), s.texture.pointerGlow).toBool();
    s.texture.gradientMode = gradientModeFromString(
        ini.value(QStringLiteral("gradient_mode"), gradientModeToString(s.texture.gradientMode)).toString());
    s.texture.gradientStrength = qBound(0.0, ini.value(QStringLiteral("gradient_strength"), s.texture.gradientStrength).toDouble(), 0.30);
    s.texture.seasonalEffect = seasonalEffectFromString(
        ini.value(QStringLiteral("seasonal_effect"), seasonalEffectToString(s.texture.seasonalEffect)).toString());
    s.texture.seasonalIntensity = qBound(0.20, ini.value(QStringLiteral("seasonal_intensity"), s.texture.seasonalIntensity).toDouble(), 1.20);
    s.texture.seasonalSnowCap = ini.value(QStringLiteral("seasonal_snow_cap"), s.texture.seasonalSnowCap).toBool();
    s.texture.seasonalCornerFrost = ini.value(QStringLiteral("seasonal_corner_frost"), s.texture.seasonalCornerFrost).toBool();
    s.texture.flatToolbars = ini.value(QStringLiteral("flat_toolbars"), s.texture.flatToolbars).toBool();
    s.texture.slimScrollBars = ini.value(QStringLiteral("slim_scrollbars"), s.texture.slimScrollBars).toBool();
    s.texture.windowAnchoredTiling = ini.value(QStringLiteral("window_anchored_tiling"), s.texture.windowAnchoredTiling).toBool();
    s.texture.blurBehindMenus = ini.value(QStringLiteral("blur_behind_menus"), s.texture.blurBehindMenus).toBool();
    s.texture.blurBehindWindows = ini.value(QStringLiteral("blur_behind_windows"), s.texture.blurBehindWindows).toBool();
    s.texture.menuOpacity = qBound(0.45, ini.value(QStringLiteral("menu_opacity"), s.texture.menuOpacity).toDouble(), 1.0);
    s.texture.windowOpacity = qBound(0.60, ini.value(QStringLiteral("window_opacity"), s.texture.windowOpacity).toDouble(), 1.0);
    s.texture.selectionOpacity = qBound(0.25, ini.value(QStringLiteral("selection_opacity"), s.texture.selectionOpacity).toDouble(), 1.0);
    s.texture.enableAnimations = ini.value(QStringLiteral("enable_animations"), s.texture.enableAnimations).toBool();
    s.texture.animationDurationMs = qBound(0, ini.value(QStringLiteral("animation_duration_ms"), s.texture.animationDurationMs).toInt(), 400);
    ini.endGroup();

    // Load optional per-surface material overrides: [TextureSurface:<Role>]
    const TextureSurfaceFlag roles[] = {SurfaceWindow, SurfaceControls, SurfaceMenus, SurfaceToolbars, SurfaceInputs};
    for (TextureSurfaceFlag role : roles) {
        const QString group = QStringLiteral("TextureSurface_") + surfaceFlagToKey(role);
        if (ini.childGroups().contains(group)) {
            ini.beginGroup(group);
            TextureProfile prof = s.texture.profileForSurface(role);
            if (ini.contains(QStringLiteral("type"))) {
                prof.type = textureTypeFromString(ini.value(QStringLiteral("type")).toString());
            }
            if (ini.contains(QStringLiteral("custom_image_path"))) {
                prof.customImagePath = resolvePath(ini.value(QStringLiteral("custom_image_path")).toString());
            }
            if (ini.contains(QStringLiteral("tiling"))) {
                prof.tiling = textureTilingFromString(ini.value(QStringLiteral("tiling")).toString());
            }
            if (ini.contains(QStringLiteral("blend"))) {
                prof.blend = textureBlendFromString(ini.value(QStringLiteral("blend")).toString());
            }
            if (ini.contains(QStringLiteral("opacity"))) {
                prof.opacity = qBound(0.0, ini.value(QStringLiteral("opacity")).toDouble(), 1.0);
            }
            if (ini.contains(QStringLiteral("scale"))) {
                prof.scale = qBound(0.25, ini.value(QStringLiteral("scale")).toDouble(), 4.0);
            }
            s.texture.surfaceOverrides.insert(static_cast<unsigned int>(role), prof);
            ini.endGroup();
        }
    }

    ini.beginGroup(QStringLiteral("Gtk"));
    s.gtk.syncWithKute = ini.value(QStringLiteral("sync_with_kute"), s.gtk.syncWithKute).toBool();
    s.gtk.gtkTheme = ini.value(QStringLiteral("gtk_theme"), s.gtk.gtkTheme).toString();
    s.gtk.iconTheme = ini.value(QStringLiteral("icon_theme"), s.gtk.iconTheme).toString();
    s.gtk.cursorTheme = ini.value(QStringLiteral("cursor_theme"), s.gtk.cursorTheme).toString();
    s.gtk.cursorSize = qBound(12, ini.value(QStringLiteral("cursor_size"), s.gtk.cursorSize).toInt(), 96);
    s.gtk.fontName = ini.value(QStringLiteral("font_name"), s.gtk.fontName).toString();
    s.gtk.preferDark = ini.value(QStringLiteral("prefer_dark"), s.gtk.preferDark).toBool();
    s.gtk.fontHinting = ini.value(QStringLiteral("font_hinting"), s.gtk.fontHinting).toString();
    s.gtk.fontAntialiasing = ini.value(QStringLiteral("font_antialiasing"), s.gtk.fontAntialiasing).toString();
    s.gtk.fontRgbaOrder = ini.value(QStringLiteral("font_rgba_order"), s.gtk.fontRgbaOrder).toString();
    s.gtk.textScalingFactor = qBound(0.5, ini.value(QStringLiteral("text_scaling_factor"), s.gtk.textScalingFactor).toDouble(), 3.0);
    s.gtk.enableEventSounds = ini.value(QStringLiteral("enable_event_sounds"), s.gtk.enableEventSounds).toBool();
    ini.endGroup();

    // Non-destructive one-time migration to HIG v1.2 (config_version = 5):
    // Overrides only the changed HIG v1.2 UI/surface keys while preserving every
    // untouched user preference (fonts, cursor, icon theme, color scheme, GTK opt-out,
    // shortcuts, wheel scroll lines, per-app overrides, etc.).
    if (cfgExists && loadedVersion < ThemeSettings::kCurrentConfigVersion) {
        const ThemeSettings defaults;
        s.displayDensity = defaults.displayDensity;
        s.tabBarStyle = defaults.tabBarStyle;
        s.hoverEffect = defaults.hoverEffect;
        s.reducedMotion = defaults.reducedMotion;
        s.texture.type = defaults.texture.type;
        s.texture.cornerRadius = defaults.texture.cornerRadius;
        s.texture.scrollbarRadius = defaults.texture.scrollbarRadius;
        s.texture.borderContrast = defaults.texture.borderContrast;
        s.texture.sheenStrength = defaults.texture.sheenStrength;
        s.texture.surfaceTintStrength = defaults.texture.surfaceTintStrength;
        s.texture.wellInnerShadows = defaults.texture.wellInnerShadows;
        s.texture.pointerGlow = defaults.texture.pointerGlow;
        s.texture.gradientMode = defaults.texture.gradientMode;
        s.texture.gradientStrength = defaults.texture.gradientStrength;
        s.texture.seasonalEffect = defaults.texture.seasonalEffect;
        s.texture.seasonalSnowCap = defaults.texture.seasonalSnowCap;
        s.texture.seasonalCornerFrost = defaults.texture.seasonalCornerFrost;
        s.texture.blurBehindMenus = defaults.texture.blurBehindMenus;
        s.texture.blurBehindWindows = defaults.texture.blurBehindWindows;
        s.texture.menuOpacity = defaults.texture.menuOpacity;
        s.texture.windowOpacity = defaults.texture.windowOpacity;
        s.texture.enableAnimations = defaults.texture.enableAnimations;
        s.texture.animationDurationMs = defaults.texture.animationDurationMs;
        s.configVersion = ThemeSettings::kCurrentConfigVersion;

        if (ini.isWritable()) {
            ini.beginGroup(QStringLiteral("General"));
            ini.setValue(QStringLiteral("config_version"), ThemeSettings::kCurrentConfigVersion);
            ini.endGroup();

            ini.beginGroup(QStringLiteral("Interface"));
            ini.setValue(QStringLiteral("display_density"), static_cast<int>(s.displayDensity));
            ini.setValue(QStringLiteral("tab_bar_style"), static_cast<int>(s.tabBarStyle));
            ini.setValue(QStringLiteral("hover_effect"), s.hoverEffect);
            ini.setValue(QStringLiteral("reduced_motion"), s.reducedMotion);
            ini.endGroup();

            ini.beginGroup(QStringLiteral("Texture"));
            ini.setValue(QStringLiteral("type"), textureTypeToString(s.texture.type));
            ini.setValue(QStringLiteral("corner_radius"), s.texture.cornerRadius);
            ini.setValue(QStringLiteral("scrollbar_radius"), s.texture.scrollbarRadius);
            ini.setValue(QStringLiteral("border_contrast"), s.texture.borderContrast);
            ini.setValue(QStringLiteral("sheen_strength"), s.texture.sheenStrength);
            ini.setValue(QStringLiteral("surface_tint_strength"), s.texture.surfaceTintStrength);
            ini.setValue(QStringLiteral("well_inner_shadows"), s.texture.wellInnerShadows);
            ini.setValue(QStringLiteral("pointer_glow"), s.texture.pointerGlow);
            ini.setValue(QStringLiteral("gradient_mode"), gradientModeToString(s.texture.gradientMode));
            ini.setValue(QStringLiteral("gradient_strength"), s.texture.gradientStrength);
            ini.setValue(QStringLiteral("seasonal_effect"), seasonalEffectToString(s.texture.seasonalEffect));
            ini.setValue(QStringLiteral("seasonal_snow_cap"), s.texture.seasonalSnowCap);
            ini.setValue(QStringLiteral("seasonal_corner_frost"), s.texture.seasonalCornerFrost);
            ini.setValue(QStringLiteral("blur_behind_menus"), s.texture.blurBehindMenus);
            ini.setValue(QStringLiteral("blur_behind_windows"), s.texture.blurBehindWindows);
            ini.setValue(QStringLiteral("menu_opacity"), s.texture.menuOpacity);
            ini.setValue(QStringLiteral("window_opacity"), s.texture.windowOpacity);
            ini.setValue(QStringLiteral("enable_animations"), s.texture.enableAnimations);
            ini.setValue(QStringLiteral("animation_duration_ms"), s.texture.animationDurationMs);
            ini.endGroup();
            ini.sync();
        }
    }

    return s;
}

ThemeSettings Config::loadForApplication(const QString &appName)
{
    ThemeSettings s = load();
    if (appName.isEmpty()) {
        return s;
    }

    QSettings ini(configFile(), QSettings::IniFormat);
    const QString group = QStringLiteral("AppOverride_") + appName;
    if (!ini.childGroups().contains(group)) {
        return s;
    }

    ini.beginGroup(group);
    if (ini.contains(QStringLiteral("texture_type"))) {
        s.texture.type = textureTypeFromString(ini.value(QStringLiteral("texture_type")).toString());
    }
    if (ini.contains(QStringLiteral("texture_opacity"))) {
        s.texture.opacity = qBound(0.0, ini.value(QStringLiteral("texture_opacity")).toDouble(), 1.0);
    }
    if (ini.contains(QStringLiteral("blur_behind_menus"))) {
        s.texture.blurBehindMenus = ini.value(QStringLiteral("blur_behind_menus")).toBool();
    }
    if (ini.contains(QStringLiteral("blur_behind_windows"))) {
        s.texture.blurBehindWindows = ini.value(QStringLiteral("blur_behind_windows")).toBool();
    }
    if (ini.contains(QStringLiteral("corner_radius"))) {
        s.texture.cornerRadius = qBound(0, ini.value(QStringLiteral("corner_radius")).toInt(), 16);
    }
    if (ini.contains(QStringLiteral("enable_animations"))) {
        s.texture.enableAnimations = ini.value(QStringLiteral("enable_animations")).toBool();
    }
    if (ini.contains(QStringLiteral("color_scheme_path"))) {
        s.customPalette = true;
        s.colorSchemePath = resolvePath(ini.value(QStringLiteral("color_scheme_path")).toString());
    }
    ini.endGroup();
    return s;
}

bool Config::save(const ThemeSettings &s)
{
    QDir().mkpath(configDir());
    QSettings ini(configFile(), QSettings::IniFormat);

    ini.beginGroup(QStringLiteral("General"));
    ini.setValue(QStringLiteral("config_version"), ThemeSettings::kCurrentConfigVersion);
    ini.endGroup();

    ini.beginGroup(QStringLiteral("Appearance"));
    ini.setValue(QStringLiteral("style"), s.style);
    ini.setValue(QStringLiteral("custom_palette"), s.customPalette);
    ini.setValue(QStringLiteral("color_scheme_path"), s.colorSchemePath);
    ini.setValue(QStringLiteral("icon_theme"), s.iconTheme);
    ini.setValue(QStringLiteral("icon_fallback_theme"), s.iconFallbackTheme);
    ini.setValue(QStringLiteral("standard_dialogs"), s.standardDialogs);
    ini.setValue(QStringLiteral("quick_controls_style"), s.quickControlsStyle);
    ini.setValue(QStringLiteral("prefer_plasma_union"), s.preferPlasmaUnion);
    ini.setValue(QStringLiteral("sync_kdeglobals"), s.syncKdeGlobals);
    ini.setValue(QStringLiteral("color_scheme_preference"), static_cast<int>(s.colorSchemePreference));
    ini.setValue(QStringLiteral("accent_color_override"), s.accentColorOverride);
    ini.endGroup();

    ini.beginGroup(QStringLiteral("Fonts"));
    ini.setValue(QStringLiteral("override_fonts"), s.overrideFonts);
    ini.setValue(QStringLiteral("general"), s.generalFont);
    ini.setValue(QStringLiteral("fixed"), s.fixedFont);
    ini.setValue(QStringLiteral("serif"), s.serifFont);
    ini.setValue(QStringLiteral("menu"), s.menuFont);
    ini.setValue(QStringLiteral("small"), s.smallFont);
    ini.setValue(QStringLiteral("toolbar"), s.toolbarFont);
    ini.setValue(QStringLiteral("titlebar"), s.titleBarFont);
    ini.setValue(QStringLiteral("antialiasing"), s.fontAntialiasing);
    ini.setValue(QStringLiteral("hinting"), s.fontHinting);
    ini.setValue(QStringLiteral("subpixel_rgb"), s.fontSubpixelRgb);
    ini.setValue(QStringLiteral("dpi"), s.fontDpi);
    ini.setValue(QStringLiteral("lift_regular_to_medium"), s.fontLiftRegularToMedium);
    ini.setValue(QStringLiteral("sync_fontconfig"), s.syncFontconfig);
    ini.endGroup();

    ini.beginGroup(QStringLiteral("Cursor"));
    ini.setValue(QStringLiteral("theme"), s.cursorTheme);
    ini.setValue(QStringLiteral("size"), s.cursorSize);
    ini.endGroup();

    ini.beginGroup(QStringLiteral("Interface"));
    ini.setValue(QStringLiteral("double_click_interval"), s.doubleClickInterval);
    ini.setValue(QStringLiteral("cursor_flash_time"), s.cursorFlashTime);
    ini.setValue(QStringLiteral("wheel_scroll_lines"), s.wheelScrollLines);
    ini.setValue(QStringLiteral("toolbutton_style"), s.toolButtonStyle);
    ini.setValue(QStringLiteral("buttonbox_layout"), s.buttonBoxLayout);
    ini.setValue(QStringLiteral("keyboard_scheme"), s.keyboardScheme);
    ini.setValue(QStringLiteral("menus_have_icons"), s.menusHaveIcons);
    ini.setValue(QStringLiteral("dialog_buttons_have_icons"), s.dialogButtonsHaveIcons);
    ini.setValue(QStringLiteral("show_shortcuts_in_context_menus"), s.showShortcutsInContextMenus);
    ini.setValue(QStringLiteral("hover_effect"), s.hoverEffect);
    ini.setValue(QStringLiteral("prevent_unfocused_wheel_scroll"), s.preventUnfocusedWheelScroll);
    ini.setValue(QStringLiteral("display_density"), static_cast<int>(s.displayDensity));
    ini.setValue(QStringLiteral("tab_bar_style"), static_cast<int>(s.tabBarStyle));
    ini.setValue(QStringLiteral("reduced_motion"), s.reducedMotion);
    ini.setValue(QStringLiteral("high_contrast"), s.highContrast);
    ini.setValue(QStringLiteral("stylesheets"), s.styleSheets);
    ini.endGroup();

    ini.beginGroup(QStringLiteral("Troubleshooting"));
    ini.setValue(QStringLiteral("ignored_applications"), s.ignoredApplications);
    ini.endGroup();

    ini.beginGroup(QStringLiteral("Texture"));
    ini.setValue(QStringLiteral("type"), textureTypeToString(s.texture.type));
    ini.setValue(QStringLiteral("custom_image_path"), s.texture.customImagePath);
    ini.setValue(QStringLiteral("tiling"), textureTilingToString(s.texture.tiling));
    ini.setValue(QStringLiteral("blend"), textureBlendToString(s.texture.blend));
    ini.setValue(QStringLiteral("opacity"), s.texture.opacity);
    ini.setValue(QStringLiteral("scale"), s.texture.scale);
    ini.setValue(QStringLiteral("surface_mask"), s.texture.surfaceMask);
    ini.setValue(QStringLiteral("corner_radius"), s.texture.cornerRadius);
    ini.setValue(QStringLiteral("scrollbar_radius"), s.texture.scrollbarRadius);
    ini.setValue(QStringLiteral("border_contrast"), s.texture.borderContrast);
    ini.setValue(QStringLiteral("sheen_strength"), s.texture.sheenStrength);
    ini.setValue(QStringLiteral("surface_tint_strength"), s.texture.surfaceTintStrength);
    ini.setValue(QStringLiteral("well_inner_shadows"), s.texture.wellInnerShadows);
    ini.setValue(QStringLiteral("pointer_glow"), s.texture.pointerGlow);
    ini.setValue(QStringLiteral("gradient_mode"), gradientModeToString(s.texture.gradientMode));
    ini.setValue(QStringLiteral("gradient_strength"), s.texture.gradientStrength);
    ini.setValue(QStringLiteral("seasonal_effect"), seasonalEffectToString(s.texture.seasonalEffect));
    ini.setValue(QStringLiteral("seasonal_intensity"), s.texture.seasonalIntensity);
    ini.setValue(QStringLiteral("seasonal_snow_cap"), s.texture.seasonalSnowCap);
    ini.setValue(QStringLiteral("seasonal_corner_frost"), s.texture.seasonalCornerFrost);
    ini.setValue(QStringLiteral("flat_toolbars"), s.texture.flatToolbars);
    ini.setValue(QStringLiteral("slim_scrollbars"), s.texture.slimScrollBars);
    ini.setValue(QStringLiteral("window_anchored_tiling"), s.texture.windowAnchoredTiling);
    ini.setValue(QStringLiteral("blur_behind_menus"), s.texture.blurBehindMenus);
    ini.setValue(QStringLiteral("blur_behind_windows"), s.texture.blurBehindWindows);
    ini.setValue(QStringLiteral("menu_opacity"), s.texture.menuOpacity);
    ini.setValue(QStringLiteral("window_opacity"), s.texture.windowOpacity);
    ini.setValue(QStringLiteral("selection_opacity"), s.texture.selectionOpacity);
    ini.setValue(QStringLiteral("enable_animations"), s.texture.enableAnimations);
    ini.setValue(QStringLiteral("animation_duration_ms"), s.texture.animationDurationMs);
    ini.endGroup();

    for (auto it = s.texture.surfaceOverrides.constBegin(); it != s.texture.surfaceOverrides.constEnd(); ++it) {
        const QString group = QStringLiteral("TextureSurface_")
                              + surfaceFlagToKey(static_cast<TextureSurfaceFlag>(it.key()));
        ini.beginGroup(group);
        ini.setValue(QStringLiteral("type"), textureTypeToString(it.value().type));
        ini.setValue(QStringLiteral("custom_image_path"), it.value().customImagePath);
        ini.setValue(QStringLiteral("tiling"), textureTilingToString(it.value().tiling));
        ini.setValue(QStringLiteral("blend"), textureBlendToString(it.value().blend));
        ini.setValue(QStringLiteral("opacity"), it.value().opacity);
        ini.setValue(QStringLiteral("scale"), it.value().scale);
        ini.endGroup();
    }

    ini.beginGroup(QStringLiteral("Gtk"));
    ini.setValue(QStringLiteral("sync_with_kute"), s.gtk.syncWithKute);
    ini.setValue(QStringLiteral("gtk_theme"), s.gtk.gtkTheme);
    ini.setValue(QStringLiteral("icon_theme"), s.gtk.iconTheme);
    ini.setValue(QStringLiteral("cursor_theme"), s.gtk.cursorTheme);
    ini.setValue(QStringLiteral("cursor_size"), s.gtk.cursorSize);
    ini.setValue(QStringLiteral("font_name"), s.gtk.fontName);
    ini.setValue(QStringLiteral("prefer_dark"), s.gtk.preferDark);
    ini.setValue(QStringLiteral("font_hinting"), s.gtk.fontHinting);
    ini.setValue(QStringLiteral("font_antialiasing"), s.gtk.fontAntialiasing);
    ini.setValue(QStringLiteral("font_rgba_order"), s.gtk.fontRgbaOrder);
    ini.setValue(QStringLiteral("text_scaling_factor"), s.gtk.textScalingFactor);
    ini.setValue(QStringLiteral("enable_event_sounds"), s.gtk.enableEventSounds);
    ini.endGroup();

    ini.sync();
    return ini.status() == QSettings::NoError;
}

QStringList Config::discoverIconThemes()
{
    QSet<QString> found;
    for (const QString &base : iconThemeSearchPaths()) {
        QDir dir(base);
        if (!dir.exists()) {
            continue;
        }
        const QStringList entries = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString &name : entries) {
            if (name == QStringLiteral("default") || name == QStringLiteral("hicolor")) {
                continue;
            }
            const QString idxPath = dir.filePath(name + QStringLiteral("/index.theme"));
            if (QFileInfo::exists(idxPath)) {
                QSettings idx(idxPath, QSettings::IniFormat);
                idx.beginGroup(QStringLiteral("Icon Theme"));
                const bool hasDirs = !idx.value(QStringLiteral("Directories")).toString().isEmpty();
                const bool hidden = idx.value(QStringLiteral("Hidden"), false).toBool();
                idx.endGroup();
                if (hasDirs && !hidden) {
                    found.insert(name);
                }
            }
        }
    }
    QStringList out = found.values();
    out.sort(Qt::CaseInsensitive);
    return out;
}

QStringList Config::discoverCursorThemes()
{
    QSet<QString> found;
    for (const QString &base : iconThemeSearchPaths()) {
        QDir dir(base);
        if (!dir.exists()) {
            continue;
        }
        const QStringList entries = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString &name : entries) {
            if (QDir(dir.filePath(name + QStringLiteral("/cursors"))).exists()) {
                found.insert(name);
            }
        }
    }
    QStringList out = found.values();
    out.sort(Qt::CaseInsensitive);
    return out;
}

void Config::registerStyleInstance(StyleInstance *instance)
{
    if (instance) {
        s_styleInstances.insert(instance);
    }
}

void Config::unregisterStyleInstance(StyleInstance *instance)
{
    s_styleInstances.remove(instance);
}

QString Config::fontconfigFile()
{
    const QString cfgHome = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    return cfgHome + QStringLiteral("/fontconfig/fonts.conf");
}

QString Config::generateFontconfigXml(const ThemeSettings &s)
{
    auto extractFamily = [](const QString &fontStr) -> QString {
        const QString trimmed = fontStr.trimmed();
        if (trimmed.isEmpty()) {
            return {};
        }
        return trimmed.section(QLatin1Char(','), 0, 0).trimmed();
    };
    auto appendAlias = [](QString &out, const QString &genericName, const QString &primary, const QString &fallback) {
        if (primary.isEmpty()) {
            return;
        }
        out += QStringLiteral("  <alias>\n");
        out += QStringLiteral("    <family>%1</family>\n").arg(genericName.toHtmlEscaped());
        out += QStringLiteral("    <prefer>\n");
        out += QStringLiteral("      <family>%1</family>\n").arg(primary.toHtmlEscaped());
        if (!fallback.isEmpty() && primary.compare(fallback, Qt::CaseInsensitive) != 0) {
            out += QStringLiteral("      <family>%1</family>\n").arg(fallback.toHtmlEscaped());
        }
        out += QStringLiteral("    </prefer>\n");
        out += QStringLiteral("  </alias>\n");
    };

    QString xml;
    xml += QStringLiteral("<?xml version=\"1.0\"?>\n");
    xml += QStringLiteral("<!DOCTYPE fontconfig SYSTEM \"urn:fontconfig:fonts.dtd\">\n");
    xml += QStringLiteral("<!-- Managed by Kute — enable/disable in kute-config (Fonts & Icons) -->\n");
    xml += QStringLiteral("<fontconfig>\n");
    xml += QStringLiteral("  <match target=\"font\">\n");
    xml += QStringLiteral("    <edit name=\"antialias\" mode=\"assign\"><bool>%1</bool></edit>\n")
               .arg(s.fontAntialiasing ? QStringLiteral("true") : QStringLiteral("false"));

    if (!s.fontHinting.isEmpty()) {
        const bool enableHint = (s.fontHinting != QStringLiteral("hintnone"));
        xml += QStringLiteral("    <edit name=\"hinting\" mode=\"assign\"><bool>%1</bool></edit>\n")
                   .arg(enableHint ? QStringLiteral("true") : QStringLiteral("false"));
        xml += QStringLiteral("    <edit name=\"hintstyle\" mode=\"assign\"><const>%1</const></edit>\n")
                   .arg(s.fontHinting.toHtmlEscaped());
    }

    if (!s.fontSubpixelRgb.isEmpty()) {
        xml += QStringLiteral("    <edit name=\"rgba\" mode=\"assign\"><const>%1</const></edit>\n")
                   .arg(s.fontSubpixelRgb.toHtmlEscaped());
        const QString lcdFilter = (s.fontSubpixelRgb == QStringLiteral("none"))
                                      ? QStringLiteral("lcdnone")
                                      : QStringLiteral("lcddefault");
        xml += QStringLiteral("    <edit name=\"lcdfilter\" mode=\"assign\"><const>%1</const></edit>\n")
                   .arg(lcdFilter);
    }

    // Never emit <edit name="dpi"> inside target="font": Wayland compositors (e.g. niri at 125%)
    // already scale output, and overriding font DPI can double-scale text in apps that honor it.
    xml += QStringLiteral("    <edit name=\"embeddedbitmap\" mode=\"assign\"><bool>false</bool></edit>\n");
    xml += QStringLiteral("  </match>\n");

    // Reject the Regular face directly so Medium resolves reliably for both generic aliases
    // (sans-serif, system-ui) and plain family requests without depending on pattern rule order.
    const QString sansLiftFam = extractFamily(s.generalFont);
    if (s.fontLiftRegularToMedium && !sansLiftFam.isEmpty()) {
        QString compactFam = sansLiftFam;
        compactFam.remove(QLatin1Char(' '));
        xml += QStringLiteral("  <selectfont>\n");
        xml += QStringLiteral("    <rejectfont>\n");
        xml += QStringLiteral("      <glob>*/%1-Regular.ttf</glob>\n").arg(compactFam.toHtmlEscaped());
        xml += QStringLiteral("    </rejectfont>\n");
        xml += QStringLiteral("  </selectfont>\n");
    }

    if (s.overrideFonts) {
        const QString sansFam = extractFamily(s.generalFont);
        const QString serifFam = extractFamily(s.serifFont);
        const QString monoFam = extractFamily(s.fixedFont);
        appendAlias(xml, QStringLiteral("sans-serif"), sansFam, QStringLiteral("Noto Sans"));
        appendAlias(xml, QStringLiteral("system-ui"), sansFam, QStringLiteral("Noto Sans"));
        appendAlias(xml, QStringLiteral("ui-sans-serif"), sansFam, QStringLiteral("Noto Sans"));
        appendAlias(xml, QStringLiteral("serif"), serifFam, QStringLiteral("Noto Serif"));
        appendAlias(xml, QStringLiteral("ui-serif"), serifFam, QStringLiteral("Noto Serif"));
        appendAlias(xml, QStringLiteral("monospace"), monoFam, QStringLiteral("Noto Sans Mono"));
        appendAlias(xml, QStringLiteral("ui-monospace"), monoFam, QStringLiteral("Noto Sans Mono"));
    }

    xml += QStringLiteral("</fontconfig>\n");
    return xml;
}

bool Config::syncFontconfig(const ThemeSettings &s, bool force, bool refreshCache)
{
    const QString path = fontconfigFile();
    const QString legacyPath = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                               + QStringLiteral("/fontconfig/conf.d/99-kute.conf");
    auto isKuteManaged = [](const QString &filePath) -> bool {
        QFile f(filePath);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return false;
        }
        return QString::fromUtf8(f.read(512)).contains(QStringLiteral("Managed by Kute"));
    };

    if (!s.syncFontconfig && !force) {
        if (QFile::exists(legacyPath) && isKuteManaged(legacyPath)) {
            QFile::remove(legacyPath);
        }
        if (QFile::exists(path) && isKuteManaged(path)) {
            return QFile::remove(path);
        }
        return true;
    }
    const QFileInfo fi(path);
    if (!QDir().mkpath(fi.absolutePath())) {
        return false;
    }
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }
    const QByteArray data = generateFontconfigXml(s).toUtf8();
    if (f.write(data) != data.size()) {
        f.cancelWriting();
        return false;
    }
    const bool ok = f.commit();
    if (ok && QFile::exists(legacyPath) && isKuteManaged(legacyPath)) {
        QFile::remove(legacyPath);
    }
    if (ok && refreshCache) {
        const QString fcCache = QStandardPaths::findExecutable(QStringLiteral("fc-cache"));
        if (!fcCache.isEmpty()) {
            QProcess::startDetached(fcCache, {QStringLiteral("-f")});
        }
    }
    return ok;
}

void Config::reloadStyleInstances()
{
    for (StyleInstance *instance : std::as_const(s_styleInstances)) {
        instance->reloadSettings();
    }
}

} // namespace Kute
