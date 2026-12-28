#include "configwindow.h"
#include "gtksettings.h"
#include "kdecolorscheme.h"
#include "kutestyle.h"

#include <QApplication>
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDial>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDialog>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QSplitter>
#include <QStatusBar>
#include <QStyleFactory>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>

namespace Kute {

namespace {

void applyStyleRecursively(QWidget *root, QStyle *style)
{
    if (!root || !style) {
        return;
    }
    root->setStyle(style);
    const auto children = root->findChildren<QWidget *>();
    for (QWidget *child : children) {
        child->setStyle(style);
    }
}

void applyPaletteRecursively(QWidget *root, const QPalette &pal)
{
    if (!root) {
        return;
    }
    root->setPalette(pal);
    const auto children = root->findChildren<QWidget *>();
    for (QWidget *child : children) {
        child->setPalette(pal);
    }
}

QIcon previewIcon(const QString &themeName, QStyle::StandardPixmap fallback, QStyle *style)
{
    QIcon ic = QIcon::fromTheme(themeName);
    if (!ic.isNull()) {
        return ic;
    }
    return style ? style->standardIcon(fallback) : QApplication::style()->standardIcon(fallback);
}

QString findBundledScheme(const QString &fileName)
{
    for (const QString &dir : Config::colorSchemeSearchPaths()) {
        const QString candidate = dir + QLatin1Char('/') + fileName;
        if (QFileInfo::exists(candidate)) {
            return QFileInfo(candidate).canonicalFilePath();
        }
    }
    return {};
}

} // namespace

ConfigWindow::ConfigWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_previewStyle(std::make_unique<KuteStyle>())
{
    setWindowTitle(QStringLiteral("Kute Configuration (v%1)").arg(QStringLiteral(KUTE_VERSION)));
    resize(1180, 780);

    auto *central = new QWidget(this);
    auto *rootLayout = new QVBoxLayout(central);

    auto *splitter = new QSplitter(Qt::Horizontal, central);
    auto *tabs = new QTabWidget(splitter);
    tabs->addTab(buildAppearanceTab(), QStringLiteral("Appearance && KDE"));
    tabs->addTab(buildTextureTab(), QStringLiteral("Texture && Blur"));
    tabs->addTab(buildFontsIconsTab(), QStringLiteral("Fonts && Icons"));
    tabs->addTab(buildInterfaceTab(), QStringLiteral("Interface && Motion"));
    tabs->addTab(buildGtkTab(), QStringLiteral("GTK Theme && Sync"));

    splitter->addWidget(tabs);
    splitter->addWidget(buildPreviewPanel());
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 3);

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

ConfigWindow::~ConfigWindow()
{
    // Detach preview widgets from m_previewStyle before unique_ptr destroys it
    if (m_previewBox) {
        applyStyleRecursively(m_previewBox, qApp->style());
    }
}

QWidget *ConfigWindow::buildAppearanceTab()
{
    auto *page = new QWidget(this);
    auto *form = new QFormLayout(page);

    auto *presetRow = new QHBoxLayout();
    auto addPresetBtn = [&](const QString &label, const QString &key) {
        auto *btn = new QPushButton(label, page);
        connect(btn, &QPushButton::clicked, this, [this, key]() { applyQuickPreset(key); });
        presetRow->addWidget(btn);
    };
    addPresetBtn(QStringLiteral("Kute Dark"), QStringLiteral("kute-dark"));
    addPresetBtn(QStringLiteral("Kute Light"), QStringLiteral("kute-light"));
    addPresetBtn(QStringLiteral("Osaka Jade"), QStringLiteral("osaka-jade-metal"));
    addPresetBtn(QStringLiteral("Frosted"), QStringLiteral("frosted-minimal"));
    form->addRow(QStringLiteral("Quick Presets:"), presetRow);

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

    auto *accentRow = new QHBoxLayout();
    m_accentColorBtn = new QPushButton(QStringLiteral("Scheme Default"), page);
    m_accentResetBtn = new QPushButton(QStringLiteral("Reset"), page);
    connect(m_accentColorBtn, &QPushButton::clicked, this, &ConfigWindow::pickAccentColor);
    connect(m_accentResetBtn, &QPushButton::clicked, this, [this]() {
        m_accentOverride.clear();
        refreshAccentButton();
        updateLivePreview();
    });
    accentRow->addWidget(m_accentColorBtn, 1);
    accentRow->addWidget(m_accentResetBtn);
    form->addRow(QStringLiteral("Accent Override:"), accentRow);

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
    auto *browseBtn = new QPushButton(QStringLiteral("..."), page);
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

    m_scrollbarRadiusSpin = new QSpinBox(page);
    m_scrollbarRadiusSpin->setRange(0, 16);
    m_scrollbarRadiusSpin->setSuffix(QStringLiteral(" px"));
    form->addRow(QStringLiteral("Scrollbar Thumb Radius:"), m_scrollbarRadiusSpin);

    m_borderContrastSpin = new QDoubleSpinBox(page);
    m_borderContrastSpin->setRange(0.4, 2.0);
    m_borderContrastSpin->setSingleStep(0.1);
    form->addRow(QStringLiteral("Border Contrast:"), m_borderContrastSpin);

    m_sheenSpin = new QDoubleSpinBox(page);
    m_sheenSpin->setRange(0.0, 0.30);
    m_sheenSpin->setSingleStep(0.02);
    form->addRow(QStringLiteral("Specular Sheen:"), m_sheenSpin);

    m_surfaceTintSpin = new QDoubleSpinBox(page);
    m_surfaceTintSpin->setRange(0.0, 0.12);
    m_surfaceTintSpin->setSingleStep(0.01);
    m_surfaceTintSpin->setDecimals(3);
    form->addRow(QStringLiteral("Base Surface Accent Tint:"), m_surfaceTintSpin);

    m_selectionOpacitySpin = new QDoubleSpinBox(page);
    m_selectionOpacitySpin->setRange(0.25, 1.00);
    m_selectionOpacitySpin->setSingleStep(0.05);
    m_selectionOpacitySpin->setDecimals(2);
    m_selectionOpacitySpin->setToolTip(QStringLiteral("Opacity of selection highlights in item views (e.g. Dolphin folders), lists, and menus."));
    form->addRow(QStringLiteral("Selection Opacity:"), m_selectionOpacitySpin);

    auto *matRow = new QHBoxLayout();
    m_wellShadowsCheck = new QCheckBox(QStringLiteral("Sunken Well Inner Shadows"), page);
    m_pointerGlowCheck = new QCheckBox(QStringLiteral("Pointer-Lit Hover Highlight"), page);
    matRow->addWidget(m_wellShadowsCheck);
    matRow->addWidget(m_pointerGlowCheck);
    matRow->addStretch();
    form->addRow(QStringLiteral("Surface & Sculpting:"), matRow);

    auto *gradRow = new QHBoxLayout();
    m_gradientModeCombo = new QComboBox(page);
    m_gradientModeCombo->addItem(QStringLiteral("None (Flat Solid)"), int(GradientFillMode::None));
    m_gradientModeCombo->addItem(QStringLiteral("Vertical (Top -> Bottom)"), int(GradientFillMode::Vertical));
    m_gradientModeCombo->addItem(QStringLiteral("Horizontal (Left -> Right)"), int(GradientFillMode::Horizontal));
    m_gradientModeCombo->addItem(QStringLiteral("Diagonal"), int(GradientFillMode::Diagonal));
    m_gradientModeCombo->addItem(QStringLiteral("Radial (Ambient Lift)"), int(GradientFillMode::Radial));
    m_gradientStrengthSpin = new QDoubleSpinBox(page);
    m_gradientStrengthSpin->setRange(0.0, 0.30);
    m_gradientStrengthSpin->setSingleStep(0.02);
    m_gradientStrengthSpin->setPrefix(QStringLiteral("Strength: "));
    gradRow->addWidget(m_gradientModeCombo, 1);
    gradRow->addWidget(m_gradientStrengthSpin);
    form->addRow(QStringLiteral("Gradient Fill:"), gradRow);

    auto *seaRow = new QHBoxLayout();
    m_seasonalEffectCombo = new QComboBox(page);
    m_seasonalEffectCombo->addItem(QStringLiteral("None (Standard Clean)"), int(SeasonalEffect::None));
    m_seasonalEffectCombo->addItem(QStringLiteral("Winter Frost (Snow Cap + Edge Crystals)"), int(SeasonalEffect::WinterFrost));
    m_seasonalIntensitySpin = new QDoubleSpinBox(page);
    m_seasonalIntensitySpin->setRange(0.20, 1.20);
    m_seasonalIntensitySpin->setSingleStep(0.10);
    m_seasonalIntensitySpin->setPrefix(QStringLiteral("Intensity: "));
    seaRow->addWidget(m_seasonalEffectCombo, 1);
    seaRow->addWidget(m_seasonalIntensitySpin);
    form->addRow(QStringLiteral("Seasonal Edge Effect:"), seaRow);

    auto *seaOpts = new QHBoxLayout();
    m_seasonalSnowCapCheck = new QCheckBox(QStringLiteral("Show Snow Cap Rim"), page);
    m_seasonalCornerFrostCheck = new QCheckBox(QStringLiteral("Show Corner Frost Crystals"), page);
    seaOpts->addWidget(m_seasonalSnowCapCheck);
    seaOpts->addWidget(m_seasonalCornerFrostCheck);
    seaOpts->addStretch();
    form->addRow(QString(), seaOpts);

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
    connect(m_surfaceOverrideCheck, &QCheckBox::toggled, this, &ConfigWindow::updateLivePreview);
    connect(m_texOpacitySlider, &QSlider::valueChanged, this, [this](int v) {
        m_texOpacityLabel->setText(QString::number(v) + QLatin1Char('%'));
        updateLivePreview();
    });
    connect(m_texTypeCombo, &QComboBox::currentIndexChanged, this, &ConfigWindow::updateLivePreview);
    connect(m_texBlendCombo, &QComboBox::currentIndexChanged, this, &ConfigWindow::updateLivePreview);
    connect(m_gradientModeCombo, &QComboBox::currentIndexChanged, this, &ConfigWindow::updateLivePreview);
    connect(m_gradientStrengthSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ConfigWindow::updateLivePreview);
    connect(m_seasonalEffectCombo, &QComboBox::currentIndexChanged, this, &ConfigWindow::updateLivePreview);
    connect(m_seasonalIntensitySpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, &ConfigWindow::updateLivePreview);
    connect(m_seasonalSnowCapCheck, &QCheckBox::toggled, this, &ConfigWindow::updateLivePreview);
    connect(m_seasonalCornerFrostCheck, &QCheckBox::toggled, this, &ConfigWindow::updateLivePreview);
    connect(m_texTilingCombo, &QComboBox::currentIndexChanged, this, &ConfigWindow::updateLivePreview);
    connect(m_texScaleSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, &ConfigWindow::updateLivePreview);
    connect(m_cornerRadiusSpin, &QSpinBox::valueChanged, this, &ConfigWindow::updateLivePreview);
    connect(m_scrollbarRadiusSpin, &QSpinBox::valueChanged, this, &ConfigWindow::updateLivePreview);
    connect(m_borderContrastSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, &ConfigWindow::updateLivePreview);
    connect(m_sheenSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, &ConfigWindow::updateLivePreview);
    connect(m_surfaceTintSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, &ConfigWindow::updateLivePreview);
    connect(m_selectionOpacitySpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, &ConfigWindow::updateLivePreview);
    connect(m_wellShadowsCheck, &QCheckBox::toggled, this, &ConfigWindow::updateLivePreview);
    connect(m_pointerGlowCheck, &QCheckBox::toggled, this, &ConfigWindow::updateLivePreview);
    connect(m_surfWindowCheck, &QCheckBox::toggled, this, &ConfigWindow::updateLivePreview);
    connect(m_surfControlsCheck, &QCheckBox::toggled, this, &ConfigWindow::updateLivePreview);
    connect(m_surfMenusCheck, &QCheckBox::toggled, this, &ConfigWindow::updateLivePreview);
    connect(m_surfToolbarsCheck, &QCheckBox::toggled, this, &ConfigWindow::updateLivePreview);
    connect(m_surfInputsCheck, &QCheckBox::toggled, this, &ConfigWindow::updateLivePreview);
    connect(m_windowAnchoredCheck, &QCheckBox::toggled, this, &ConfigWindow::updateLivePreview);
    connect(m_flatToolbarsCheck, &QCheckBox::toggled, this, &ConfigWindow::updateLivePreview);
    connect(m_slimScrollBarsCheck, &QCheckBox::toggled, this, &ConfigWindow::updateLivePreview);

    scroll->setWidget(page);
    return scroll;
}

QWidget *ConfigWindow::buildFontsIconsTab()
{
    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto *page = new QWidget(scroll);
    auto *form = new QFormLayout(page);

    m_overrideFontsCheck = new QCheckBox(
        QStringLiteral("Override system/Fontconfig fonts (uncheck to leave desktop fonts untouched)"), page);
    form->addRow(QString(), m_overrideFontsCheck);

    auto addFontRow = [&](const QString &label, QLineEdit *&edit) {
        auto *row = new QHBoxLayout();
        edit = new QLineEdit(page);
        auto *btn = new QPushButton(QStringLiteral("Choose..."), page);
        connect(btn, &QPushButton::clicked, this, [this, edit, label]() { pickFont(edit, label); });
        connect(m_overrideFontsCheck, &QCheckBox::toggled, edit, &QWidget::setEnabled);
        connect(m_overrideFontsCheck, &QCheckBox::toggled, btn, &QWidget::setEnabled);
        row->addWidget(edit, 1);
        row->addWidget(btn);
        form->addRow(label, row);
    };

    addFontRow(QStringLiteral("General UI Font:"), m_generalFontEdit);
    addFontRow(QStringLiteral("Monospace Font:"), m_fixedFontEdit);
    addFontRow(QStringLiteral("Serif Font:"), m_serifFontEdit);
    addFontRow(QStringLiteral("Menu Font:"), m_menuFontEdit);
    addFontRow(QStringLiteral("Small Font:"), m_smallFontEdit);

    auto *fcBox = new QGroupBox(QStringLiteral("Font Rendering (Fontconfig)"), page);
    auto *fcForm = new QFormLayout(fcBox);

    m_fontAntialiasCheck = new QCheckBox(QStringLiteral("Enable antialiasing"), fcBox);
    fcForm->addRow(m_fontAntialiasCheck);

    m_fontHintingCombo = new QComboBox(fcBox);
    m_fontHintingCombo->addItem(QStringLiteral("System Default"), QString());
    m_fontHintingCombo->addItem(QStringLiteral("None (hintnone)"), QStringLiteral("hintnone"));
    m_fontHintingCombo->addItem(QStringLiteral("Slight (hintslight)"), QStringLiteral("hintslight"));
    m_fontHintingCombo->addItem(QStringLiteral("Medium (hintmedium)"), QStringLiteral("hintmedium"));
    m_fontHintingCombo->addItem(QStringLiteral("Full (hintfull)"), QStringLiteral("hintfull"));
    fcForm->addRow(QStringLiteral("Hinting Style:"), m_fontHintingCombo);

    m_fontSubpixelCombo = new QComboBox(fcBox);
    m_fontSubpixelCombo->addItem(QStringLiteral("System Default"), QString());
    m_fontSubpixelCombo->addItem(QStringLiteral("None (Grayscale)"), QStringLiteral("none"));
    m_fontSubpixelCombo->addItem(QStringLiteral("RGB"), QStringLiteral("rgb"));
    m_fontSubpixelCombo->addItem(QStringLiteral("BGR"), QStringLiteral("bgr"));
    m_fontSubpixelCombo->addItem(QStringLiteral("V-RGB"), QStringLiteral("vrgb"));
    m_fontSubpixelCombo->addItem(QStringLiteral("V-BGR"), QStringLiteral("vbgr"));
    fcForm->addRow(QStringLiteral("Subpixel Rendering (RGBA):"), m_fontSubpixelCombo);

    m_fontDpiSpin = new QSpinBox(fcBox);
    m_fontDpiSpin->setRange(0, 240);
    m_fontDpiSpin->setSpecialValueText(QStringLiteral("Auto / System"));
    m_fontDpiSpin->setSuffix(QStringLiteral(" DPI"));
    fcForm->addRow(QStringLiteral("Force Font DPI:"), m_fontDpiSpin);

    m_fontLiftMediumCheck = new QCheckBox(
        QStringLiteral("Lift Regular (400) to Medium (500) for general font (fractional scaling)"), fcBox);
    fcForm->addRow(m_fontLiftMediumCheck);

    auto *fcWriteRow = new QHBoxLayout();
    m_syncFontconfigCheck = new QCheckBox(
        QStringLiteral("Write ~/.config/fontconfig/fonts.conf on Apply"), fcBox);
    auto *writeFcNowBtn = new QPushButton(QStringLiteral("Write Fontconfig Now"), fcBox);
    connect(writeFcNowBtn, &QPushButton::clicked, this, [this]() {
        ThemeSettings s = collectFromUi();
        s.syncFontconfig = true;
        m_syncFontconfigCheck->setChecked(true);
        const bool ok = Config::syncFontconfig(s, true, true);
        if (statusBar()) {
            statusBar()->showMessage(
                ok ? QStringLiteral("Wrote %1 and refreshed fc-cache.").arg(Config::fontconfigFile())
                   : QStringLiteral("Failed to write %1.").arg(Config::fontconfigFile()),
                4500);
        }
    });
    fcWriteRow->addWidget(m_syncFontconfigCheck, 1);
    fcWriteRow->addWidget(writeFcNowBtn);
    fcForm->addRow(fcWriteRow);

    form->addRow(fcBox);

    const QStringList iconThemes = Config::discoverIconThemes();
    m_iconThemeCombo = new QComboBox(page);
    m_iconThemeCombo->setEditable(true);
    m_iconThemeCombo->addItem(QString());
    m_iconThemeCombo->addItems(iconThemes);
    m_iconThemeCombo->lineEdit()->setPlaceholderText(QStringLiteral("System default (e.g. breeze-dark, Papirus)"));
    form->addRow(QStringLiteral("Icon Theme:"), m_iconThemeCombo);

    m_iconFallbackCombo = new QComboBox(page);
    m_iconFallbackCombo->setEditable(true);
    m_iconFallbackCombo->addItem(QStringLiteral("breeze"));
    m_iconFallbackCombo->addItem(QStringLiteral("breeze-dark"));
    for (const QString &t : iconThemes) {
        if (m_iconFallbackCombo->findText(t) < 0) {
            m_iconFallbackCombo->addItem(t);
        }
    }
    form->addRow(QStringLiteral("Fallback Icon Theme:"), m_iconFallbackCombo);

    const QStringList cursorThemes = Config::discoverCursorThemes();
    m_cursorThemeCombo = new QComboBox(page);
    m_cursorThemeCombo->setEditable(true);
    m_cursorThemeCombo->addItem(QString());
    m_cursorThemeCombo->addItems(cursorThemes);
    m_cursorThemeCombo->lineEdit()->setPlaceholderText(QStringLiteral("System default (e.g. breeze_cursors, Bibata)"));
    form->addRow(QStringLiteral("Cursor Theme:"), m_cursorThemeCombo);

    m_cursorSizeSpin = new QSpinBox(page);
    m_cursorSizeSpin->setRange(16, 64);
    m_cursorSizeSpin->setSuffix(QStringLiteral(" px"));
    form->addRow(QStringLiteral("Cursor Size:"), m_cursorSizeSpin);

    scroll->setWidget(page);
    return scroll;
}

QWidget *ConfigWindow::buildGtkTab()
{
    auto *page = new QWidget(this);
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(16, 16, 16, 16);
    lay->setSpacing(12);

    auto *intro = new QLabel(
        QStringLiteral("Optional: manage GTK 2 / GTK 3 / GTK 4 settings, gsettings, xsettingsd, and dynamic "
                       "Kute color overrides natively without nwg-look. Disabled by default so Kute never "
                       "modifies your existing GTK setup unless you opt in below."),
        page);
    intro->setWordWrap(true);
    lay->addWidget(intro);

    auto *form = new QFormLayout();
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(10);

    m_gtkSyncCheck = new QCheckBox(QStringLiteral("Enable GTK sync (auto-apply colors, dark mode & font with Kute)"), page);
    form->addRow(QString(), m_gtkSyncCheck);

    m_gtkThemeCombo = new QComboBox(page);
    m_gtkThemeCombo->setEditable(true);
    m_gtkThemeCombo->addItems(GtkSettingsManager::discoverGtkThemes());
    form->addRow(QStringLiteral("GTK Theme:"), m_gtkThemeCombo);

    m_gtkIconThemeCombo = new QComboBox(page);
    m_gtkIconThemeCombo->setEditable(true);
    m_gtkIconThemeCombo->addItems(GtkSettingsManager::discoverIconThemes());
    form->addRow(QStringLiteral("GTK Icon Theme:"), m_gtkIconThemeCombo);

    m_gtkCursorThemeCombo = new QComboBox(page);
    m_gtkCursorThemeCombo->setEditable(true);
    m_gtkCursorThemeCombo->addItems(GtkSettingsManager::discoverCursorThemes());
    form->addRow(QStringLiteral("GTK Cursor Theme:"), m_gtkCursorThemeCombo);

    m_gtkCursorSizeSpin = new QSpinBox(page);
    m_gtkCursorSizeSpin->setRange(12, 96);
    m_gtkCursorSizeSpin->setSuffix(QStringLiteral(" px"));
    form->addRow(QStringLiteral("GTK Cursor Size:"), m_gtkCursorSizeSpin);

    m_gtkFontEdit = new QLineEdit(page);
    m_gtkFontEdit->setPlaceholderText(QStringLiteral("e.g. Sans 10"));
    form->addRow(QStringLiteral("GTK Font:"), m_gtkFontEdit);

    m_gtkPreferDarkCheck = new QCheckBox(QStringLiteral("Prefer dark GTK theme (color-scheme: prefer-dark)"), page);
    form->addRow(QString(), m_gtkPreferDarkCheck);

    m_gtkHintingCombo = new QComboBox(page);
    m_gtkHintingCombo->addItems({QStringLiteral("none"), QStringLiteral("slight"),
                                 QStringLiteral("medium"), QStringLiteral("full")});
    form->addRow(QStringLiteral("Font Hinting:"), m_gtkHintingCombo);

    m_gtkAntialiasCombo = new QComboBox(page);
    m_gtkAntialiasCombo->addItems({QStringLiteral("none"), QStringLiteral("grayscale"), QStringLiteral("rgba")});
    form->addRow(QStringLiteral("Font Antialiasing:"), m_gtkAntialiasCombo);

    m_gtkRgbaCombo = new QComboBox(page);
    m_gtkRgbaCombo->addItems({QStringLiteral("rgb"), QStringLiteral("bgr"),
                              QStringLiteral("vrgb"), QStringLiteral("vbgr")});
    form->addRow(QStringLiteral("Subpixel RGBA Order:"), m_gtkRgbaCombo);

    m_gtkTextScaleSpin = new QDoubleSpinBox(page);
    m_gtkTextScaleSpin->setRange(0.50, 3.00);
    m_gtkTextScaleSpin->setSingleStep(0.05);
    m_gtkTextScaleSpin->setDecimals(2);
    form->addRow(QStringLiteral("Text Scaling Factor:"), m_gtkTextScaleSpin);

    m_gtkEventSoundsCheck = new QCheckBox(QStringLiteral("Enable GTK event sounds"), page);
    form->addRow(QString(), m_gtkEventSoundsCheck);

    lay->addLayout(form);

    auto *applyRow = new QHBoxLayout();
    auto *applyBtn = new QPushButton(QStringLiteral("Apply GTK Settings Now"), page);
    connect(applyBtn, &QPushButton::clicked, this, &ConfigWindow::applyGtkNow);
    applyRow->addWidget(applyBtn);
    applyRow->addStretch();
    lay->addLayout(applyRow);
    lay->addStretch();
    return page;
}

void ConfigWindow::applyGtkNow()
{
    ThemeSettings s = collectFromUi();
    QPalette pal = palette();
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
        if (!s.generalFont.isEmpty()) {
            gtk.fontName = GtkSettingsManager::fontToGtkName(s.generalFont);
        }
    }
    const bool ok = GtkSettingsManager::applyAll(gtk, pal, isDark, s.texture.cornerRadius, s.texture.selectionOpacity, true);
    if (statusBar()) {
        statusBar()->showMessage(ok ? QStringLiteral("GTK 2/3/4 settings & kute-colors.css synced.")
                                    : QStringLiteral("Failed to write one or more GTK settings files."),
                                 4000);
    }
}

