#pragma once

#include "kuteconfig.h"

#include <QMainWindow>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QSlider;
class QSpinBox;
class QWidget;

namespace Kute {

class ConfigWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit ConfigWindow(QWidget *parent = nullptr);
    ~ConfigWindow() override = default;

private slots:
    void applyAndSave();
    void updateLivePreview();
    void browseCustomTexture();
    void pickFont(QLineEdit *target, const QString &title);
    void onSurfaceTargetChanged(int index);

private:
    QWidget *buildAppearanceTab();
    QWidget *buildTextureTab();
    QWidget *buildFontsIconsTab();
    QWidget *buildInterfaceTab();
    QWidget *buildPreviewPanel();

    void loadIntoUi();
    void loadProfileIntoUi(const TextureProfile &profile);
    TextureProfile collectProfileFromUi() const;
    ThemeSettings collectFromUi() const;

    ThemeSettings m_settings;
    unsigned int m_activeSurfaceTarget = 0; // 0 = Global default, else TextureSurfaceFlag

    // Appearance tab
    QComboBox *m_styleCombo = nullptr;
    QCheckBox *m_customPaletteCheck = nullptr;
    QComboBox *m_schemeCombo = nullptr;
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
    QDoubleSpinBox *m_borderContrastSpin = nullptr;
    QDoubleSpinBox *m_sheenSpin = nullptr;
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
    QLineEdit *m_generalFontEdit = nullptr;
    QLineEdit *m_fixedFontEdit = nullptr;
    QLineEdit *m_menuFontEdit = nullptr;
    QLineEdit *m_smallFontEdit = nullptr;
    QLineEdit *m_iconThemeEdit = nullptr;
    QLineEdit *m_iconFallbackEdit = nullptr;
    QLineEdit *m_cursorThemeEdit = nullptr;
    QSpinBox *m_cursorSizeSpin = nullptr;

    // Interface & Motion tab
    QSpinBox *m_wheelLinesSpin = nullptr;
    QCheckBox *m_menuIconsCheck = nullptr;
    QCheckBox *m_dialogIconsCheck = nullptr;
    QCheckBox *m_hoverEffectCheck = nullptr;
    QCheckBox *m_enableAnimsCheck = nullptr;
    QSpinBox *m_animDurationSpin = nullptr;
    QCheckBox *m_reducedMotionCheck = nullptr;
    QCheckBox *m_highContrastCheck = nullptr;

    // Preview panel
    QWidget *m_previewBox = nullptr;
};

} // namespace Kute
