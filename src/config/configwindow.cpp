#include "configwindow.h"
#include "kdecolorscheme.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDial>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFontDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QSplitter>
#include <QStatusBar>
#include <QStyleFactory>
#include <QTabWidget>
#include <QVBoxLayout>

namespace Kute {

ConfigWindow::ConfigWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("Kute Configuration (v%1)").arg(QStringLiteral(KUTE_VERSION)));
    resize(980, 660);

    auto *central = new QWidget(this);
    auto *rootLayout = new QVBoxLayout(central);

    auto *splitter = new QSplitter(Qt::Horizontal, central);
    auto *tabs = new QTabWidget(splitter);
    tabs->addTab(buildAppearanceTab(), QStringLiteral("Appearance & KDE"));
    tabs->addTab(buildTextureTab(), QStringLiteral("Texture & Blur"));
    tabs->addTab(buildFontsIconsTab(), QStringLiteral("Fonts & Icons"));
    tabs->addTab(buildInterfaceTab(), QStringLiteral("Interface & Motion"));

    splitter->addWidget(tabs);
    splitter->addWidget(buildPreviewPanel());
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);

    rootLayout->addWidget(splitter, 1);

    auto *buttons = new QDialogButtonBox(
        QDialogButtonBox::Apply | QDialogButtonBox::Ok | QDialogButtonBox::Cancel,
        central
    );
    connect(buttons->button(QDialogButtonBox::Apply), &QPushButton::clicked, this, &ConfigWindow::applyAndSave);
    connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
        applyAndSave();
        close();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QWidget::close);
    rootLayout->addWidget(buttons);

    setCentralWidget(central);
    loadIntoUi();
    updateLivePreview();
}

QWidget *ConfigWindow::buildAppearanceTab()
{
    auto *page = new QWidget(this);
    auto *form = new QFormLayout(page);

    m_styleCombo = new QComboBox(page);
    QStringList styles = QStyleFactory::keys();
    styles.removeAll(QStringLiteral("kute-proxy"));
    if (!styles.contains(QStringLiteral("Kute"))) {
        styles.prepend(QStringLiteral("Kute"));
    }
    m_styleCombo->addItems(styles);
    form->addRow(QStringLiteral("Widget Style:"), m_styleCombo);

    m_customPaletteCheck = new QCheckBox(QStringLiteral("Use custom / KDE color scheme"), page);
    form->addRow(QString(), m_customPaletteCheck);

    m_schemeCombo = new QComboBox(page);
    m_schemeCombo->addItem(QStringLiteral("System / kdeglobals default"), QString());
    for (const ColorSchemeInfo &info : KdeColorScheme::discoverSchemes()) {
        const QString tag = info.isKdeScheme ? QStringLiteral(" [KDE]") : QStringLiteral(" [qt6ct]");
        m_schemeCombo->addItem(info.name + tag, info.filePath);
    }
    form->addRow(QStringLiteral("Color Scheme:"), m_schemeCombo);

    m_colorSchemePrefCombo = new QComboBox(page);
    m_colorSchemePrefCombo->addItem(QStringLiteral("Auto (from active palette)"), int(ColorSchemePreference::AutoFromPalette));
    m_colorSchemePrefCombo->addItem(QStringLiteral("Follow XDG Desktop Portal"), int(ColorSchemePreference::FollowPortal));
    m_colorSchemePrefCombo->addItem(QStringLiteral("Force Dark"), int(ColorSchemePreference::ForceDark));
    m_colorSchemePrefCombo->addItem(QStringLiteral("Force Light"), int(ColorSchemePreference::ForceLight));
    form->addRow(QStringLiteral("Qt ColorScheme Hint:"), m_colorSchemePrefCombo);

    m_dialogsCombo = new QComboBox(page);
    m_dialogsCombo->addItems({
        QStringLiteral("xdgdesktopportal"),
        QStringLiteral("kde"),
        QStringLiteral("gtk3"),
        QStringLiteral("default")
    });
    form->addRow(QStringLiteral("Native Dialogs:"), m_dialogsCombo);

    m_quickStyleCombo = new QComboBox(page);
    m_quickStyleCombo->setEditable(true);
    m_quickStyleCombo->addItems({
        QStringLiteral("auto"),
        QStringLiteral("org.kde.union"),
        QStringLiteral("org.kde.desktop"),
        QStringLiteral("Fusion"),
        QStringLiteral("Basic"),
        QStringLiteral("Material")
    });
    form->addRow(QStringLiteral("Qt Quick Controls 2 Style:"), m_quickStyleCombo);

    m_preferUnionCheck = new QCheckBox(QStringLiteral("Prefer Plasma 6.7+ Union engine (org.kde.union) when auto-selecting QML style"), page);
    form->addRow(QString(), m_preferUnionCheck);

    m_syncKdeCheck = new QCheckBox(QStringLiteral("Sync widget style, icon theme & scheme to ~/.config/kdeglobals"), page);
    form->addRow(QString(), m_syncKdeCheck);

    connect(m_styleCombo, &QComboBox::currentTextChanged, this, &ConfigWindow::updateLivePreview);
    connect(m_customPaletteCheck, &QCheckBox::toggled, this, &ConfigWindow::updateLivePreview);
    connect(m_schemeCombo, &QComboBox::currentIndexChanged, this, &ConfigWindow::updateLivePreview);

    return page;
}