QWidget *ConfigWindow::buildInterfaceTab()
{
    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto *page = new QWidget(scroll);
    auto *form = new QFormLayout(page);

    m_densityCombo = new QComboBox(page);
    m_densityCombo->addItem(QStringLiteral("Compact"), int(DisplayDensity::Compact));
    m_densityCombo->addItem(QStringLiteral("Default"), int(DisplayDensity::Default));
    m_densityCombo->addItem(QStringLiteral("Comfortable"), int(DisplayDensity::Comfortable));
    form->addRow(QStringLiteral("Display Density:"), m_densityCombo);

    m_tabBarStyleCombo = new QComboBox(page);
    m_tabBarStyleCombo->addItem(QStringLiteral("Card (Rounded + Accent Bar)"), int(TabBarStyle::Card));
    m_tabBarStyleCombo->addItem(QStringLiteral("Underline (Minimal Accent Line)"), int(TabBarStyle::Underline));
    m_tabBarStyleCombo->addItem(QStringLiteral("Pill (Full Capsule Accent)"), int(TabBarStyle::Pill));
    m_tabBarStyleCombo->addItem(QStringLiteral("Segmented (Connected Track)"), int(TabBarStyle::Segmented));
    form->addRow(QStringLiteral("Tab Bar Style:"), m_tabBarStyleCombo);

    m_wheelLinesSpin = new QSpinBox(page);
    m_wheelLinesSpin->setRange(1, 20);
    form->addRow(QStringLiteral("Wheel Scroll Lines:"), m_wheelLinesSpin);

    m_wheelGuardCheck = new QCheckBox(
        QStringLiteral("Prevent unfocused wheel scrolling on combos/spinboxes/sliders"), page);
    form->addRow(m_wheelGuardCheck);

    m_menuIconsCheck = new QCheckBox(QStringLiteral("Show icons in menus"), page);
    m_dialogIconsCheck = new QCheckBox(QStringLiteral("Show icons on dialog buttons"), page);
    m_hoverEffectCheck = new QCheckBox(QStringLiteral("Enable hover highlight effect"), page);
    form->addRow(m_menuIconsCheck);
    form->addRow(m_dialogIconsCheck);
    form->addRow(m_hoverEffectCheck);

    auto *animBox = new QGroupBox(QStringLiteral("Micro-Animations && Accessibility"), page);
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

    auto *ignoreBox = new QGroupBox(QStringLiteral("Ignored Applications (Bypass Kute Styling)"), page);
    auto *ignoreLay = new QVBoxLayout(ignoreBox);
    m_ignoredAppsList = new QListWidget(ignoreBox);
    m_ignoredAppsList->setMaximumHeight(96);
    ignoreLay->addWidget(m_ignoredAppsList);
    auto *ignoreRow = new QHBoxLayout();
    m_ignoredAppInput = new QLineEdit(ignoreBox);
    m_ignoredAppInput->setPlaceholderText(QStringLiteral("Executable or app name (e.g. blender, obs)"));
    auto *addIgnoreBtn = new QPushButton(QStringLiteral("Add"), ignoreBox);
    auto *removeIgnoreBtn = new QPushButton(QStringLiteral("Remove"), ignoreBox);
    connect(addIgnoreBtn, &QPushButton::clicked, this, [this]() {
        const QString app = m_ignoredAppInput->text().trimmed();
        if (app.isEmpty()) {
            return;
        }
        if (m_ignoredAppsList->findItems(app, Qt::MatchFixedString).isEmpty()) {
            m_ignoredAppsList->addItem(app);
        }
        m_ignoredAppInput->clear();
    });
    connect(removeIgnoreBtn, &QPushButton::clicked, this, [this]() {
        delete m_ignoredAppsList->takeItem(m_ignoredAppsList->currentRow());
    });
    ignoreRow->addWidget(m_ignoredAppInput, 1);
    ignoreRow->addWidget(addIgnoreBtn);
    ignoreRow->addWidget(removeIgnoreBtn);
    ignoreLay->addLayout(ignoreRow);
    form->addRow(ignoreBox);

    connect(m_densityCombo, &QComboBox::currentIndexChanged, this, &ConfigWindow::updateLivePreview);
    connect(m_tabBarStyleCombo, &QComboBox::currentIndexChanged, this, &ConfigWindow::updateLivePreview);
    connect(m_wheelGuardCheck, &QCheckBox::toggled, this, &ConfigWindow::updateLivePreview);

    scroll->setWidget(page);
    return scroll;
}

