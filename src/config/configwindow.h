#pragma once

#include "kuteconfig.h"

#include <QMainWindow>
#include <memory>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSlider;
class QSpinBox;
class QWidget;

namespace Kute {

class KuteStyle;

class ConfigWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit ConfigWindow(QWidget *parent = nullptr);
    ~ConfigWindow() override;

private slots:
    void applyAndSave();
    void updateLivePreview();
    void browseCustomTexture();
    void pickFont(QLineEdit *target, const QString &title);
    void pickAccentColor();
    void applyQuickPreset(const QString &presetKey);
    void onSurfaceTargetChanged(int index);

private:
    QWidget *buildAppearanceTab();
    QWidget *buildTextureTab();
    QWidget *buildFontsIconsTab();
    QWidget *buildInterfaceTab();
    QWidget *buildGtkTab();
    void applyGtkNow();
    QWidget *buildPreviewPanel();

    void loadIntoUi();
    void loadProfileIntoUi(const TextureProfile &profile);
    TextureProfile collectProfileFromUi() const;
    ThemeSettings collectFromUi() const;
    void refreshAccentButton();

    ThemeSettings m_settings;
    unsigned int m_activeSurfaceTarget = 0; // 0 = Global default, else TextureSurfaceFlag
    QString m_accentOverride;

    // Appearance tab
    QComboBox *m_styleCombo = nullptr;
    QCheckBox *m_customPaletteCheck = nullptr;
    QComboBox *m_schemeCombo = nullptr;
    QPushButton *m_accentColorBtn = nullptr;
    QPushButton *m_accentResetBtn = nullptr;
    QComboBox *m_dialogsCombo = nullptr;
    QComboBox *m_quickStyleCombo = nullptr;
    QCheckBox *m_preferUnionCheck = nullptr;
    QComboBox *m_colorSchemePrefCombo = nullptr;
    QCheckBox *m_syncKdeCheck = nullptr;

    // Texture & Wayland Blur tab
    QComboBox *m_surfaceTargetCombo = nullptr;
    QCheckBox *m_surfaceOverrideCheck = nullptr;
    QComboBox *m_texTypeCombo = nullptr;
    QLineEdit *m_texPathEdit = nullptr;
    QComboBox *m_texTilingCombo = nullptr;
    QComboBox *m_texBlendCombo = nullptr;
    QSlider *m_texOpacitySlider = nullptr;
    QLabel *m_texOpacityLabel = nullptr;
    QDoubleSpinBox *m_texScaleSpin = nullptr;
    QSpinBox *m_cornerRadiusSpin = nullptr;
    QSpinBox *m_scrollbarRadiusSpin = nullptr;
    QDoubleSpinBox *m_borderContrastSpin = nullptr;
    QDoubleSpinBox *m_sheenSpin = nullptr;
    QDoubleSpinBox *m_surfaceTintSpin = nullptr;
    QDoubleSpinBox *m_selectionOpacitySpin = nullptr;
    QCheckBox *m_gtkSyncCheck = nullptr;
    QComboBox *m_gtkThemeCombo = nullptr;
    QComboBox *m_gtkIconThemeCombo = nullptr;
    QComboBox *m_gtkCursorThemeCombo = nullptr;
    QSpinBox *m_gtkCursorSizeSpin = nullptr;
    QLineEdit *m_gtkFontEdit = nullptr;
    QCheckBox *m_gtkPreferDarkCheck = nullptr;
    QComboBox *m_gtkHintingCombo = nullptr;
    QComboBox *m_gtkAntialiasCombo = nullptr;
    QComboBox *m_gtkRgbaCombo = nullptr;
    QDoubleSpinBox *m_gtkTextScaleSpin = nullptr;
    QCheckBox *m_gtkEventSoundsCheck = nullptr;
    QCheckBox *m_wellShadowsCheck = nullptr;
    QCheckBox *m_pointerGlowCheck = nullptr;
    QComboBox *m_gradientModeCombo = nullptr;
    QDoubleSpinBox *m_gradientStrengthSpin = nullptr;
    QComboBox *m_seasonalEffectCombo = nullptr;
    QDoubleSpinBox *m_seasonalIntensitySpin = nullptr;
    QCheckBox *m_seasonalSnowCapCheck = nullptr;
    QCheckBox *m_seasonalCornerFrostCheck = nullptr;
    QCheckBox *m_surfWindowCheck = nullptr;
    QCheckBox *m_surfControlsCheck = nullptr;
    QCheckBox *m_surfMenusCheck = nullptr;
    QCheckBox *m_surfToolbarsCheck = nullptr;
    QCheckBox *m_surfInputsCheck = nullptr;
    QCheckBox *m_flatToolbarsCheck = nullptr;
    QCheckBox *m_slimScrollBarsCheck = nullptr;
    QCheckBox *m_windowAnchoredCheck = nullptr;
    QCheckBox *m_blurMenusCheck = nullptr;
    QDoubleSpinBox *m_menuOpacitySpin = nullptr;
    QCheckBox *m_blurWindowsCheck = nullptr;
    QDoubleSpinBox *m_windowOpacitySpin = nullptr;

    // Fonts & Icons tab
    QCheckBox *m_overrideFontsCheck = nullptr;
    QLineEdit *m_generalFontEdit = nullptr;
    QLineEdit *m_fixedFontEdit = nullptr;
    QLineEdit *m_serifFontEdit = nullptr;
    QLineEdit *m_menuFontEdit = nullptr;
    QLineEdit *m_smallFontEdit = nullptr;
    QCheckBox *m_fontAntialiasCheck = nullptr;
    QComboBox *m_fontHintingCombo = nullptr;
    QComboBox *m_fontSubpixelCombo = nullptr;
    QSpinBox *m_fontDpiSpin = nullptr;
    QCheckBox *m_fontLiftMediumCheck = nullptr;
    QCheckBox *m_syncFontconfigCheck = nullptr;
    QComboBox *m_iconThemeCombo = nullptr;
    QComboBox *m_iconFallbackCombo = nullptr;
    QComboBox *m_cursorThemeCombo = nullptr;
    QSpinBox *m_cursorSizeSpin = nullptr;

    // Interface & Motion tab
    QComboBox *m_densityCombo = nullptr;
    QComboBox *m_tabBarStyleCombo = nullptr;
    QSpinBox *m_wheelLinesSpin = nullptr;
    QCheckBox *m_wheelGuardCheck = nullptr;
    QCheckBox *m_menuIconsCheck = nullptr;
    QCheckBox *m_dialogIconsCheck = nullptr;
    QCheckBox *m_hoverEffectCheck = nullptr;
    QCheckBox *m_enableAnimsCheck = nullptr;
    QSpinBox *m_animDurationSpin = nullptr;
    QCheckBox *m_reducedMotionCheck = nullptr;
    QCheckBox *m_highContrastCheck = nullptr;
    QListWidget *m_ignoredAppsList = nullptr;
    QLineEdit *m_ignoredAppInput = nullptr;

    // Preview panel with dedicated live KuteStyle instance
    QWidget *m_previewBox = nullptr;
    QLabel *m_previewHeader = nullptr;
    std::unique_ptr<KuteStyle> m_previewStyle;
};

} // namespace Kute