QWidget *ConfigWindow::buildTextureTab()
{
    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto *page = new QWidget(scroll);
    auto *form = new QFormLayout(page);

    auto *targetRow = new QHBoxLayout();
    m_surfaceTargetCombo = new QComboBox(page);
    m_surfaceTargetCombo->addItem(QStringLiteral("Global Default Material"), 0u);
    m_surfaceTargetCombo->addItem(QStringLiteral("Override: Windows"), static_cast<unsigned int>(SurfaceWindow));
    m_surfaceTargetCombo->addItem(QStringLiteral("Override: Controls / Buttons"), static_cast<unsigned int>(SurfaceControls));
    m_surfaceTargetCombo->addItem(QStringLiteral("Override: Menus & Popups"), static_cast<unsigned int>(SurfaceMenus));
    m_surfaceTargetCombo->addItem(QStringLiteral("Override: Toolbars"), static_cast<unsigned int>(SurfaceToolbars));
    m_surfaceTargetCombo->addItem(QStringLiteral("Override: Input Fields"), static_cast<unsigned int>(SurfaceInputs));
    m_surfaceOverrideCheck = new QCheckBox(QStringLiteral("Enable per-surface override"), page);
    m_surfaceOverrideCheck->setEnabled(false);
    targetRow->addWidget(m_surfaceTargetCombo, 1);
    targetRow->addWidget(m_surfaceOverrideCheck);
    form->addRow(QStringLiteral("Material Target:"), targetRow);

    m_texTypeCombo = new QComboBox(page);
    m_texTypeCombo->addItem(QStringLiteral("None (Flat Kute)"), int(TextureType::None));
    m_texTypeCombo->addItem(QStringLiteral("Paper Grain (Organic IPS Anti-Banding)"), int(TextureType::PaperGrain));
    m_texTypeCombo->addItem(QStringLiteral("Brushed Metal"), int(TextureType::BrushedMetal));
    m_texTypeCombo->addItem(QStringLiteral("Linen Weave"), int(TextureType::LinenWeave));
    m_texTypeCombo->addItem(QStringLiteral("Micro Dot Matrix"), int(TextureType::MicroDot));
    m_texTypeCombo->addItem(QStringLiteral("Frosted Glass"), int(TextureType::FrostedGlass));
    m_texTypeCombo->addItem(QStringLiteral("Custom Image / Palette-Aware SVG"), int(TextureType::CustomImage));
    form->addRow(QStringLiteral("Texture Pattern:"), m_texTypeCombo);

    auto *pathRow = new QHBoxLayout();
    m_texPathEdit = new QLineEdit(page);
    m_texPathEdit->setPlaceholderText(QStringLiteral("/path/to/texture.png or palette-aware .svg"));
    auto *browseBtn = new QPushButton(QStringLiteral("Browse..."), page);
    connect(browseBtn, &QPushButton::clicked, this, &ConfigWindow::browseCustomTexture);
    pathRow->addWidget(m_texPathEdit, 1);
    pathRow->addWidget(browseBtn);
    form->addRow(QStringLiteral("Custom Texture File:"), pathRow);

    m_texTilingCombo = new QComboBox(page);
    m_texTilingCombo->addItem(QStringLiteral("Tile (Seamless)"), int(TextureTiling::Tile));
    m_texTilingCombo->addItem(QStringLiteral("Stretch"), int(TextureTiling::Stretch));
    m_texTilingCombo->addItem(QStringLiteral("9-Slice"), int(TextureTiling::NineSlice));
    form->addRow(QStringLiteral("Tiling Mode:"), m_texTilingCombo);

    m_texBlendCombo = new QComboBox(page);
    m_texBlendCombo->addItem(QStringLiteral("Soft Light (Recommended)"), int(TextureBlend::SoftLight));
    m_texBlendCombo->addItem(QStringLiteral("Overlay"), int(TextureBlend::Overlay));
    m_texBlendCombo->addItem(QStringLiteral("Source Over"), int(TextureBlend::SourceOver));
    m_texBlendCombo->addItem(QStringLiteral("Multiply"), int(TextureBlend::Multiply));
    form->addRow(QStringLiteral("Blend Mode:"), m_texBlendCombo);

    auto *opRow = new QHBoxLayout();
    m_texOpacitySlider = new QSlider(Qt::Horizontal, page);
    m_texOpacitySlider->setRange(0, 60);
    m_texOpacityLabel = new QLabel(QStringLiteral("8%"), page);
    m_texOpacityLabel->setMinimumWidth(36);
    opRow->addWidget(m_texOpacitySlider, 1);
    opRow->addWidget(m_texOpacityLabel);
    form->addRow(QStringLiteral("Texture Opacity:"), opRow);

    m_texScaleSpin = new QDoubleSpinBox(page);
    m_texScaleSpin->setRange(0.25, 4.0);
    m_texScaleSpin->setSingleStep(0.25);
    form->addRow(QStringLiteral("Texture Scale:"), m_texScaleSpin);

    m_cornerRadiusSpin = new QSpinBox(page);
    m_cornerRadiusSpin->setRange(0, 14);
    m_cornerRadiusSpin->setSuffix(QStringLiteral(" px"));
    form->addRow(QStringLiteral("Corner Radius:"), m_cornerRadiusSpin);

    m_borderContrastSpin = new QDoubleSpinBox(page);
    m_borderContrastSpin->setRange(0.4, 2.0);
    m_borderContrastSpin->setSingleStep(0.1);
    form->addRow(QStringLiteral("Border Contrast:"), m_borderContrastSpin);

    m_sheenSpin = new QDoubleSpinBox(page);
    m_sheenSpin->setRange(0.0, 0.30);
    m_sheenSpin->setSingleStep(0.02);
    form->addRow(QStringLiteral("Specular Sheen:"), m_sheenSpin);

    auto *surfBox = new QGroupBox(QStringLiteral("Textured Surfaces"), page);
    auto *surfLay = new QHBoxLayout(surfBox);
    m_surfWindowCheck = new QCheckBox(QStringLiteral("Windows"), surfBox);
    m_surfControlsCheck = new QCheckBox(QStringLiteral("Buttons"), surfBox);
    m_surfMenusCheck = new QCheckBox(QStringLiteral("Menus"), surfBox);
    m_surfToolbarsCheck = new QCheckBox(QStringLiteral("Toolbars"), surfBox);
    m_surfInputsCheck = new QCheckBox(QStringLiteral("Inputs"), surfBox);
    surfLay->addWidget(m_surfWindowCheck);
    surfLay->addWidget(m_surfControlsCheck);
    surfLay->addWidget(m_surfMenusCheck);
    surfLay->addWidget(m_surfToolbarsCheck);
    surfLay->addWidget(m_surfInputsCheck);
    form->addRow(surfBox);

    m_windowAnchoredCheck = new QCheckBox(QStringLiteral("Window-anchored seamless tiling across child widgets"), page);
    m_flatToolbarsCheck = new QCheckBox(QStringLiteral("Borderless flat toolbars"), page);
    m_slimScrollBarsCheck = new QCheckBox(QStringLiteral("Slim rounded scrollbars"), page);
    form->addRow(m_windowAnchoredCheck);
    form->addRow(m_flatToolbarsCheck);
    form->addRow(m_slimScrollBarsCheck);

    auto *blurBox = new QGroupBox(QStringLiteral("Wayland Compositor Blur (ext-background-effect-v1 / KWin)"), page);
    auto *blurForm = new QFormLayout(blurBox);

    auto *menuBlurRow = new QHBoxLayout();
    m_blurMenusCheck = new QCheckBox(QStringLiteral("Blur behind menus & tooltips"), blurBox);
    m_menuOpacitySpin = new QDoubleSpinBox(blurBox);
    m_menuOpacitySpin->setRange(0.50, 1.00);
    m_menuOpacitySpin->setSingleStep(0.02);
    m_menuOpacitySpin->setPrefix(QStringLiteral("Opacity: "));
    menuBlurRow->addWidget(m_blurMenusCheck, 1);
    menuBlurRow->addWidget(m_menuOpacitySpin);
    blurForm->addRow(menuBlurRow);

    auto *winBlurRow = new QHBoxLayout();
    m_blurWindowsCheck = new QCheckBox(QStringLiteral("Blur behind main windows"), blurBox);
    m_windowOpacitySpin = new QDoubleSpinBox(blurBox);
    m_windowOpacitySpin->setRange(0.60, 1.00);
    m_windowOpacitySpin->setSingleStep(0.02);
    m_windowOpacitySpin->setPrefix(QStringLiteral("Opacity: "));
    winBlurRow->addWidget(m_blurWindowsCheck, 1);
    winBlurRow->addWidget(m_windowOpacitySpin);
    blurForm->addRow(winBlurRow);

    form->addRow(blurBox);

    connect(m_surfaceTargetCombo, &QComboBox::currentIndexChanged, this, &ConfigWindow::onSurfaceTargetChanged);
    connect(m_texOpacitySlider, &QSlider::valueChanged, this, [this](int v) {
        m_texOpacityLabel->setText(QString::number(v) + QLatin1Char('%'));
        updateLivePreview();
    });
    connect(m_texTypeCombo, &QComboBox::currentIndexChanged, this, &ConfigWindow::updateLivePreview);
    connect(m_texBlendCombo, &QComboBox::currentIndexChanged, this, &ConfigWindow::updateLivePreview);
    connect(m_cornerRadiusSpin, &QSpinBox::valueChanged, this, &ConfigWindow::updateLivePreview);

    scroll->setWidget(page);
    return scroll;
}