QWidget *ConfigWindow::buildPreviewPanel()
{
    auto *outerFrame = new QFrame(this);
    outerFrame->setFrameShape(QFrame::StyledPanel);
    outerFrame->setAutoFillBackground(true);
    m_previewBox = outerFrame;

    auto *lay = new QVBoxLayout(m_previewBox);
    lay->setContentsMargins(10, 8, 10, 8);
    lay->setSpacing(6);

    auto *menuBar = new QMenuBar(m_previewBox);
    auto *fileMenu = menuBar->addMenu(QStringLiteral("File"));
    auto *openAct = fileMenu->addAction(
        previewIcon(QStringLiteral("document-open"), QStyle::SP_DialogOpenButton, m_previewStyle.get()),
        QStringLiteral("Open"));
    openAct->setShortcut(QKeySequence::Open);
    auto *saveAct = fileMenu->addAction(
        previewIcon(QStringLiteral("document-save"), QStyle::SP_DialogSaveButton, m_previewStyle.get()),
        QStringLiteral("Save"));
    saveAct->setShortcut(QKeySequence::Save);
    fileMenu->addSeparator();
    auto *checkAct = fileMenu->addAction(QStringLiteral("Live Texture Tiling"));
    checkAct->setCheckable(true);
    checkAct->setChecked(true);
    menuBar->addMenu(QStringLiteral("Appearance"));
    menuBar->addMenu(QStringLiteral("Wayland"));
    lay->addWidget(menuBar);

    auto *toolBar = new QToolBar(m_previewBox);
    toolBar->setIconSize(QSize(18, 18));
    toolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    auto *splitBtn = new QToolButton(toolBar);
    splitBtn->setIcon(previewIcon(QStringLiteral("preferences-desktop-theme"), QStyle::SP_DesktopIcon, m_previewStyle.get()));
    splitBtn->setText(QStringLiteral("Preset"));
    splitBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    splitBtn->setPopupMode(QToolButton::MenuButtonPopup);
    auto *presetMenu = new QMenu(splitBtn);
    presetMenu->addAction(QStringLiteral("Kute Dark"));
    presetMenu->addAction(QStringLiteral("Kute Light"));
    splitBtn->setMenu(presetMenu);
    toolBar->addWidget(splitBtn);
    toolBar->addSeparator();
    toolBar->addAction(openAct);
    toolBar->addAction(saveAct);
    lay->addWidget(toolBar);

    m_previewHeader = new QLabel(QStringLiteral("Live Kute Preview"), m_previewBox);
    QFont hf = m_previewHeader->font();
    hf.setBold(true);
    m_previewHeader->setFont(hf);
    lay->addWidget(m_previewHeader);

    auto *tabs = new QTabWidget(m_previewBox);
    tabs->setTabsClosable(true);
    auto *tab1 = new QWidget(tabs);
    auto *t1Lay = new QVBoxLayout(tab1);
    t1Lay->setSpacing(6);

    auto *editRow = new QHBoxLayout();
    auto *edit = new QLineEdit(QStringLiteral("Hover icons, tabs & buttons to test light/dark contrast"), tab1);
    auto *dotsBtn = new QPushButton(QStringLiteral("..."), tab1);
    editRow->addWidget(edit, 1);
    editRow->addWidget(dotsBtn);
    t1Lay->addLayout(editRow);

    auto *row1 = new QHBoxLayout();
    auto *combo = new QComboBox(tab1);
    combo->addItems({QStringLiteral("Paper Grain"), QStringLiteral("Brushed Metal"), QStringLiteral("Frosted Glass")});
    auto *spin = new QSpinBox(tab1);
    spin->setRange(0, 100);
    spin->setValue(50);
    spin->setSuffix(QStringLiteral("%"));
    auto *dial = new QDial(tab1);
    dial->setRange(0, 100);
    dial->setValue(50);
    dial->setFixedSize(40, 40);
    connect(dial, &QDial::valueChanged, spin, &QSpinBox::setValue);
    connect(spin, qOverload<int>(&QSpinBox::valueChanged), dial, &QDial::setValue);
    row1->addWidget(combo, 2);
    row1->addWidget(spin, 1);
    row1->addWidget(dial);
    t1Lay->addLayout(row1);

    auto *grp = new QGroupBox(QStringLiteral("Grouped Surface Controls"), tab1);
    grp->setCheckable(true);
    grp->setChecked(true);
    auto *grpLay = new QVBoxLayout(grp);
    grpLay->setSpacing(6);

    auto *btnRow = new QHBoxLayout();
    auto *normalBtn = new QPushButton(QStringLiteral("Secondary"), grp);
    auto *defaultBtn = new QPushButton(
        previewIcon(QStringLiteral("dialog-ok-apply"), QStyle::SP_DialogApplyButton, m_previewStyle.get()),
        QStringLiteral("Primary Action"), grp);
    defaultBtn->setDefault(true);
    btnRow->addWidget(normalBtn);
    btnRow->addWidget(defaultBtn);
    grpLay->addLayout(btnRow);

    auto *chkRow = new QHBoxLayout();
    auto *chk = new QCheckBox(QStringLiteral("Window-Anchored"), grp);
    chk->setChecked(true);
    auto *rad = new QRadioButton(QStringLiteral("Wayland Blur"), grp);
    rad->setChecked(true);
    chkRow->addWidget(chk);
    chkRow->addWidget(rad);
    grpLay->addLayout(chkRow);

    auto *slider = new QSlider(Qt::Horizontal, grp);
    slider->setRange(0, 100);
    slider->setValue(50);
    grpLay->addWidget(slider);

    auto *prog = new QProgressBar(grp);
    prog->setValue(50);
    connect(slider, &QSlider::valueChanged, prog, &QProgressBar::setValue);
    grpLay->addWidget(prog);

    auto *table = new QTableWidget(2, 2, grp);
    table->setAlternatingRowColors(true);
    table->setHorizontalHeaderLabels({QStringLiteral("Surface"), QStringLiteral("Material")});
    table->horizontalHeader()->setStretchLastSection(true);
    table->verticalHeader()->setVisible(false);
    table->setItem(0, 0, new QTableWidgetItem(QStringLiteral("Menus")));
    table->setItem(0, 1, new QTableWidgetItem(QStringLiteral("Frosted Glass + Blur")));
    table->setItem(1, 0, new QTableWidgetItem(QStringLiteral("Controls")));
    table->setItem(1, 1, new QTableWidgetItem(QStringLiteral("Paper Grain + Top Rim")));
    table->setSortingEnabled(true);
    table->sortByColumn(0, Qt::AscendingOrder);
    table->setFixedHeight(84);
    grpLay->addWidget(table);

    t1Lay->addWidget(grp);

    tabs->addTab(tab1, QStringLiteral("Controls"));
    auto *tab2 = new QWidget(tabs);
    auto *t2Lay = new QVBoxLayout(tab2);
    t2Lay->addWidget(new QLabel(QStringLiteral("Hover tab close buttons, menus, and toolbar icons to verify live contrast."), tab2));
    auto *semRow = new QHBoxLayout();
    semRow->setSpacing(10);
    auto *lblOk = new QLabel(QStringLiteral("● Positive"), tab2);
    auto *lblWarn = new QLabel(QStringLiteral("● Neutral"), tab2);
    auto *lblErr = new QLabel(QStringLiteral("● Negative"), tab2);
    auto *lblLink = new QLabel(QStringLiteral("<u>Link Sample</u>"), tab2);
    lblOk->setStyleSheet(QStringLiteral("color: #7ac694;"));
    lblWarn->setStyleSheet(QStringLiteral("color: #dcb46e;"));
    lblErr->setStyleSheet(QStringLiteral("color: #e49690;"));
    lblLink->setStyleSheet(QStringLiteral("color: #84b6de;"));
    semRow->addWidget(lblOk);
    semRow->addWidget(lblWarn);
    semRow->addWidget(lblErr);
    semRow->addWidget(lblLink);
    semRow->addStretch(1);
    t2Lay->addLayout(semRow);
    t2Lay->addStretch(1);
    tabs->addTab(tab2, QStringLiteral("Materials"));
    lay->addWidget(tabs, 1);

    auto *sb = new QStatusBar(m_previewBox);
    sb->showMessage(QStringLiteral("Live Kute %1 Preview (changes apply immediately here)").arg(QStringLiteral(KUTE_VERSION)));
    lay->addWidget(sb);

    applyStyleRecursively(m_previewBox, m_previewStyle.get());
    return m_previewBox;
}