QWidget *ConfigWindow::buildFontsIconsTab()
{
    auto *page = new QWidget(this);
    auto *form = new QFormLayout(page);

    auto addFontRow = [&](const QString &label, QLineEdit *&edit) {
        auto *row = new QHBoxLayout();
        edit = new QLineEdit(page);
        auto *btn = new QPushButton(QStringLiteral("Choose..."), page);
        connect(btn, &QPushButton::clicked, this, [this, edit, label]() { pickFont(edit, label); });
        row->addWidget(edit, 1);
        row->addWidget(btn);
        form->addRow(label, row);
    };

    addFontRow(QStringLiteral("General UI Font:"), m_generalFontEdit);
    addFontRow(QStringLiteral("Monospace Font:"), m_fixedFontEdit);
    addFontRow(QStringLiteral("Menu Font:"), m_menuFontEdit);
    addFontRow(QStringLiteral("Small Font:"), m_smallFontEdit);

    m_iconThemeEdit = new QLineEdit(page);
    m_iconThemeEdit->setPlaceholderText(QStringLiteral("e.g. Fluent-dark, breeze-dark, Papirus"));
    form->addRow(QStringLiteral("Icon Theme:"), m_iconThemeEdit);

    m_iconFallbackEdit = new QLineEdit(page);
    form->addRow(QStringLiteral("Fallback Icon Theme:"), m_iconFallbackEdit);

    m_cursorThemeEdit = new QLineEdit(page);
    m_cursorThemeEdit->setPlaceholderText(QStringLiteral("e.g. breeze_cursors, Bibata-Modern-Classic"));
    form->addRow(QStringLiteral("Cursor Theme:"), m_cursorThemeEdit);

    m_cursorSizeSpin = new QSpinBox(page);
    m_cursorSizeSpin->setRange(16, 64);
    m_cursorSizeSpin->setSuffix(QStringLiteral(" px"));
    form->addRow(QStringLiteral("Cursor Size:"), m_cursorSizeSpin);

    return page;
}

QWidget *ConfigWindow::buildInterfaceTab()
{
    auto *page = new QWidget(this);
    auto *form = new QFormLayout(page);

    m_wheelLinesSpin = new QSpinBox(page);
    m_wheelLinesSpin->setRange(1, 20);
    form->addRow(QStringLiteral("Wheel Scroll Lines:"), m_wheelLinesSpin);

    m_menuIconsCheck = new QCheckBox(QStringLiteral("Show icons in menus"), page);
    m_dialogIconsCheck = new QCheckBox(QStringLiteral("Show icons on dialog buttons"), page);
    m_hoverEffectCheck = new QCheckBox(QStringLiteral("Enable hover highlight effect"), page);
    form->addRow(m_menuIconsCheck);
    form->addRow(m_dialogIconsCheck);
    form->addRow(m_hoverEffectCheck);

    auto *animBox = new QGroupBox(QStringLiteral("Micro-Animations & Accessibility"), page);
    auto *animForm = new QFormLayout(animBox);

    m_enableAnimsCheck = new QCheckBox(QStringLiteral("Enable zero-idle-cost hover/focus transitions"), animBox);
    m_animDurationSpin = new QSpinBox(animBox);
    m_animDurationSpin->setRange(0, 400);
    m_animDurationSpin->setSingleStep(15);
    m_animDurationSpin->setSuffix(QStringLiteral(" ms"));
    m_reducedMotionCheck = new QCheckBox(QStringLiteral("Prefer reduced motion (Qt 6.12+ & disables transitions)"), animBox);
    m_highContrastCheck = new QCheckBox(QStringLiteral("Prefer high contrast (Qt 6.10+)"), animBox);

    animForm->addRow(m_enableAnimsCheck);
    animForm->addRow(QStringLiteral("Transition Duration:"), m_animDurationSpin);
    animForm->addRow(m_reducedMotionCheck);
    animForm->addRow(m_highContrastCheck);
    form->addRow(animBox);

    return page;
}