void ConfigWindow::refreshAccentButton()
{
    if (!m_accentColorBtn) {
        return;
    }
    const QColor c(m_accentOverride);
    if (c.isValid()) {
        m_accentColorBtn->setText(c.name(QColor::HexRgb).toUpper());
        const QString fg = (c.lightnessF() < 0.56) ? QStringLiteral("#f5f7f9") : QStringLiteral("#1c2024");
        m_accentColorBtn->setStyleSheet(
            QStringLiteral("QPushButton { background-color: %1; color: %2; border-radius: 6px; padding: 4px 10px; }")
                .arg(c.name(QColor::HexRgb), fg));
        m_accentResetBtn->setEnabled(true);
    } else {
        m_accentColorBtn->setText(QStringLiteral("Scheme Default (Click to Override)"));
        m_accentColorBtn->setStyleSheet(QString());
        m_accentResetBtn->setEnabled(false);
    }
}

void ConfigWindow::pickAccentColor()
{
    const QColor initial = QColor(m_accentOverride).isValid()
                               ? QColor(m_accentOverride)
                               : palette().color(QPalette::Highlight);
    const QColor chosen = QColorDialog::getColor(initial, this, QStringLiteral("Select Accent Color Override"));
    if (chosen.isValid()) {
        m_accentOverride = chosen.name(QColor::HexRgb);
        refreshAccentButton();
        updateLivePreview();
    }
}

void ConfigWindow::applyQuickPreset(const QString &presetKey)
{
    auto selectScheme = [&](const QString &fileName) {
        const QString path = findBundledScheme(fileName);
        if (path.isEmpty()) {
            return;
        }
        m_customPaletteCheck->setChecked(true);
        int idx = m_schemeCombo->findData(path);
        if (idx < 0) {
            m_schemeCombo->addItem(KdeColorScheme::schemeDisplayName(path) + QStringLiteral(" [KDE]"), path);
            idx = m_schemeCombo->count() - 1;
        }
        m_schemeCombo->setCurrentIndex(idx);
    };

    m_styleCombo->setCurrentText(QStringLiteral("Kute"));
    m_accentOverride.clear();
    refreshAccentButton();

    if (presetKey == QStringLiteral("kute-dark")) {
        selectScheme(QStringLiteral("KuteDark.colors"));
        m_texTypeCombo->setCurrentIndex(m_texTypeCombo->findData(int(TextureType::PaperGrain)));
        m_texOpacitySlider->setValue(6);
        m_cornerRadiusSpin->setValue(7);
        m_blurMenusCheck->setChecked(true);
        m_blurWindowsCheck->setChecked(false);
    } else if (presetKey == QStringLiteral("kute-light")) {
        selectScheme(QStringLiteral("KuteLight.colors"));
        m_texTypeCombo->setCurrentIndex(m_texTypeCombo->findData(int(TextureType::PaperGrain)));
        m_texOpacitySlider->setValue(5);
        m_cornerRadiusSpin->setValue(7);
        m_blurMenusCheck->setChecked(true);
        m_blurWindowsCheck->setChecked(false);
    } else if (presetKey == QStringLiteral("osaka-jade-metal")) {
        selectScheme(QStringLiteral("OsakaJade.colors"));
        m_texTypeCombo->setCurrentIndex(m_texTypeCombo->findData(int(TextureType::BrushedMetal)));
        m_texOpacitySlider->setValue(14);
        m_cornerRadiusSpin->setValue(7);
        m_blurMenusCheck->setChecked(true);
        m_blurWindowsCheck->setChecked(false);
    } else if (presetKey == QStringLiteral("frosted-minimal")) {
        m_texTypeCombo->setCurrentIndex(m_texTypeCombo->findData(int(TextureType::FrostedGlass)));
        m_texOpacitySlider->setValue(10);
        m_cornerRadiusSpin->setValue(8);
        m_blurMenusCheck->setChecked(true);
        m_blurWindowsCheck->setChecked(true);
    }
    updateLivePreview();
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
    m_accentOverride = m_settings.accentColorOverride;
    refreshAccentButton();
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
    m_scrollbarRadiusSpin->setValue(m_settings.texture.scrollbarRadius);
    m_borderContrastSpin->setValue(m_settings.texture.borderContrast);
    m_sheenSpin->setValue(m_settings.texture.sheenStrength);
    m_surfaceTintSpin->setValue(m_settings.texture.surfaceTintStrength);
    m_selectionOpacitySpin->setValue(m_settings.texture.selectionOpacity);
    m_wellShadowsCheck->setChecked(m_settings.texture.wellInnerShadows);
    m_pointerGlowCheck->setChecked(m_settings.texture.pointerGlow);
    const int gradIdx = m_gradientModeCombo->findData(int(m_settings.texture.gradientMode));
    m_gradientModeCombo->setCurrentIndex(gradIdx >= 0 ? gradIdx : 1);
    m_gradientStrengthSpin->setValue(m_settings.texture.gradientStrength);
    const int seaIdx = m_seasonalEffectCombo->findData(int(m_settings.texture.seasonalEffect));
    m_seasonalEffectCombo->setCurrentIndex(seaIdx >= 0 ? seaIdx : 0);
    m_seasonalIntensitySpin->setValue(m_settings.texture.seasonalIntensity);
    m_seasonalSnowCapCheck->setChecked(m_settings.texture.seasonalSnowCap);
    m_seasonalCornerFrostCheck->setChecked(m_settings.texture.seasonalCornerFrost);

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

    m_overrideFontsCheck->setChecked(m_settings.overrideFonts);
    m_generalFontEdit->setText(m_settings.generalFont);
    m_fixedFontEdit->setText(m_settings.fixedFont);
    m_serifFontEdit->setText(m_settings.serifFont);
    m_menuFontEdit->setText(m_settings.menuFont);
    m_smallFontEdit->setText(m_settings.smallFont);
    m_generalFontEdit->setEnabled(m_settings.overrideFonts);
    m_fixedFontEdit->setEnabled(m_settings.overrideFonts);
    m_serifFontEdit->setEnabled(m_settings.overrideFonts);
    m_menuFontEdit->setEnabled(m_settings.overrideFonts);
    m_smallFontEdit->setEnabled(m_settings.overrideFonts);

    m_fontAntialiasCheck->setChecked(m_settings.fontAntialiasing);
    const int hintIdx = m_fontHintingCombo->findData(m_settings.fontHinting);
    m_fontHintingCombo->setCurrentIndex(hintIdx >= 0 ? hintIdx : 0);
    const int rgbaIdx = m_fontSubpixelCombo->findData(m_settings.fontSubpixelRgb);
    m_fontSubpixelCombo->setCurrentIndex(rgbaIdx >= 0 ? rgbaIdx : 0);
    m_fontDpiSpin->setValue(m_settings.fontDpi);
    m_fontLiftMediumCheck->setChecked(m_settings.fontLiftRegularToMedium);
    m_syncFontconfigCheck->setChecked(m_settings.syncFontconfig);

    m_iconThemeCombo->setCurrentText(m_settings.iconTheme);
    m_iconFallbackCombo->setCurrentText(m_settings.iconFallbackTheme);
    m_cursorThemeCombo->setCurrentText(m_settings.cursorTheme);
    m_cursorSizeSpin->setValue(m_settings.cursorSize);

    m_gtkSyncCheck->setChecked(m_settings.gtk.syncWithKute);
    m_gtkThemeCombo->setCurrentText(m_settings.gtk.gtkTheme);
    m_gtkIconThemeCombo->setCurrentText(m_settings.gtk.iconTheme.isEmpty() ? m_settings.iconTheme : m_settings.gtk.iconTheme);
    m_gtkCursorThemeCombo->setCurrentText(m_settings.gtk.cursorTheme);
    m_gtkCursorSizeSpin->setValue(m_settings.gtk.cursorSize);
    m_gtkFontEdit->setText(m_settings.gtk.fontName);
    m_gtkPreferDarkCheck->setChecked(m_settings.gtk.preferDark);
    m_gtkHintingCombo->setCurrentText(m_settings.gtk.fontHinting);
    m_gtkAntialiasCombo->setCurrentText(m_settings.gtk.fontAntialiasing);
    m_gtkRgbaCombo->setCurrentText(m_settings.gtk.fontRgbaOrder);
    m_gtkTextScaleSpin->setValue(m_settings.gtk.textScalingFactor);
    m_gtkEventSoundsCheck->setChecked(m_settings.gtk.enableEventSounds);

    m_densityCombo->setCurrentIndex(m_densityCombo->findData(int(m_settings.displayDensity)));
    m_tabBarStyleCombo->setCurrentIndex(m_tabBarStyleCombo->findData(int(m_settings.tabBarStyle)));
    m_wheelLinesSpin->setValue(m_settings.wheelScrollLines);
    m_wheelGuardCheck->setChecked(m_settings.preventUnfocusedWheelScroll);
    m_menuIconsCheck->setChecked(m_settings.menusHaveIcons);
    m_dialogIconsCheck->setChecked(m_settings.dialogButtonsHaveIcons);
    m_hoverEffectCheck->setChecked(m_settings.hoverEffect);
    m_enableAnimsCheck->setChecked(m_settings.texture.enableAnimations);
    m_animDurationSpin->setValue(m_settings.texture.animationDurationMs);
    m_reducedMotionCheck->setChecked(m_settings.reducedMotion);
    m_highContrastCheck->setChecked(m_settings.highContrast);
    m_ignoredAppsList->clear();
    m_ignoredAppsList->addItems(m_settings.ignoredApplications);
}