QWidget *ConfigWindow::buildPreviewPanel()
{
    m_previewBox = new QGroupBox(QStringLiteral("Live Kute v2 Preview"), this);
    m_previewBox->setAutoFillBackground(true);
    auto *lay = new QVBoxLayout(m_previewBox);

    auto *edit = new QLineEdit(QStringLiteral("Crisp 1.25x Wayland Typography"), m_previewBox);
    lay->addWidget(edit);

    auto *combo = new QComboBox(m_previewBox);
    combo->addItems({QStringLiteral("Osaka Jade"), QStringLiteral("Breeze Dark"), QStringLiteral("Kute Light")});
    lay->addWidget(combo);

    auto *spinRow = new QHBoxLayout();
    auto *spin = new QSpinBox(m_previewBox);
    spin->setRange(0, 100);
    spin->setValue(42);
    auto *dial = new QDial(m_previewBox);
    dial->setRange(0, 100);
    dial->setValue(42);
    dial->setFixedSize(44, 44);
    connect(dial, &QDial::valueChanged, spin, &QSpinBox::setValue);
    connect(spin, qOverload<int>(&QSpinBox::valueChanged), dial, &QDial::setValue);
    spinRow->addWidget(spin, 1);
    spinRow->addWidget(dial);
    lay->addLayout(spinRow);

    auto *btnRow = new QHBoxLayout();
    auto *normalBtn = new QPushButton(QStringLiteral("Standard"), m_previewBox);
    auto *defaultBtn = new QPushButton(QStringLiteral("Primary Action"), m_previewBox);
    defaultBtn->setDefault(true);
    btnRow->addWidget(normalBtn);
    btnRow->addWidget(defaultBtn);
    lay->addLayout(btnRow);

    auto *chk = new QCheckBox(QStringLiteral("Window-anchored seamless texture"), m_previewBox);
    chk->setChecked(true);
    lay->addWidget(chk);

    auto *rad = new QRadioButton(QStringLiteral("Wayland blur + KDE ColorScheme"), m_previewBox);
    rad->setChecked(true);
    lay->addWidget(rad);

    auto *slider = new QSlider(Qt::Horizontal, m_previewBox);
    slider->setRange(0, 100);
    slider->setValue(68);
    lay->addWidget(slider);

    auto *prog = new QProgressBar(m_previewBox);
    prog->setValue(68);
    connect(slider, &QSlider::valueChanged, prog, &QProgressBar::setValue);
    lay->addWidget(prog);

    lay->addStretch(1);
    return m_previewBox;
}

void ConfigWindow::loadProfileIntoUi(const TextureProfile &profile)
{
    m_texTypeCombo->setCurrentIndex(m_texTypeCombo->findData(int(profile.type)));
    m_texPathEdit->setText(profile.customImagePath);
    m_texTilingCombo->setCurrentIndex(m_texTilingCombo->findData(int(profile.tiling)));
    m_texBlendCombo->setCurrentIndex(m_texBlendCombo->findData(int(profile.blend)));
    m_texOpacitySlider->setValue(qRound(profile.opacity * 100.0));
    m_texOpacityLabel->setText(QString::number(m_texOpacitySlider->value()) + QLatin1Char('%'));
    m_texScaleSpin->setValue(profile.scale);
}

TextureProfile ConfigWindow::collectProfileFromUi() const
{
    TextureProfile p;
    p.type = static_cast<TextureType>(m_texTypeCombo->currentData().toInt());
    p.customImagePath = m_texPathEdit->text().trimmed();
    p.tiling = static_cast<TextureTiling>(m_texTilingCombo->currentData().toInt());
    p.blend = static_cast<TextureBlend>(m_texBlendCombo->currentData().toInt());
    p.opacity = m_texOpacitySlider->value() / 100.0;
    p.scale = m_texScaleSpin->value();
    return p;
}

void ConfigWindow::onSurfaceTargetChanged(int index)
{
    // Persist edits made to the previous target in m_settings
    const TextureProfile edited = collectProfileFromUi();
    if (m_activeSurfaceTarget == 0) {
        m_settings.texture.type = edited.type;
        m_settings.texture.customImagePath = edited.customImagePath;
        m_settings.texture.tiling = edited.tiling;
        m_settings.texture.blend = edited.blend;
        m_settings.texture.opacity = edited.opacity;
        m_settings.texture.scale = edited.scale;
    } else if (m_surfaceOverrideCheck->isChecked()) {
        m_settings.texture.surfaceOverrides.insert(m_activeSurfaceTarget, edited);
    } else {
        m_settings.texture.surfaceOverrides.remove(m_activeSurfaceTarget);
    }

    m_activeSurfaceTarget = m_surfaceTargetCombo->itemData(index).toUInt();
    if (m_activeSurfaceTarget == 0) {
        m_surfaceOverrideCheck->setChecked(false);
        m_surfaceOverrideCheck->setEnabled(false);
        TextureProfile globalProf;
        globalProf.type = m_settings.texture.type;
        globalProf.customImagePath = m_settings.texture.customImagePath;
        globalProf.tiling = m_settings.texture.tiling;
        globalProf.blend = m_settings.texture.blend;
        globalProf.opacity = m_settings.texture.opacity;
        globalProf.scale = m_settings.texture.scale;
        loadProfileIntoUi(globalProf);
    } else {
        m_surfaceOverrideCheck->setEnabled(true);
        const bool hasOverride = m_settings.texture.surfaceOverrides.contains(m_activeSurfaceTarget);
        m_surfaceOverrideCheck->setChecked(hasOverride);
        loadProfileIntoUi(m_settings.texture.profileForSurface(static_cast<TextureSurfaceFlag>(m_activeSurfaceTarget)));
    }
}