ThemeSettings ConfigWindow::collectFromUi() const
{
    ThemeSettings s = m_settings;
    s.style = m_styleCombo->currentText();
    s.customPalette = m_customPaletteCheck->isChecked();
    s.colorSchemePath = m_schemeCombo->currentData().toString();
    s.accentColorOverride = m_accentOverride;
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
    s.texture.scrollbarRadius = m_scrollbarRadiusSpin->value();
    s.texture.borderContrast = m_borderContrastSpin->value();
    s.texture.sheenStrength = m_sheenSpin->value();
    s.texture.surfaceTintStrength = m_surfaceTintSpin->value();
    s.texture.selectionOpacity = m_selectionOpacitySpin->value();
    s.texture.wellInnerShadows = m_wellShadowsCheck->isChecked();
    s.texture.pointerGlow = m_pointerGlowCheck->isChecked();
    s.texture.gradientMode = static_cast<GradientFillMode>(m_gradientModeCombo->currentData().toInt());
    s.texture.gradientStrength = m_gradientStrengthSpin->value();
    s.texture.seasonalEffect = static_cast<SeasonalEffect>(m_seasonalEffectCombo->currentData().toInt());
    s.texture.seasonalIntensity = m_seasonalIntensitySpin->value();
    s.texture.seasonalSnowCap = m_seasonalSnowCapCheck->isChecked();
    s.texture.seasonalCornerFrost = m_seasonalCornerFrostCheck->isChecked();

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

    s.overrideFonts = m_overrideFontsCheck->isChecked();
    s.generalFont = m_generalFontEdit->text().trimmed();
    s.fixedFont = m_fixedFontEdit->text().trimmed();
    s.serifFont = m_serifFontEdit->text().trimmed();
    s.menuFont = m_menuFontEdit->text().trimmed();
    s.smallFont = m_smallFontEdit->text().trimmed();
    s.fontAntialiasing = m_fontAntialiasCheck->isChecked();
    s.fontHinting = m_fontHintingCombo->currentData().toString();
    s.fontSubpixelRgb = m_fontSubpixelCombo->currentData().toString();
    s.fontDpi = (m_fontDpiSpin->value() > 0 && m_fontDpiSpin->value() < 72) ? 72 : m_fontDpiSpin->value();
    s.fontLiftRegularToMedium = m_fontLiftMediumCheck->isChecked();
    s.syncFontconfig = m_syncFontconfigCheck->isChecked();
    s.iconTheme = m_iconThemeCombo->currentText().trimmed();
    s.iconFallbackTheme = m_iconFallbackCombo->currentText().trimmed();
    s.cursorTheme = m_cursorThemeCombo->currentText().trimmed();
    s.cursorSize = m_cursorSizeSpin->value();

    s.gtk.syncWithKute = m_gtkSyncCheck->isChecked();
    s.gtk.gtkTheme = m_gtkThemeCombo->currentText().trimmed();
    s.gtk.iconTheme = m_gtkIconThemeCombo->currentText().trimmed();
    s.gtk.cursorTheme = m_gtkCursorThemeCombo->currentText().trimmed();
    s.gtk.cursorSize = m_gtkCursorSizeSpin->value();
    s.gtk.fontName = m_gtkFontEdit->text().trimmed();
    s.gtk.preferDark = m_gtkPreferDarkCheck->isChecked();
    s.gtk.fontHinting = m_gtkHintingCombo->currentText().trimmed();
    s.gtk.fontAntialiasing = m_gtkAntialiasCombo->currentText().trimmed();
    s.gtk.fontRgbaOrder = m_gtkRgbaCombo->currentText().trimmed();
    s.gtk.textScalingFactor = m_gtkTextScaleSpin->value();
    s.gtk.enableEventSounds = m_gtkEventSoundsCheck->isChecked();

    s.displayDensity = static_cast<DisplayDensity>(m_densityCombo->currentData().toInt());
    s.tabBarStyle = static_cast<TabBarStyle>(m_tabBarStyleCombo->currentData().toInt());
    s.wheelScrollLines = m_wheelLinesSpin->value();
    s.preventUnfocusedWheelScroll = m_wheelGuardCheck->isChecked();
    s.menusHaveIcons = m_menuIconsCheck->isChecked();
    s.dialogButtonsHaveIcons = m_dialogIconsCheck->isChecked();
    s.hoverEffect = m_hoverEffectCheck->isChecked();
    s.texture.enableAnimations = m_enableAnimsCheck->isChecked();
    s.texture.animationDurationMs = m_animDurationSpin->value();
    s.reducedMotion = m_reducedMotionCheck->isChecked();
    s.highContrast = m_highContrastCheck->isChecked();
    s.ignoredApplications.clear();
    for (int i = 0; i < m_ignoredAppsList->count(); ++i) {
        s.ignoredApplications.append(m_ignoredAppsList->item(i)->text().trimmed());
    }

    return s;
}