void ConfigWindow::loadIntoUi()
{
    m_settings = Config::load();
    m_activeSurfaceTarget = 0;
    m_surfaceTargetCombo->setCurrentIndex(0);
    m_surfaceOverrideCheck->setChecked(false);
    m_surfaceOverrideCheck->setEnabled(false);

    m_styleCombo->setCurrentText(m_settings.style);
    m_customPaletteCheck->setChecked(m_settings.customPalette);
    const int schemeIdx = m_schemeCombo->findData(m_settings.colorSchemePath);
    m_schemeCombo->setCurrentIndex(schemeIdx >= 0 ? schemeIdx : 0);
    m_colorSchemePrefCombo->setCurrentIndex(
        m_colorSchemePrefCombo->findData(int(m_settings.colorSchemePreference)));
    m_dialogsCombo->setCurrentText(m_settings.standardDialogs);
    m_quickStyleCombo->setCurrentText(m_settings.quickControlsStyle);
    m_preferUnionCheck->setChecked(m_settings.preferPlasmaUnion);
    m_syncKdeCheck->setChecked(m_settings.syncKdeGlobals);

    TextureProfile globalProf;
    globalProf.type = m_settings.texture.type;
    globalProf.customImagePath = m_settings.texture.customImagePath;
    globalProf.tiling = m_settings.texture.tiling;
    globalProf.blend = m_settings.texture.blend;
    globalProf.opacity = m_settings.texture.opacity;
    globalProf.scale = m_settings.texture.scale;
    loadProfileIntoUi(globalProf);

    m_cornerRadiusSpin->setValue(m_settings.texture.cornerRadius);
    m_borderContrastSpin->setValue(m_settings.texture.borderContrast);
    m_sheenSpin->setValue(m_settings.texture.sheenStrength);

    m_surfWindowCheck->setChecked(m_settings.texture.surfaceMask & SurfaceWindow);
    m_surfControlsCheck->setChecked(m_settings.texture.surfaceMask & SurfaceControls);
    m_surfMenusCheck->setChecked(m_settings.texture.surfaceMask & SurfaceMenus);
    m_surfToolbarsCheck->setChecked(m_settings.texture.surfaceMask & SurfaceToolbars);
    m_surfInputsCheck->setChecked(m_settings.texture.surfaceMask & SurfaceInputs);
    m_windowAnchoredCheck->setChecked(m_settings.texture.windowAnchoredTiling);
    m_flatToolbarsCheck->setChecked(m_settings.texture.flatToolbars);
    m_slimScrollBarsCheck->setChecked(m_settings.texture.slimScrollBars);

    m_blurMenusCheck->setChecked(m_settings.texture.blurBehindMenus);
    m_menuOpacitySpin->setValue(m_settings.texture.menuOpacity);
    m_blurWindowsCheck->setChecked(m_settings.texture.blurBehindWindows);
    m_windowOpacitySpin->setValue(m_settings.texture.windowOpacity);

    m_generalFontEdit->setText(m_settings.generalFont);
    m_fixedFontEdit->setText(m_settings.fixedFont);
    m_menuFontEdit->setText(m_settings.menuFont);
    m_smallFontEdit->setText(m_settings.smallFont);
    m_iconThemeEdit->setText(m_settings.iconTheme);
    m_iconFallbackEdit->setText(m_settings.iconFallbackTheme);
    m_cursorThemeEdit->setText(m_settings.cursorTheme);
    m_cursorSizeSpin->setValue(m_settings.cursorSize);

    m_wheelLinesSpin->setValue(m_settings.wheelScrollLines);
    m_menuIconsCheck->setChecked(m_settings.menusHaveIcons);
    m_dialogIconsCheck->setChecked(m_settings.dialogButtonsHaveIcons);
    m_hoverEffectCheck->setChecked(m_settings.hoverEffect);
    m_enableAnimsCheck->setChecked(m_settings.texture.enableAnimations);
    m_animDurationSpin->setValue(m_settings.texture.animationDurationMs);
    m_reducedMotionCheck->setChecked(m_settings.reducedMotion);
    m_highContrastCheck->setChecked(m_settings.highContrast);
}

ThemeSettings ConfigWindow::collectFromUi() const
{
    ThemeSettings s = m_settings;
    s.style = m_styleCombo->currentText();
    s.customPalette = m_customPaletteCheck->isChecked();
    s.colorSchemePath = m_schemeCombo->currentData().toString();
    s.colorSchemePreference = static_cast<ColorSchemePreference>(m_colorSchemePrefCombo->currentData().toInt());
    s.standardDialogs = m_dialogsCombo->currentText();
    s.quickControlsStyle = m_quickStyleCombo->currentText().trimmed();
    s.preferPlasmaUnion = m_preferUnionCheck->isChecked();
    s.syncKdeGlobals = m_syncKdeCheck->isChecked();

    const TextureProfile currentProf = collectProfileFromUi();
    if (m_activeSurfaceTarget == 0) {
        s.texture.type = currentProf.type;
        s.texture.customImagePath = currentProf.customImagePath;
        s.texture.tiling = currentProf.tiling;
        s.texture.blend = currentProf.blend;
        s.texture.opacity = currentProf.opacity;
        s.texture.scale = currentProf.scale;
    } else if (m_surfaceOverrideCheck->isChecked()) {
        s.texture.surfaceOverrides.insert(m_activeSurfaceTarget, currentProf);
    } else {
        s.texture.surfaceOverrides.remove(m_activeSurfaceTarget);
    }

    s.texture.cornerRadius = m_cornerRadiusSpin->value();
    s.texture.borderContrast = m_borderContrastSpin->value();
    s.texture.sheenStrength = m_sheenSpin->value();

    unsigned int mask = SurfaceNone;
    if (m_surfWindowCheck->isChecked()) mask |= SurfaceWindow;
    if (m_surfControlsCheck->isChecked()) mask |= SurfaceControls;
    if (m_surfMenusCheck->isChecked()) mask |= SurfaceMenus;
    if (m_surfToolbarsCheck->isChecked()) mask |= SurfaceToolbars;
    if (m_surfInputsCheck->isChecked()) mask |= SurfaceInputs;
    s.texture.surfaceMask = mask;
    s.texture.windowAnchoredTiling = m_windowAnchoredCheck->isChecked();
    s.texture.flatToolbars = m_flatToolbarsCheck->isChecked();
    s.texture.slimScrollBars = m_slimScrollBarsCheck->isChecked();

    s.texture.blurBehindMenus = m_blurMenusCheck->isChecked();
    s.texture.menuOpacity = m_menuOpacitySpin->value();
    s.texture.blurBehindWindows = m_blurWindowsCheck->isChecked();
    s.texture.windowOpacity = m_windowOpacitySpin->value();

    s.generalFont = m_generalFontEdit->text().trimmed();
    s.fixedFont = m_fixedFontEdit->text().trimmed();
    s.menuFont = m_menuFontEdit->text().trimmed();
    s.smallFont = m_smallFontEdit->text().trimmed();
    s.iconTheme = m_iconThemeEdit->text().trimmed();
    s.iconFallbackTheme = m_iconFallbackEdit->text().trimmed();
    s.cursorTheme = m_cursorThemeEdit->text().trimmed();
    s.cursorSize = m_cursorSizeSpin->value();

    s.wheelScrollLines = m_wheelLinesSpin->value();
    s.menusHaveIcons = m_menuIconsCheck->isChecked();
    s.dialogButtonsHaveIcons = m_dialogIconsCheck->isChecked();
    s.hoverEffect = m_hoverEffectCheck->isChecked();
    s.texture.enableAnimations = m_enableAnimsCheck->isChecked();
    s.texture.animationDurationMs = m_animDurationSpin->value();
    s.reducedMotion = m_reducedMotionCheck->isChecked();
    s.highContrast = m_highContrastCheck->isChecked();

    return s;
}

void ConfigWindow::applyAndSave()
{
    m_settings = collectFromUi();
    const bool saved = Config::save(m_settings);
    if (m_settings.syncKdeGlobals) {
        KdeColorScheme::syncToKdeGlobals(m_settings);
    }
    Config::reloadStyleInstances();
    updateLivePreview();
    statusBar()->showMessage(
        saved ? QStringLiteral("Saved v2 configuration & triggered live reload.")
              : QStringLiteral("Failed to write configuration file."),
        3000
    );
}

void ConfigWindow::updateLivePreview()
{
    if (!m_previewBox) {
        return;
    }
    const ThemeSettings s = collectFromUi();
    if (s.customPalette && !s.colorSchemePath.isEmpty()) {
        if (const auto pal = KdeColorScheme::loadPalette(s.colorSchemePath)) {
            m_previewBox->setPalette(*pal);
        }
    }
    m_previewBox->update();
}

void ConfigWindow::browseCustomTexture()
{
    const QString file = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("Select Texture Image or Palette-Aware SVG"),
        QString(),
        QStringLiteral("Textures (*.png *.svg *.jpg *.jpeg *.webp);;All Files (*)")
    );
    if (!file.isEmpty()) {
        m_texPathEdit->setText(file);
        m_texTypeCombo->setCurrentIndex(m_texTypeCombo->findData(int(TextureType::CustomImage)));
        updateLivePreview();
    }
}

void ConfigWindow::pickFont(QLineEdit *target, const QString &title)
{
    QFont initial = qApp->font();
    if (!target->text().isEmpty()) {
        initial.fromString(target->text());
    }
    bool ok = false;
    QFont chosen = QFontDialog::getFont(&ok, initial, this, title);
    if (!ok) {
        return;
    }
    if (chosen.weight() == QFont::Normal
        && (chosen.styleName() == QStringLiteral("Regular")
            || chosen.styleName() == QStringLiteral("Normal")
            || chosen.styleName() == QStringLiteral("Book")
            || chosen.styleName() == QStringLiteral("Roman"))) {
        chosen.setStyleName(QString());
    }
    target->setText(chosen.toString());
}

} // namespace Kute