void ConfigWindow::applyAndSave()
{
    m_settings = collectFromUi();
    const bool saved = Config::save(m_settings);
    if (m_settings.syncKdeGlobals) {
        KdeColorScheme::syncToKdeGlobals(m_settings);
        if (m_settings.gtk.syncWithKute) {
            applyGtkNow();
        }
    }
    Config::syncFontconfig(m_settings);
    Config::reloadStyleInstances();
    updateLivePreview();
    statusBar()->showMessage(
        saved ? QStringLiteral("Saved configuration & triggered live reload.")
              : QStringLiteral("Failed to write configuration file."),
        3000
    );
}

void ConfigWindow::updateLivePreview()
{
    if (!m_previewBox || !m_previewStyle) {
        return;
    }
    const ThemeSettings s = collectFromUi();
    m_previewStyle->setTextureSettings(s.texture);
    m_previewStyle->setDisplayDensity(s.displayDensity);
    m_previewStyle->setTabBarStyle(s.tabBarStyle);
    m_previewStyle->setPreventUnfocusedWheelScroll(s.preventUnfocusedWheelScroll);

    QPalette pal = qApp->palette();
    QString schemeLabel = QStringLiteral("System Palette");
    if (s.customPalette && !s.colorSchemePath.isEmpty()) {
        if (const auto loaded = KdeColorScheme::loadPalette(s.colorSchemePath)) {
            pal = *loaded;
            schemeLabel = KdeColorScheme::schemeDisplayName(s.colorSchemePath);
        }
    } else if (const auto loaded = KdeColorScheme::loadFromKdeGlobals()) {
        pal = *loaded;
    }

    if (!s.accentColorOverride.isEmpty()) {
        const QColor acc(s.accentColorOverride);
        if (acc.isValid()) {
            const QColor hlText = (acc.lightnessF() < 0.56) ? QColor(245, 247, 249) : QColor(28, 32, 36);
            pal.setColor(QPalette::Active, QPalette::Highlight, acc);
            pal.setColor(QPalette::Inactive, QPalette::Highlight, acc);
            pal.setColor(QPalette::Active, QPalette::HighlightedText, hlText);
            pal.setColor(QPalette::Inactive, QPalette::HighlightedText, hlText);
            pal.setColor(QPalette::Active, QPalette::Link, acc);
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
            pal.setColor(QPalette::Active, QPalette::Accent, acc);
            pal.setColor(QPalette::Inactive, QPalette::Accent, acc);
#endif
        }
    }

    if (m_previewHeader) {
        m_previewHeader->setText(QStringLiteral("Live Kute Preview — %1 (%2)")
                                     .arg(schemeLabel, Config::textureTypeToString(s.texture.type)));
    }

    applyPaletteRecursively(m_previewBox, pal);
    m_previewBox->update();
    const auto children = m_previewBox->findChildren<QWidget *>();
    for (QWidget *child : children) {
        child->update();
    }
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
