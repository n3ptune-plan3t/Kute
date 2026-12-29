#include "kdecolorscheme.h"
#include "kuteanimator.h"
#include "gtksettings.h"
#include "kuteconfig.h"
#include "kutestyle.h"
#include "textureengine.h"
#include "waylandblur.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDial>
#include <QFile>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QSlider>
#include <QSpinBox>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTreeWidget>
#include <QTemporaryDir>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <QWindow>
#include <QtTest>
#include <cmath>

using namespace Kute;

namespace {

qreal relLum(const QColor &c)
{
    auto lin = [](qreal ch) {
        return ch <= 0.03928 ? ch / 12.92 : std::pow((ch + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * lin(c.redF()) + 0.7152 * lin(c.greenF()) + 0.0722 * lin(c.blueF());
}

qreal contrastRatio(const QColor &a, const QColor &b)
{
    const qreal l1 = relLum(a);
    const qreal l2 = relLum(b);
    return (qMax(l1, l2) + 0.05) / (qMin(l1, l2) + 0.05);
}

QPixmap renderShowcase(const QString &schemePath, const QString &titleText)
{
    const auto pal = KdeColorScheme::loadPalette(schemePath);
    if (!pal.has_value()) {
        return {};
    }

    auto *style = new KuteStyle();
    TextureSettings ts;
    ts.type = TextureType::PaperGrain;
    ts.opacity = KdeColorScheme::isDarkPalette(*pal) ? 0.06 : 0.05;
    ts.cornerRadius = 7;
    ts.blend = TextureBlend::SoftLight;
    ts.surfaceMask = SurfaceAll;
    ts.windowAnchoredTiling = true;
    ts.enableAnimations = false;
    style->setTextureSettings(ts);

    qApp->setStyle(style);
    qApp->setPalette(*pal);

    QWidget win;
    win.setAutoFillBackground(true);
    win.setPalette(*pal);
    win.resize(640, 580);

    auto *lay = new QVBoxLayout(&win);
    lay->setContentsMargins(12, 10, 12, 10);
    lay->setSpacing(8);

    auto *menuBar = new QMenuBar(&win);
    menuBar->addMenu(QStringLiteral("File"));
    menuBar->addMenu(QStringLiteral("Appearance"));
    menuBar->addMenu(QStringLiteral("Wayland"));
    lay->addWidget(menuBar);

    auto *toolBar = new QToolBar(&win);
    toolBar->setMovable(true);
    auto *splitBtn = new QToolButton(toolBar);
    splitBtn->setText(QStringLiteral("Preset"));
    splitBtn->setPopupMode(QToolButton::MenuButtonPopup);
    auto *presetMenu = new QMenu(splitBtn);
    presetMenu->addAction(QStringLiteral("Kute Dark"));
    presetMenu->addAction(QStringLiteral("Kute Light"));
    splitBtn->setMenu(presetMenu);
    toolBar->addWidget(splitBtn);
    toolBar->addSeparator();
    toolBar->addAction(QStringLiteral("Sync KDE"));
    toolBar->addAction(QStringLiteral("Doctor"));
    lay->addWidget(toolBar);

    auto *title = new QLabel(titleText, &win);
    QFont tf = title->font();
    tf.setBold(true);
    tf.setPointSize(tf.pointSize() + 1);
    title->setFont(tf);
    lay->addWidget(title);

    auto *divider = new QFrame(&win);
    divider->setFrameShape(QFrame::HLine);
    lay->addWidget(divider);

    auto *tabs = new QTabWidget(&win);
    tabs->setTabsClosable(true);
    auto *tab1 = new QWidget(tabs);
    auto *t1Lay = new QVBoxLayout(tab1);

    auto *editRow = new QHBoxLayout();
    auto *edit = new QLineEdit(QStringLiteral("Lightly sculpted controls + Kute Laptop HIG ergonomics"), tab1);
    auto *browseBtn = new QPushButton(QStringLiteral("..."), tab1);
    editRow->addWidget(edit, 1);
    editRow->addWidget(browseBtn);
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
    dial->setFixedSize(44, 44);
    row1->addWidget(combo, 2);
    row1->addWidget(spin, 1);
    row1->addWidget(dial);
    t1Lay->addLayout(row1);

    auto *grp = new QGroupBox(QStringLiteral("Grouped Surface Controls"), tab1);
    grp->setCheckable(true);
    grp->setChecked(true);
    auto *grpLay = new QVBoxLayout(grp);

    auto *btnRow = new QHBoxLayout();
    auto *b1 = new QPushButton(QStringLiteral("Secondary"), grp);
    QPixmap checkPm(16, 16);
    checkPm.fill(Qt::transparent);
    {
        QPainter ip(&checkPm);
        ip.setRenderHint(QPainter::Antialiasing, true);
        ip.setPen(QPen(pal->color(QPalette::WindowText), 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        ip.drawLine(3, 8, 7, 12);
        ip.drawLine(7, 12, 13, 4);
    }
    auto *b2 = new QPushButton(QIcon(checkPm), QStringLiteral("Primary Action"), grp);
    b2->setDefault(true);
    btnRow->addWidget(b1);
    btnRow->addWidget(b2);
    grpLay->addLayout(btnRow);

    auto *chkRow = new QHBoxLayout();
    auto *chk = new QCheckBox(QStringLiteral("Window-Anchored Texture"), grp);
    chk->setChecked(true);
    auto *rad = new QRadioButton(QStringLiteral("Rounded Wayland Blur"), grp);
    rad->setChecked(true);
    chkRow->addWidget(chk);
    chkRow->addWidget(rad);
    grpLay->addLayout(chkRow);

    auto *slider = new QSlider(Qt::Horizontal, grp);
    slider->setValue(50);
    grpLay->addWidget(slider);

    auto *prog = new QProgressBar(grp);
    prog->setValue(50);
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
    table->setFixedHeight(86);
    grpLay->addWidget(table);

    t1Lay->addWidget(grp);

    tabs->addTab(tab1, QStringLiteral("Controls"));
    tabs->addTab(new QWidget(tabs), QStringLiteral("Blur && Materials"));
    lay->addWidget(tabs);

    auto *statusBar = new QStatusBar(&win);
    statusBar->showMessage(QStringLiteral("Ready — Kute 0.2.1 (Unified Menu, Tab & Button Sizing)"));
    lay->addWidget(statusBar);

    win.show();
    QTest::qWait(25);
    return win.grab();
}

} // namespace

class TestKute : public QObject {
    Q_OBJECT

private slots:
    void testConfigRoundTripAndPerAppOverrides()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        qputenv("KUTE_CONFIG_DIR", tmp.path().toUtf8());

        ThemeSettings s;
        s.style = QStringLiteral("Kute");
        s.customPalette = true;
        s.colorSchemePath = QStringLiteral(KUTE_SOURCE_DIR "/data/colors/OsakaJade.colors");
        s.preferPlasmaUnion = true;
        s.texture.type = TextureType::BrushedMetal;
        s.texture.opacity = 0.14;
        s.texture.cornerRadius = 8;
        s.texture.scrollbarRadius = 3;
        s.texture.blend = TextureBlend::Overlay;
        s.texture.windowAnchoredTiling = true;
        s.texture.blurBehindMenus = true;
        s.texture.menuOpacity = 0.88;
        s.texture.enableAnimations = true;
        s.texture.animationDurationMs = 120;
        s.reducedMotion = false;

        TextureProfile menuProfile;
        menuProfile.type = TextureType::FrostedGlass;
        menuProfile.opacity = 0.18;
        menuProfile.blend = TextureBlend::SourceOver;
        s.texture.surfaceOverrides.insert(SurfaceMenus, menuProfile);

        s.overrideFonts = false;
        s.serifFont = QStringLiteral("Georgia,11,-1,5,400,0,0,0,0,0");
        s.fontAntialiasing = true;
        s.fontHinting = QStringLiteral("hintslight");
        s.fontSubpixelRgb = QStringLiteral("rgb");
        s.fontDpi = 96;
        s.syncFontconfig = true;
        s.accentColorOverride = QStringLiteral("#5b8ab8");
        s.preventUnfocusedWheelScroll = false;
        s.displayDensity = DisplayDensity::Compact;
        s.tabBarStyle = TabBarStyle::Underline;
        s.ignoredApplications = {QStringLiteral("blender"), QStringLiteral("obs")};
        QVERIFY(Config::save(s));
        const ThemeSettings loaded = Config::load();
        QCOMPARE(loaded.style, QStringLiteral("Kute"));
        QCOMPARE(loaded.overrideFonts, false);
        QCOMPARE(loaded.serifFont, QStringLiteral("Georgia,11,-1,5,400,0,0,0,0,0"));
        QCOMPARE(loaded.fontAntialiasing, true);
        QCOMPARE(loaded.fontHinting, QStringLiteral("hintslight"));
        QCOMPARE(loaded.fontSubpixelRgb, QStringLiteral("rgb"));
        QCOMPARE(loaded.fontDpi, 96);
        QCOMPARE(loaded.syncFontconfig, true);
        const QString fcXml = Config::generateFontconfigXml(loaded);
        QVERIFY(fcXml.contains(QStringLiteral("<const>hintslight</const>")));
        QVERIFY(fcXml.contains(QStringLiteral("<const>rgb</const>")));
        QVERIFY(fcXml.contains(QStringLiteral("<const>lcddefault</const>")));
        QVERIFY(!fcXml.contains(QStringLiteral("name=\"dpi\"")));
        QCOMPARE(loaded.accentColorOverride, QStringLiteral("#5b8ab8"));
        QCOMPARE(loaded.preventUnfocusedWheelScroll, false);
        QCOMPARE(loaded.displayDensity, DisplayDensity::Compact);
        QCOMPARE(loaded.tabBarStyle, TabBarStyle::Underline);
        QCOMPARE(loaded.ignoredApplications, QStringList({QStringLiteral("blender"), QStringLiteral("obs")}));
        QCOMPARE(loaded.preferPlasmaUnion, true);
        QCOMPARE(loaded.texture.type, TextureType::BrushedMetal);
        QVERIFY(qAbs(loaded.texture.opacity - 0.14) < 0.001);
        QCOMPARE(loaded.texture.cornerRadius, 8);
        QCOMPARE(loaded.texture.scrollbarRadius, 3);
        QCOMPARE(loaded.texture.blend, TextureBlend::Overlay);
        QCOMPARE(loaded.texture.blurBehindMenus, true);
        QVERIFY(qAbs(loaded.texture.menuOpacity - 0.88) < 0.001);
        QCOMPARE(loaded.texture.animationDurationMs, 120);

        const TextureProfile loadedMenu = loaded.texture.profileForSurface(SurfaceMenus);
        QCOMPARE(loadedMenu.type, TextureType::FrostedGlass);
        QVERIFY(qAbs(loadedMenu.opacity - 0.18) < 0.001);

        {
            QSettings raw(Config::configFile(), QSettings::IniFormat);
            raw.beginGroup(QStringLiteral("AppOverride_dolphin"));
            raw.setValue(QStringLiteral("texture_type"), QStringLiteral("linen_weave"));
            raw.setValue(QStringLiteral("blur_behind_windows"), true);
            raw.setValue(QStringLiteral("corner_radius"), 4);
            raw.endGroup();
            raw.sync();
        }
        const ThemeSettings dolphinSettings = Config::loadForApplication(QStringLiteral("dolphin"));
        QCOMPARE(dolphinSettings.texture.type, TextureType::LinenWeave);
        QCOMPARE(dolphinSettings.texture.blurBehindWindows, true);
        QCOMPARE(dolphinSettings.texture.cornerRadius, 4);
    }

    void testDefaultColorSchemesContrastAndHierarchy()
    {
        const QString darkPath = QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KuteDark.colors");
        const QString lightPath = QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KuteLight.colors");

        KdeDecorationColors darkDeco, lightDeco;
        const auto darkPal = KdeColorScheme::loadPalette(darkPath, &darkDeco);
        const auto lightPal = KdeColorScheme::loadPalette(lightPath, &lightDeco);
        QVERIFY(darkPal.has_value());
        QVERIFY(lightPal.has_value());
        QVERIFY(KdeColorScheme::isDarkPalette(*darkPal));
        QVERIFY(!KdeColorScheme::isDarkPalette(*lightPal));

        auto verifyScheme = [](const QPalette &p, const KdeDecorationColors &d) {
            const QColor win = p.color(QPalette::Active, QPalette::Window);
            const QColor view = p.color(QPalette::Active, QPalette::Base);
            const QColor btn = p.color(QPalette::Active, QPalette::Button);
            const QColor fg = p.color(QPalette::Active, QPalette::WindowText);
            const QColor hl = p.color(QPalette::Active, QPalette::Highlight);
            const QColor hlFg = p.color(QPalette::Active, QPalette::HighlightedText);

            // Distinct surface tiers & no harsh pure black/white
            QVERIFY(win != view && win != btn && view != btn);
            QVERIFY(win != Qt::black && win != Qt::white);
            QVERIFY(view != Qt::black); // Kute Laptop HIG allows #FFFFFF for surface.raised in Light mode
            QVERIFY(fg != Qt::black && fg != Qt::white);

            // WCAG AA+ legibility across primary, selection, and semantic colors
            QVERIFY(contrastRatio(fg, win) >= 7.0);
            QVERIFY(contrastRatio(fg, view) >= 7.0);
            QVERIFY(contrastRatio(fg, btn) >= 7.0);
            QVERIFY(contrastRatio(hlFg, hl) >= 4.5);
            QVERIFY(contrastRatio(d.positive, win) >= 5.5);
            QVERIFY(contrastRatio(d.neutral, win) >= 5.5);
            QVERIFY(contrastRatio(d.negative, win) >= 5.5);
            QVERIFY(contrastRatio(d.positive, btn) >= 4.5);
            QVERIFY(contrastRatio(d.neutral, btn) >= 4.5);
            QVERIFY(contrastRatio(d.negative, btn) >= 4.5);
        };

        verifyScheme(*darkPal, darkDeco);
        verifyScheme(*lightPal, lightDeco);
        KdeDecorationColors jadeDeco;
        const auto jadePal = KdeColorScheme::loadPalette(QStringLiteral(KUTE_SOURCE_DIR "/data/colors/OsakaJade.colors"), &jadeDeco);
        QVERIFY(jadePal.has_value());
        verifyScheme(*jadePal, jadeDeco);
    }

    void testKdeColorSchemeParserAndGenerator()
    {
        const QString jadePath = QStringLiteral(KUTE_SOURCE_DIR "/data/colors/OsakaJade.colors");
        QVERIFY(KdeColorScheme::isKdeColorSchemeFile(jadePath));
        QCOMPARE(KdeColorScheme::schemeDisplayName(jadePath), QStringLiteral("Osaka Jade"));

        KdeDecorationColors deco;
        const auto pal = KdeColorScheme::loadPalette(jadePath, &deco);
        QVERIFY(pal.has_value());
        QVERIFY(KdeColorScheme::isDarkPalette(*pal));
        QCOMPARE(pal->color(QPalette::Active, QPalette::Window), QColor(30, 44, 38));
        QCOMPARE(pal->color(QPalette::Active, QPalette::Highlight), QColor(54, 112, 84));
        QCOMPARE(deco.focus, QColor(92, 168, 132));

        QVERIFY(pal->color(QPalette::Disabled, QPalette::WindowText)
                != pal->color(QPalette::Active, QPalette::WindowText));

        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString genPath = tmp.filePath(QStringLiteral("NoctaliaTest.colors"));

        DynamicPaletteSpec spec;
        spec.name = QStringLiteral("Noctalia Test");
        spec.windowBg = QColor(18, 26, 23);
        spec.windowFg = QColor(220, 234, 226);
        spec.accent = QColor(72, 152, 114);
        QVERIFY(KdeColorScheme::generateSchemeFile(spec, genPath));
        QVERIFY(KdeColorScheme::isKdeColorSchemeFile(genPath));

        const auto genPal = KdeColorScheme::loadPalette(genPath);
        QVERIFY(genPal.has_value());
        QVERIFY(KdeColorScheme::isDarkPalette(*genPal));
        QCOMPARE(genPal->color(QPalette::Active, QPalette::Window), spec.windowBg);
        QCOMPARE(genPal->color(QPalette::Active, QPalette::Highlight), spec.accent);
    }

    void testKdeGlobalsFullColorSync()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QByteArray prevXdg = qgetenv("XDG_CONFIG_HOME");
        qputenv("XDG_CONFIG_HOME", tmp.path().toUtf8());

        ThemeSettings s;
        s.style = QStringLiteral("Kute");
        s.iconTheme = QStringLiteral("breeze-dark");
        s.customPalette = true;
        s.syncKdeGlobals = true;
        s.colorSchemePath = QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KuteDark.colors");

        QVERIFY(KdeColorScheme::syncToKdeGlobals(s));

        const QString kdeGlobalsPath = Config::kdeGlobalsFile();
        QFile f(kdeGlobalsPath);
        QVERIFY(f.open(QIODevice::ReadOnly | QIODevice::Text));
        const QString content = QString::fromUtf8(f.readAll());
        f.close();

        QVERIFY(content.contains(QStringLiteral("[Colors:Window]")));
        QVERIFY(content.contains(QStringLiteral("[Colors:View]")));
        QVERIFY(content.contains(QStringLiteral("[Colors:Button]")));
        QVERIFY(content.contains(QStringLiteral("[Colors:Selection]")));
        QVERIFY(content.contains(QStringLiteral("[Colors:Header]")));
        QVERIFY(content.contains(QStringLiteral("[ColorEffects:Disabled]")));
        QVERIFY(!content.contains(QStringLiteral("Colors%3AWindow")));
        QVERIFY(content.contains(QStringLiteral("widgetStyle=Kute")));

        QCOMPARE(KdeColorScheme::kdeSingleClick(), false);
        QVERIFY(f.open(QIODevice::Append | QIODevice::Text));
        f.write("\n[KDE]\nSingleClick=true\n");
        f.close();
        QCOMPARE(KdeColorScheme::kdeSingleClick(), true);

        if (prevXdg.isEmpty()) {
            qunsetenv("XDG_CONFIG_HOME");
        } else {
            qputenv("XDG_CONFIG_HOME", prevXdg);
        }
    }

    void testTextureEngineProceduralAndPaletteAwareSvg()
    {
        TextureEngine engine;
        const QVector<TextureType> types = {
            TextureType::PaperGrain,
            TextureType::BrushedMetal,
            TextureType::LinenWeave,
            TextureType::MicroDot,
            TextureType::FrostedGlass
        };
        for (TextureType t : types) {
            TextureSettings ts;
            ts.type = t;
            ts.opacity = 0.15;
            ts.scale = 1.0;
            engine.setSettings(ts);
            const QPixmap tile = engine.textureTile(1.25, true);
            QVERIFY2(!tile.isNull(), "Procedural texture tile must not be null");
            QVERIFY(tile.width() >= 32 && tile.height() >= 32);
        }

        const auto jadePal = KdeColorScheme::loadPalette(
            QStringLiteral(KUTE_SOURCE_DIR "/data/colors/OsakaJade.colors"));
        QVERIFY(jadePal.has_value());

        TextureProfile svgProf;
        svgProf.type = TextureType::CustomImage;
        svgProf.customImagePath = QStringLiteral(KUTE_SOURCE_DIR "/data/textures/palette-weave.svg");
        svgProf.opacity = 0.25;

        const QPixmap jadeSvg = engine.textureTileForProfile(svgProf, 1.25, true, &(*jadePal));
        QVERIFY(!jadeSvg.isNull());

        QPalette crimsonPal = *jadePal;
        crimsonPal.setColor(QPalette::Highlight, QColor(210, 50, 75));
        const QPixmap crimsonSvg = engine.textureTileForProfile(svgProf, 1.25, true, &crimsonPal);
        QVERIFY(!crimsonSvg.isNull());
        QVERIFY(jadeSvg.toImage() != crimsonSvg.toImage());
    }

    void testRoundedBlurRegionScanlines()
    {
        const QVector<QRect> flat = WaylandBlurManager::roundedBlurRegionRects(200, 120, 0);
        QCOMPARE(flat.size(), 1);
        QCOMPARE(flat.first(), QRect(0, 0, 200, 120));

        const QVector<QRect> rounded = WaylandBlurManager::roundedBlurRegionRects(200, 120, 8);
        QCOMPARE(rounded.size(), 17);
        QVERIFY(rounded.first().left() > 0);
        QVERIFY(rounded.first().width() < 200);
        QCOMPARE(rounded.at(8), QRect(0, 8, 200, 104));
        QCOMPARE(rounded.first().width(), rounded.last().width());
    }

    void testZeroIdleCostAnimator()
    {
        KuteAnimator anim;
        QPushButton btn(QStringLiteral("Animated"));

        anim.setEnabled(false);
        QCOMPARE(anim.hoverProgress(&btn, true), 1.0);
        QCOMPARE(anim.hoverProgress(&btn, false), 0.0);

        anim.setEnabled(true);
        anim.setDurationMs(80);
        const qreal startVal = anim.hoverProgress(&btn, true);
        QVERIFY(startVal >= 0.0 && startVal <= 1.0);
        QTest::qWait(110);
        QVERIFY(anim.hoverProgress(&btn, true) >= 0.99);
    }

    void testHigStyleHintsAndStylesheetCoexistence()
    {
        auto *style = new KuteStyle();
        TextureSettings ts;
        ts.blurBehindMenus = true;
        ts.menuOpacity = 0.90;
        ts.cornerRadius = 8;
        style->setTextureSettings(ts);
        qApp->setStyle(style);

        style->setDisplayDensity(DisplayDensity::Default);
        QCOMPARE(style->pixelMetric(QStyle::PM_LayoutHorizontalSpacing), 12);
        QCOMPARE(style->pixelMetric(QStyle::PM_LayoutVerticalSpacing), 16);
        QCOMPARE(style->pixelMetric(QStyle::PM_ToolBarIconSize), 22);
        QCOMPARE(style->styleHint(QStyle::SH_Menu_SloppySubMenus), 1);
        QCOMPARE(style->styleHint(QStyle::SH_ItemView_ShowDecorationSelected), 1);
        QCOMPARE(style->styleHint(QStyle::SH_Slider_AbsoluteSetButtons),
                 int(Qt::LeftButton | Qt::MiddleButton));

        // Compact browse/symbol button must NOT be stretched to 80px, while labeled buttons meet 80px HIG min
        QStyleOptionButton dotsOpt;
        dotsOpt.text = QStringLiteral("...");
        const QSize dotsSz = style->sizeFromContents(QStyle::CT_PushButton, &dotsOpt, QSize(18, 18));
        QVERIFY(dotsSz.width() < 50);

        QStyleOptionButton applyOpt;
        applyOpt.text = QStringLiteral("Apply");
        const QSize applySz = style->sizeFromContents(QStyle::CT_PushButton, &applyOpt, QSize(36, 18));
        QVERIFY(applySz.width() >= 80);

        // Unstyled menu receives translucent backdrop + Wayland blur hints
        QMenu menu;
        menu.addAction(QStringLiteral("Test Action"));
        menu.show();
        QTest::qWait(15);

        QVERIFY(menu.testAttribute(Qt::WA_TranslucentBackground));
        QVERIFY(menu.windowHandle() != nullptr);
        QCOMPARE(menu.windowHandle()->property("ENABLE_BLUR_BEHIND_HINT").toBool(), true);
        QCOMPARE(menu.windowHandle()->property("KUTE_BLUR_CORNER_RADIUS").toInt(), 8);

        style->unpolish(&menu);
        QCOMPARE(menu.windowHandle()->property("ENABLE_BLUR_BEHIND_HINT").toBool(), false);
        menu.close();

        // Menu with custom QStyleSheet must NOT be forced translucent
        QMenu styledMenu;
        styledMenu.setStyleSheet(QStringLiteral("QMenu { background: #222; }"));
        styledMenu.addAction(QStringLiteral("Styled Action"));
        styledMenu.show();
        QTest::qWait(15);
        QVERIFY(!styledMenu.testAttribute(Qt::WA_TranslucentBackground));
        styledMenu.close();
    }

    void testIconHoverAndSelectionContrast()
    {
        auto *style = new KuteStyle();
        qApp->setStyle(style);

        const auto lightPal = KdeColorScheme::loadPalette(
            QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KuteLight.colors"));
        QVERIFY(lightPal.has_value());

        QStyleOption opt;
        opt.palette = *lightPal;

        // 1. Monochrome dark icon on light mode hover (QIcon::Active) must NOT wash out
        QImage monoImg(16, 16, QImage::Format_ARGB32);
        monoImg.fill(Qt::transparent);
        monoImg.setPixelColor(8, 8, QColor(42, 47, 53, 255));
        const QPixmap monoPm = QPixmap::fromImage(monoImg);

        const QPixmap hoveredPm = style->generatedIconPixmap(QIcon::Active, monoPm, &opt);
        QCOMPARE(hoveredPm.toImage().pixelColor(8, 8), QColor(42, 47, 53, 255));

        // 2. Monochrome icon on QIcon::Selected must adapt to HighlightedText (light)
        const QPixmap selectedPm = style->generatedIconPixmap(QIcon::Selected, monoPm, &opt);
        QCOMPARE(selectedPm.toImage().pixelColor(8, 8), lightPal->color(QPalette::HighlightedText));

        // 3. Multicolor icon on QIcon::Selected must stay vibrant (not recolored)
        QImage colorImg(16, 16, QImage::Format_ARGB32);
        colorImg.fill(Qt::transparent);
        colorImg.setPixelColor(8, 8, QColor(220, 90, 40, 255));
        const QPixmap colorPm = QPixmap::fromImage(colorImg);
        const QPixmap selectedColorPm = style->generatedIconPixmap(QIcon::Selected, colorPm, &opt);
        QCOMPARE(selectedColorPm.toImage().pixelColor(8, 8), QColor(220, 90, 40, 255));

        // 4. Disabled icon must cleanly fade alpha
        const QPixmap disabledPm = style->generatedIconPixmap(QIcon::Disabled, monoPm, &opt);
        QVERIFY(disabledPm.toImage().pixelColor(8, 8).alpha() < 140);
        QVERIFY(disabledPm.toImage().pixelColor(8, 8).alpha() > 60);
    }

    void testZeroCornerRadiusWheelGuardAndDensity()
    {
        auto *style = new KuteStyle();
        TextureSettings ts;
        ts.cornerRadius = 0;
        ts.scrollbarRadius = 5;
        style->setTextureSettings(ts);
        style->setPreventUnfocusedWheelScroll(true);
        qApp->setStyle(style);

        // 1. Scrollbar radius remains decoupled from corner_radius = 0
        QCOMPARE(style->textureSettings().cornerRadius, 0);
        QCOMPARE(style->textureSettings().scrollbarRadius, 5);

        // 2. Unfocused wheel-scroll guard blocks QComboBox, QSpinBox, and QSlider wheel events
        QComboBox combo;
        combo.addItems({QStringLiteral("One"), QStringLiteral("Two")});
        combo.setCurrentIndex(0);
        QSpinBox spin;
        spin.setRange(0, 100);
        spin.setValue(10);
        QSlider slider(Qt::Horizontal);
        slider.setRange(0, 100);
        slider.setValue(25);
        style->polish(&combo);
        style->polish(&spin);
        style->polish(&slider);

        auto sendWheel = [](QWidget *w) {
            QWheelEvent ev(QPointF(5, 5), QPointF(5, 5), QPoint(), QPoint(0, 120),
                           Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
            QCoreApplication::sendEvent(w, &ev);
            return ev.isAccepted();
        };

        QVERIFY(!sendWheel(&combo));
        QCOMPARE(combo.currentIndex(), 0);
        QVERIFY(!sendWheel(&spin));
        QCOMPARE(spin.value(), 10);
        QVERIFY(!sendWheel(&slider));
        QCOMPARE(slider.value(), 25);

        // 3. Display density scales spacing and button heights cleanly
        QStyleOptionButton btnOpt;
        btnOpt.text = QStringLiteral("Apply");
        style->setDisplayDensity(DisplayDensity::Compact);
        const int compactH = style->sizeFromContents(QStyle::CT_PushButton, &btnOpt, QSize(36, 16)).height();
        const int compactSp = style->pixelMetric(QStyle::PM_LayoutHorizontalSpacing);
        style->setDisplayDensity(DisplayDensity::Comfortable);
        const int comfyH = style->sizeFromContents(QStyle::CT_PushButton, &btnOpt, QSize(36, 16)).height();
        const int comfySp = style->pixelMetric(QStyle::PM_LayoutHorizontalSpacing);
        QVERIFY(comfyH > compactH);
        QVERIFY(comfySp > compactSp);

        // 4. Tab bar style toggle round-trips cleanly
        style->setTabBarStyle(TabBarStyle::Underline);
        QCOMPARE(style->tabBarStyle(), TabBarStyle::Underline);
        style->setTabBarStyle(TabBarStyle::Card);
        QCOMPARE(style->tabBarStyle(), TabBarStyle::Card);
    }

    void testKuteLaptopHigSpacingGrid()
    {
        auto *style = new KuteStyle();
        qApp->setStyle(style);

        // Default spacious density lands on exact Kute Laptop HIG 4px base grid (docs/HIG.md)
        style->setDisplayDensity(DisplayDensity::Default);
        QCOMPARE(style->pixelMetric(QStyle::PM_LayoutHorizontalSpacing), 12);
        QCOMPARE(style->pixelMetric(QStyle::PM_LayoutVerticalSpacing), 16);
        QCOMPARE(style->pixelMetric(QStyle::PM_LayoutLeftMargin), 20);
        QCOMPARE(style->pixelMetric(QStyle::PM_ButtonMargin), 8);
        QCOMPARE(style->pixelMetric(QStyle::PM_ToolBarItemSpacing), 6);
        QCOMPARE(style->pixelMetric(QStyle::PM_CheckBoxLabelSpacing), 8);
        QCOMPARE(style->pixelMetric(QStyle::PM_IndicatorWidth), 20);
        QCOMPARE(style->pixelMetric(QStyle::PM_DialogButtonsButtonWidth), 88);
        QCOMPARE(style->pixelMetric(QStyle::PM_DialogButtonsButtonHeight), 36);
        QCOMPARE(style->pixelMetric(QStyle::PM_SplitterWidth), 8);
        QCOMPARE(style->pixelMetric(QStyle::PM_ScrollBarExtent), 12);
        QCOMPARE(style->pixelMetric(QStyle::PM_ScrollBarSliderMin), 36);
        QCOMPARE(style->styleHint(QStyle::SH_ScrollBar_Transient), 0);
        QVERIFY(style->pixelMetric(QStyle::PM_TabBarBaseHeight) >= 2);

        // Proximity grouping: companion/label tight < sibling normal < container wide
        const int tightV = style->layoutSpacing(QSizePolicy::Label, QSizePolicy::LineEdit, Qt::Vertical);
        const int tightPair = style->layoutSpacing(QSizePolicy::LineEdit, QSizePolicy::PushButton, Qt::Horizontal);
        const int normalSibling = style->layoutSpacing(QSizePolicy::PushButton, QSizePolicy::PushButton, Qt::Horizontal);
        const int groupGap = style->layoutSpacing(QSizePolicy::GroupBox, QSizePolicy::GroupBox, Qt::Vertical);
        QVERIFY(tightV < normalSibling);
        QVERIFY(tightPair < normalSibling);
        QVERIFY(groupGap > normalSibling);

        // Compact (28px) / Default (36px) / Comfortable (40px) scale monotonically
        QStyleOptionButton dotsOpt;
        dotsOpt.text = QStringLiteral("...");
        style->setDisplayDensity(DisplayDensity::Compact);
        const QSize compactDots = style->sizeFromContents(QStyle::CT_PushButton, &dotsOpt, QSize(14, 14));
        QCOMPARE(compactDots.height(), 28);
        style->setDisplayDensity(DisplayDensity::Default);
        const QSize defaultDots = style->sizeFromContents(QStyle::CT_PushButton, &dotsOpt, QSize(14, 14));
        QCOMPARE(defaultDots.height(), 36);
        style->setDisplayDensity(DisplayDensity::Comfortable);
        const QSize comfyDots = style->sizeFromContents(QStyle::CT_PushButton, &dotsOpt, QSize(14, 14));
        QCOMPARE(comfyDots.height(), 40);
        QVERIFY(compactDots.height() < defaultDots.height() && defaultDots.height() < comfyDots.height());

        // CheckBox / RadioButton minimum 32px touchpad hit target in Default density
        style->setDisplayDensity(DisplayDensity::Default);
        QStyleOptionButton cbOpt;
        cbOpt.text = QStringLiteral("Enable option");
        const QSize cbSz = style->sizeFromContents(QStyle::CT_CheckBox, &cbOpt, QSize(100, 18));
        QVERIFY(cbSz.height() >= 32);

        // Chapter 5: 1px vertical tactile press shift when motion is enabled
        QCOMPARE(style->pixelMetric(QStyle::PM_ButtonShiftHorizontal), 0);
        QCOMPARE(style->pixelMetric(QStyle::PM_ButtonShiftVertical), 1);

        // Symmetric subElementRect padding relative to QProxyStyle (preserves embedded actions & flat editors)
        style->setDisplayDensity(DisplayDensity::Default);
        QStyleOptionFrame leFramed;
        leFramed.rect = QRect(0, 0, 200, 32);
        leFramed.lineWidth = 1;
        const QRect framedContents = style->subElementRect(QStyle::SE_LineEditContents, &leFramed);
        QVERIFY(framedContents.left() >= 4 && framedContents.right() <= 195);
        QVERIFY(framedContents.height() >= 24);

        QStyleOptionFrame leFlat;
        leFlat.rect = QRect(0, 0, 200, 32);
        leFlat.lineWidth = 0;
        const QRect flatContents = style->subElementRect(QStyle::SE_LineEditContents, &leFlat);
        QCOMPARE(flatContents.width(), 200);

        // Narrow icon buttons & table checkbox cells must never collapse or go negative
        QStyleOptionButton narrowBtn;
        narrowBtn.rect = QRect(0, 0, 24, 24);
        QVERIFY(style->subElementRect(QStyle::SE_PushButtonContents, &narrowBtn).width() >= 12);

        QStyleOptionButton narrowChk;
        narrowChk.rect = QRect(0, 0, 18, 18);
        QVERIFY(style->subElementRect(QStyle::SE_CheckBoxContents, &narrowChk).width() >= 0);

        // ItemView row height scales cleanly across densities
        QStyleOptionViewItem itemOpt;
        style->setDisplayDensity(DisplayDensity::Compact);
        const int ivCompact = style->sizeFromContents(QStyle::CT_ItemViewItem, &itemOpt, QSize(100, 14)).height();
        style->setDisplayDensity(DisplayDensity::Default);
        const int ivDefault = style->sizeFromContents(QStyle::CT_ItemViewItem, &itemOpt, QSize(100, 14)).height();
        style->setDisplayDensity(DisplayDensity::Comfortable);
        const int ivComfy = style->sizeFromContents(QStyle::CT_ItemViewItem, &itemOpt, QSize(100, 14)).height();
        QVERIFY(ivCompact < ivDefault && ivDefault < ivComfy);

        // Regression test for 0.0.7.1: QTabWidget content rect clears tab bar on ALL 4 orientations
        QTabWidget tw;
        tw.addTab(new QWidget(&tw), QStringLiteral("General"));
        tw.addTab(new QWidget(&tw), QStringLiteral("Permissions"));
        tw.resize(400, 300);
        tw.show();
        QTest::qWait(10);
        QStyleOptionTabWidgetFrame twOpt;
        twOpt.initFrom(&tw);
        twOpt.tabBarSize = tw.tabBar()->sizeHint();
        twOpt.shape = QTabBar::RoundedNorth;
        QVERIFY(style->subElementRect(QStyle::SE_TabWidgetTabContents, &twOpt, &tw).top() >= twOpt.tabBarSize.height() - 2);
        twOpt.shape = QTabBar::RoundedSouth;
        QVERIFY(style->subElementRect(QStyle::SE_TabWidgetTabContents, &twOpt, &tw).bottom() <= twOpt.rect.bottom() - twOpt.tabBarSize.height() + 2);
        twOpt.tabBarSize = QSize(36, 120);
        twOpt.shape = QTabBar::RoundedWest;
        QVERIFY(style->subElementRect(QStyle::SE_TabWidgetTabContents, &twOpt, &tw).left() >= twOpt.tabBarSize.width() - 2);
        twOpt.shape = QTabBar::RoundedEast;
        QVERIFY(style->subElementRect(QStyle::SE_TabWidgetTabContents, &twOpt, &tw).right() <= twOpt.rect.right() - twOpt.tabBarSize.width() + 2);

        // Regression test for 0.0.8.1: menu bar & tab bar bottom separation metrics
        QCOMPARE(style->pixelMetric(QStyle::PM_MenuBarPanelWidth), 1);
        QCOMPARE(style->pixelMetric(QStyle::PM_TabBarBaseOverlap), 0);
        QVERIFY(style->pixelMetric(QStyle::PM_TabBarBaseHeight) >= 2);
        // Regression test for 0.0.9.1: keyboard menu tracking & tooltip delay
        QCOMPARE(style->styleHint(QStyle::SH_Menu_MouseTracking), 1);
        QCOMPARE(style->styleHint(QStyle::SH_ToolTip_WakeUpDelay), 420);
    }

    void testSeamlessCenteredTexturesAndHighContrast()
    {
        TextureEngine engine;
        TextureSettings ts;
        ts.surfaceMask = SurfaceWindow | SurfaceControls | SurfaceMenus | SurfaceToolbars | SurfaceInputs;
        ts.opacity = 0.25;
        ts.blend = TextureBlend::SoftLight;
        engine.setSettings(ts);

        const TextureType types[] = {
            TextureType::PaperGrain,
            TextureType::BrushedMetal,
            TextureType::LinenWeave,
            TextureType::FrostedGlass,
        };

        for (TextureType t : types) {
            TextureProfile prof;
            prof.type = t;
            prof.opacity = 0.25;
            prof.scale = 1.0;
            const QPixmap pm = engine.textureTileForProfile(prof, 1.0, true, nullptr);
            QVERIFY(!pm.isNull());
            const QImage img = pm.toImage();
            double sum = 0.0;
            int count = 0;
            for (int y = 0; y < img.height(); ++y) {
                for (int x = 0; x < img.width(); ++x) {
                    sum += qGray(img.pixel(x, y));
                    ++count;
                }
            }
            const double mean = sum / qMax(1, count);
            // Centered luminance around mid-gray (128) keeps SoftLight/Overlay contrast-safe
            QVERIFY2(mean >= 112.0 && mean <= 144.0,
                     qPrintable(QStringLiteral("Texture %1 mean %2 drifted from mid-gray 128")
                                    .arg(static_cast<int>(t)).arg(mean)));

            // Verify no baked vertical gradient seam (top row vs bottom row mean luminance)
            if (t == TextureType::FrostedGlass) {
                double topSum = 0.0;
                double botSum = 0.0;
                for (int x = 0; x < img.width(); ++x) {
                    topSum += qGray(img.pixel(x, 0));
                    botSum += qGray(img.pixel(x, img.height() - 1));
                }
                const double seamDelta = std::abs((topSum - botSum) / img.width());
                QVERIFY2(seamDelta < 12.0,
                         qPrintable(QStringLiteral("FrostedGlass vertical seam delta %1 too high").arg(seamDelta)));
            }
        }

        // Verify High Contrast mode completely flattens procedural textures
        QImage baseImg(64, 64, QImage::Format_ARGB32_Premultiplied);
        baseImg.fill(QColor(40, 44, 52));
        QImage hcImg = baseImg;
        {
            ts.type = TextureType::PaperGrain;
            ts.opacity = 0.45;
            engine.setSettings(ts);
            engine.setHighContrast(true);
            QPainter p(&hcImg);
            engine.paintSurfaceTexture(&p, QRectF(0, 0, 64, 64), SurfaceWindow, QColor(40, 44, 52));
        }
        QCOMPARE(hcImg, baseImg);
    }

    void testFontconfigAliasesAndEscaping()
    {
        ThemeSettings s;
        s.overrideFonts = true;
        s.generalFont = QStringLiteral("IBM Plex Sans,10,-1,5,500,0,0,0,0,0");
        s.serifFont = QStringLiteral("IBM Plex Serif");
        s.fixedFont = QStringLiteral("IBM Plex Mono,10,-1,5,400,0,0,0,0,0");
        s.fontAntialiasing = true;
        s.fontHinting = QStringLiteral("hintslight");
        s.fontSubpixelRgb = QStringLiteral("rgb");
        s.fontDpi = 96;

        const QString xml = Config::generateFontconfigXml(s);
        QVERIFY(xml.contains(QStringLiteral("<family>sans-serif</family>")));
        QVERIFY(xml.contains(QStringLiteral("<family>system-ui</family>")));
        QVERIFY(xml.contains(QStringLiteral("<family>IBM Plex Sans</family>")));
        QVERIFY(xml.contains(QStringLiteral("<family>serif</family>")));
        QVERIFY(xml.contains(QStringLiteral("<family>IBM Plex Serif</family>")));
        QVERIFY(xml.contains(QStringLiteral("<family>monospace</family>")));
        QVERIFY(xml.contains(QStringLiteral("<family>IBM Plex Mono</family>")));
        QVERIFY(xml.contains(QStringLiteral("<const>lcddefault</const>")));
        QVERIFY(Config::fontconfigFile().endsWith(QStringLiteral("/fontconfig/fonts.conf")));

        QVERIFY(!xml.contains(QStringLiteral("name=\"dpi\"")));
        QVERIFY(xml.contains(QStringLiteral("<edit name=\"embeddedbitmap\" mode=\"assign\"><bool>false</bool></edit>")));

        s.fontSubpixelRgb = QStringLiteral("none");
        const QString xmlGray = Config::generateFontconfigXml(s);
        QVERIFY(xmlGray.contains(QStringLiteral("<edit name=\"rgba\" mode=\"assign\"><const>none</const></edit>")));
        QVERIFY(xmlGray.contains(QStringLiteral("<edit name=\"lcdfilter\" mode=\"assign\"><const>lcdnone</const></edit>")));

        s.fontLiftRegularToMedium = true;
        const QString xmlLift = Config::generateFontconfigXml(s);
        QVERIFY(xmlLift.contains(QStringLiteral("<selectfont>")));
        QVERIFY(xmlLift.contains(QStringLiteral("<glob>*/IBMPlexSans-Regular.ttf</glob>")));
        QVERIFY(!xmlLift.contains(QStringLiteral("<match target=\"pattern\">")));

        s.overrideFonts = false;
        const QString xmlNoAlias = Config::generateFontconfigXml(s);
        QVERIFY(!xmlNoAlias.contains(QStringLiteral("<alias>")));
    }

    void testOffscreenStyleRenderDarkAndLight()
    {
        const QPixmap darkShot = renderShowcase(
            QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KuteDark.colors"),
            QStringLiteral("Kute 0.2.1 — Kute Dark (Unified Compact Bar Rhythm)")
        );
        QVERIFY(!darkShot.isNull());
        const QString darkOut = qEnvironmentVariable("KUTE_PREVIEW_DARK_OUT");
        if (!darkOut.isEmpty()) {
            QVERIFY(darkShot.save(darkOut));
        }

        const QPixmap lightShot = renderShowcase(
            QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KuteLight.colors"),
            QStringLiteral("Kute 0.2.1 — Kute Light (Unified Compact Bar Rhythm)")
        );
        QVERIFY(!lightShot.isNull());
        const QString lightOut = qEnvironmentVariable("KUTE_PREVIEW_LIGHT_OUT");
        if (!lightOut.isEmpty()) {
            QVERIFY(lightShot.save(lightOut));
        }
    }

    void testLightweightDefaultsAndZeroOverheadAnimator()
    {
        // Default configuration is opaque & zero-blur per Kute Laptop HIG (docs/HIG.md)
        const TextureSettings defaults;
        QCOMPARE(defaults.blurBehindMenus, false);
        QCOMPARE(defaults.blurBehindWindows, false);
        QCOMPARE(defaults.menuOpacity, 1.0);
        QCOMPARE(defaults.windowOpacity, 1.0);

        // Static widgets must not allocate tracking entries in KuteAnimator
        KuteAnimator anim;
        anim.setEnabled(true);
        anim.setDurationMs(80);
        QPushButton staticBtn(QStringLiteral("Static"));
        QCOMPARE(anim.hoverProgress(&staticBtn, false), 0.0);
        QCOMPARE(anim.focusProgress(&staticBtn, false), 0.0);
        QCOMPARE(anim.trackedWidgetCount(), 0);

        // Fast isSurfaceTextured() early-out checks
        TextureEngine engine;
        TextureSettings ts;
        ts.type = TextureType::None;
        engine.setSettings(ts);
        QCOMPARE(engine.isSurfaceTextured(SurfaceWindow), false);
        ts.type = TextureType::PaperGrain;
        ts.opacity = 0.08;
        ts.surfaceMask = SurfaceWindow;
        engine.setSettings(ts);
        QCOMPARE(engine.isSurfaceTextured(SurfaceWindow), true);
        QCOMPARE(engine.isSurfaceTextured(SurfaceControls), false);
        engine.setHighContrast(true);
        QCOMPARE(engine.isSurfaceTextured(SurfaceWindow), false);
    }

    void testGradientFillConfigAndBrush()
    {
        QCOMPARE(Config::gradientModeToString(GradientFillMode::Vertical), QStringLiteral("vertical"));
        QCOMPARE(Config::gradientModeFromString(QStringLiteral("horizontal")), GradientFillMode::Horizontal);
        QCOMPARE(Config::gradientModeFromString(QStringLiteral("diagonal")), GradientFillMode::Diagonal);
        QCOMPARE(Config::gradientModeFromString(QStringLiteral("radial")), GradientFillMode::Radial);
        QCOMPARE(Config::gradientModeFromString(QStringLiteral("none")), GradientFillMode::None);

        TextureEngine engine;
        TextureSettings ts;
        const QRectF r(0, 0, 120, 32);
        const QColor base(60, 100, 150);

        ts.gradientMode = GradientFillMode::None;
        ts.gradientStrength = 0.12;
        engine.setSettings(ts);
        QCOMPARE(engine.makeGradientBrush(r, base).style(), Qt::SolidPattern);

        ts.gradientMode = GradientFillMode::Vertical;
        engine.setSettings(ts);
        QCOMPARE(engine.makeGradientBrush(r, base).style(), Qt::LinearGradientPattern);

        ts.gradientMode = GradientFillMode::Radial;
        engine.setSettings(ts);
        QCOMPARE(engine.makeGradientBrush(r, base).style(), Qt::RadialGradientPattern);

        // 3-stop gradient must preserve exact baseColor at midpoint 0.50 and keep hue intact
        ts.gradientMode = GradientFillMode::Vertical;
        engine.setSettings(ts);
        const QBrush vb = engine.makeGradientBrush(r, base);
        QCOMPARE(vb.style(), Qt::LinearGradientPattern);
        const auto *grad = vb.gradient();
        QVERIFY(grad != nullptr);
        const QGradientStops stops = grad->stops();
        QCOMPARE(stops.size(), 3);
        QCOMPARE(stops.at(1).first, 0.50);
        QCOMPARE(stops.at(1).second.rgb(), base.rgb());
        QVERIFY(stops.at(0).second.lightnessF() > stops.at(2).second.lightnessF());
        QVERIFY(qAbs(stops.at(0).second.hslHueF() - base.hslHueF()) < 0.02);

        // Sunken gradient must invert top/bottom endpoints
        const QGradientStops sunkenStops = engine.makeGradientBrush(r, base, true).gradient()->stops();
        QVERIFY(sunkenStops.at(0).second.lightnessF() < sunkenStops.at(2).second.lightnessF());

        engine.setHighContrast(true);
        QCOMPARE(engine.isGradientActive(), false);
        QCOMPARE(engine.makeGradientBrush(r, base).style(), Qt::SolidPattern);
    }

    void testSeasonalWinterFrostEffect()
    {
        QCOMPARE(Config::seasonalEffectToString(SeasonalEffect::None), QStringLiteral("none"));
        QCOMPARE(Config::seasonalEffectToString(SeasonalEffect::WinterFrost), QStringLiteral("winter_frost"));
        QCOMPARE(Config::seasonalEffectFromString(QStringLiteral("winter_frost")), SeasonalEffect::WinterFrost);
        QCOMPARE(Config::seasonalEffectFromString(QStringLiteral("none")), SeasonalEffect::None);

        const TextureSettings defaults;
        QCOMPARE(defaults.seasonalEffect, SeasonalEffect::None);

        // Render an opt-in Winter Frost preview for visual verification
        const QString darkScheme = QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KuteDark.colors");
        KdeDecorationColors deco;
        const auto palOpt = KdeColorScheme::loadPalette(darkScheme, &deco);
        QVERIFY(palOpt.has_value());
        const QPalette pal = *palOpt;
        qApp->setPalette(pal);

        auto *style = new KuteStyle();
        TextureSettings ts;
        ts.type = TextureType::PaperGrain;
        ts.opacity = 0.06;
        ts.cornerRadius = 10;
        ts.gradientMode = GradientFillMode::Vertical;
        ts.gradientStrength = 0.06;
        ts.seasonalEffect = SeasonalEffect::WinterFrost;
        ts.surfaceMask = SurfaceAll;
        style->setTextureSettings(ts);
        qApp->setStyle(style);

        QWidget win;
        win.setPalette(pal);
        win.setAutoFillBackground(true);
        win.resize(560, 220);
        auto *lay = new QVBoxLayout(&win);
        lay->setContentsMargins(20, 20, 20, 20);
        lay->setSpacing(14);
        auto *title = new QLabel(QStringLiteral("Kute 0.2.1 — Winter Frost Edge Effect (Opt-In, Zero Idle CPU)"), &win);
        QFont tf = title->font(); tf.setBold(true); title->setFont(tf);
        lay->addWidget(title);
        auto *input = new QLineEdit(&win);
        input->setText(QStringLiteral("Hover icons, tabs & buttons to test light/dark contrast"));
        input->setMinimumHeight(38);
        lay->addWidget(input);
        auto *btnRow = new QHBoxLayout();
        auto *sec = new QPushButton(QStringLiteral("Secondary"), &win);
        auto *pri = new QPushButton(QStringLiteral("Primary Action"), &win);
        pri->setDefault(true);
        btnRow->addWidget(sec);
        btnRow->addWidget(pri);
        lay->addLayout(btnRow);
        win.show();
        QTest::qWait(25);
        const QPixmap frostShot = win.grab();
        QVERIFY(!frostShot.isNull());
        const QString frostOut = qEnvironmentVariable("KUTE_PREVIEW_FROST_OUT");
        if (!frostOut.isEmpty()) {
            QVERIFY(frostShot.save(frostOut));
        }

        // Verify new seasonal customization defaults
        QCOMPARE(defaults.seasonalIntensity, 0.70);
        QVERIFY(defaults.seasonalSnowCap);
        QVERIFY(defaults.seasonalCornerFrost);

        // Render a light-mode Winter Frost + Pill TabBar preview for visual verification
        const QString lightScheme = QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KuteLight.colors");
        KdeDecorationColors lightDeco;
        const auto lightPalOpt = KdeColorScheme::loadPalette(lightScheme, &lightDeco);
        QVERIFY(lightPalOpt.has_value());
        const QPalette lightPal = *lightPalOpt;
        qApp->setPalette(lightPal);

        auto *lightStyle = new KuteStyle();
        lightStyle->setTextureSettings(ts);
        lightStyle->setTabBarStyle(TabBarStyle::Pill);
        lightStyle->setDisplayDensity(DisplayDensity::Default);
        qApp->setStyle(lightStyle);

        QWidget lwin;
        lwin.setPalette(lightPal);
        lwin.setAutoFillBackground(true);
        lwin.resize(560, 260);
        auto *llay = new QVBoxLayout(&lwin);
        llay->setContentsMargins(20, 20, 20, 20);
        llay->setSpacing(14);
        auto *ltitle = new QLabel(QStringLiteral("Kute 0.2.1 — Light Mode Winter Frost + Pill Tabs"), &lwin);
        QFont ltf = ltitle->font(); ltf.setBold(true); ltitle->setFont(ltf);
        llay->addWidget(ltitle);

        auto *tabs = new QTabBar(&lwin);
        tabs->setDrawBase(false);
        tabs->addTab(QStringLiteral("Overview"));
        tabs->addTab(QStringLiteral("Appearance"));
        tabs->addTab(QStringLiteral("Seasonal"));
        llay->addWidget(tabs);

        auto *linput = new QLineEdit(&lwin);
        linput->setText(QStringLiteral("Hover icons, tabs & buttons to test light/dark contrast"));
        linput->setMinimumHeight(38);
        llay->addWidget(linput);
        auto *lbtnRow = new QHBoxLayout();
        auto *lsec = new QPushButton(QStringLiteral("Secondary"), &lwin);
        auto *lpri = new QPushButton(QStringLiteral("Primary Action"), &lwin);
        lpri->setDefault(true);
        lbtnRow->addWidget(lsec);
        lbtnRow->addWidget(lpri);
        llay->addLayout(lbtnRow);
        lwin.show();
        QTest::qWait(25);
        const QPixmap lightFrostShot = lwin.grab();
        QVERIFY(!lightFrostShot.isNull());
        const QString lightFrostOut = qEnvironmentVariable("KUTE_PREVIEW_FROST_LIGHT_OUT");
        if (!lightFrostOut.isEmpty()) {
            QVERIFY(lightFrostShot.save(lightFrostOut));
        }
    }

    void testTabHeightMatchesButtonsAcrossDensities()
    {
        auto *style = new KuteStyle();
        qApp->setStyle(style);

        const struct {
            DisplayDensity density;
            int expectedMinH;
        } cases[] = {
            { DisplayDensity::Compact,     28 },
            { DisplayDensity::Default,     36 },
            { DisplayDensity::Comfortable, 40 },
        };

        style->setTabBarStyle(TabBarStyle::Card);
        for (const auto &c : cases) {
            style->setDisplayDensity(c.density);
            QStyleOptionButton btnOpt;
            btnOpt.text = QStringLiteral("Apply");
            const QSize btnSz = style->sizeFromContents(QStyle::CT_PushButton, &btnOpt, QSize(40, 16), nullptr);

            QStyleOptionTab tabOpt;
            tabOpt.text = QStringLiteral("Apply");
            const QSize tabSz = style->sizeFromContents(QStyle::CT_TabBarTab, &tabOpt, QSize(40, 16), nullptr);

            QCOMPARE(btnSz.height(), c.expectedMinH);
            QCOMPARE(tabSz.height(), btnSz.height());
        }
    }

    void testKuteHigSurfaceTiersAndCriticallyDampedAnimator()
    {
        // 1. Verify 0.4.0 Swiss Flat defaults (pure monochrome canvas, zero sheen/shadows/glow)
        const TextureSettings defaults;
        QCOMPARE(defaults.surfaceTintStrength, 0.0);
        QVERIFY(defaults.wellInnerShadows);
        QVERIFY(defaults.pointerGlow);

        // 2. Verify critically damped spring curve monotonicity & zero overshoot
        QCOMPARE(KuteAnimator::criticallyDampedCurve(0.0), 0.0);
        QCOMPARE(KuteAnimator::criticallyDampedCurve(1.0), 1.0);
        qreal prev = 0.0;
        for (int i = 1; i <= 20; ++i) {
            const qreal v = KuteAnimator::criticallyDampedCurve(qreal(i) / 20.0);
            QVERIFY(v >= prev);
            QVERIFY(v <= 1.0);
            prev = v;
        }
        // Fast initial response (past 50% by t=0.30)
        QVERIFY(KuteAnimator::criticallyDampedCurve(0.30) > 0.50);

        // 3. Verify zero-idle-CPU pointer tracking with 3px threshold
        KuteAnimator anim;
        QWidget dummy;
        QVERIFY(!anim.pointerPos(&dummy).has_value());
        QVERIFY(anim.updatePointerPos(&dummy, QPointF(20.0, 12.0)));
        QVERIFY(anim.pointerPos(&dummy).has_value());
        QCOMPARE(*anim.pointerPos(&dummy), QPointF(20.0, 12.0));
        QVERIFY(!anim.updatePointerPos(&dummy, QPointF(21.0, 12.5))); // < 3px throttled
        QVERIFY(anim.updatePointerPos(&dummy, QPointF(26.0, 12.0)));  // >= 3px updates
        anim.clearPointerPos(&dummy);
        QVERIFY(!anim.pointerPos(&dummy).has_value());

        // 4. Render 0.2.1 Kute Laptop HIG Showcase (Sunken Wells + Sculpted Controls + Segmented Tabs)
        const QString darkScheme = QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KuteCatppuccinMocha.colors");
        KdeDecorationColors deco;
        const auto palOpt = KdeColorScheme::loadPalette(darkScheme, &deco);
        QVERIFY(palOpt.has_value());
        const QPalette pal = *palOpt;
        qApp->setPalette(pal);

        auto *style = new KuteStyle();
        TextureSettings ts;
        ts.type = TextureType::PaperGrain;
        ts.opacity = 0.06;
        ts.cornerRadius = 8;
        ts.surfaceTintStrength = 0.045;
        ts.wellInnerShadows = true;
        ts.pointerGlow = true;
        ts.gradientMode = GradientFillMode::Vertical;
        ts.gradientStrength = 0.06;
        style->setTextureSettings(ts);
        style->setTabBarStyle(TabBarStyle::Segmented);
        style->setDisplayDensity(DisplayDensity::Default);
        qApp->setStyle(style);

        QWidget win;
        win.setPalette(pal);
        win.setAutoFillBackground(true);
        win.resize(580, 310);
        auto *lay = new QVBoxLayout(&win);
        lay->setContentsMargins(18, 18, 18, 18);
        lay->setSpacing(12);

        auto *title = new QLabel(QStringLiteral("Kute 0.2.1 — Qt6 Laptop HIG (Sunken Wells • Sculpted Controls)"), &win);
        QFont tf = title->font(); tf.setBold(true); title->setFont(tf);
        lay->addWidget(title);

        auto *tabs = new QTabBar(&win);
        tabs->setDrawBase(false);
        tabs->addTab(QStringLiteral("Base Canvas"));
        tabs->addTab(QStringLiteral("Sunken Wells"));
        tabs->addTab(QStringLiteral("Sculpted Controls"));
        lay->addWidget(tabs);

        auto *wellBox = new QGroupBox(QStringLiteral("Sunken Well Container"), &win);
        auto *wLay = new QVBoxLayout(wellBox);
        wLay->setSpacing(10);

        auto *le = new QLineEdit(wellBox);
        le->setText(QStringLiteral("Input well with hairline + soft top inner shadow"));
        wLay->addWidget(le);

        auto *slider = new QSlider(Qt::Horizontal, wellBox);
        slider->setRange(0, 100);
        slider->setValue(62);
        wLay->addWidget(slider);

        auto *btnRow = new QHBoxLayout();
        auto *stdBtn = new QPushButton(QStringLiteral("Standard"), wellBox);
        auto *togBtn = new QPushButton(QStringLiteral("Checked state"), wellBox);
        togBtn->setCheckable(true);
        togBtn->setChecked(true);
        auto *ctaBtn = new QPushButton(QStringLiteral("Primary action"), wellBox);
        ctaBtn->setDefault(true);
        btnRow->addWidget(stdBtn);
        btnRow->addWidget(togBtn);
        btnRow->addWidget(ctaBtn);
        wLay->addLayout(btnRow);

        lay->addWidget(wellBox);
        win.show();
        QTest::qWait(25);
        const QPixmap matShot = win.grab();
        QVERIFY(!matShot.isNull());
        const QString matOut = qEnvironmentVariable("KUTE_PREVIEW_MATERIALS_OUT");
        if (!matOut.isEmpty()) {
            QVERIFY(matShot.save(matOut));
        }
    }

    void testV022SeasonalCoverageSelectionOpacityAndProgressBarSpacing()
    {
        // 1. Verify selectionOpacity round-trips cleanly through ThemeConfig
        ThemeSettings s;
        QCOMPARE(s.texture.selectionOpacity, 0.80);
        s.texture.selectionOpacity = 0.55;
        s.texture.seasonalEffect = SeasonalEffect::WinterFrost;
        s.texture.seasonalIntensity = 0.90;
        s.texture.seasonalSnowCap = true;
        s.texture.seasonalCornerFrost = true;
        QVERIFY(Config::save(s));

        const ThemeSettings reloaded = Config::load();
        QVERIFY(qAbs(reloaded.texture.selectionOpacity - 0.55) < 0.001);

        // 2. Load KuteDark palette
        KdeDecorationColors deco;
        const auto palOpt = KdeColorScheme::loadPalette(
            QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KuteDark.colors"), &deco);
        QVERIFY(palOpt.has_value());
        const QPalette darkPal = *palOpt;

        // 3. Verify translucent selection actually blends differently than opaque selection
        KuteStyle styleOpaque;
        TextureSettings tsOpaque = s.texture;
        tsOpaque.selectionOpacity = 1.0;
        tsOpaque.seasonalEffect = SeasonalEffect::None;
        styleOpaque.setTextureSettings(tsOpaque);

        KuteStyle styleTrans;
        TextureSettings tsTrans = s.texture;
        tsTrans.selectionOpacity = 0.45;
        tsTrans.seasonalEffect = SeasonalEffect::None;
        styleTrans.setTextureSettings(tsTrans);

        QImage imgOpaque(180, 40, QImage::Format_ARGB32_Premultiplied);
        QImage imgTrans(180, 40, QImage::Format_ARGB32_Premultiplied);
        imgOpaque.fill(darkPal.color(QPalette::Base));
        imgTrans.fill(darkPal.color(QPalette::Base));

        QStyleOptionViewItem vopt;
        vopt.rect = QRect(4, 4, 172, 32);
        vopt.state = QStyle::State_Enabled | QStyle::State_Selected | QStyle::State_Active;
        vopt.palette = darkPal;

        {
            QPainter p1(&imgOpaque);
            styleOpaque.drawPrimitive(QStyle::PE_PanelItemViewItem, &vopt, &p1, nullptr);
            QPainter p2(&imgTrans);
            styleTrans.drawPrimitive(QStyle::PE_PanelItemViewItem, &vopt, &p2, nullptr);
        }
        const QColor cOp = imgOpaque.pixelColor(90, 20);
        const QColor cTr = imgTrans.pixelColor(90, 20);
        QVERIFY(cOp != cTr);

        // 4. Verify micro-frost renders cleanly across controls & thin Dolphin-style progress bar gets top breathing room
        KuteStyle styleFrost;
        TextureSettings tsFrost = s.texture;
        tsFrost.selectionOpacity = 0.72;
        tsFrost.seasonalEffect = SeasonalEffect::WinterFrost;
        tsFrost.seasonalIntensity = 0.95;
        tsFrost.seasonalSnowCap = true;
        tsFrost.seasonalCornerFrost = true;
        styleFrost.setTextureSettings(tsFrost);

        QStyleOptionProgressBar pbSlim;
        pbSlim.rect = QRect(0, 0, 180, 8);
        pbSlim.minimum = 0;
        pbSlim.maximum = 100;
        pbSlim.progress = 42;
        pbSlim.state = QStyle::State_Enabled | QStyle::State_Horizontal;
        pbSlim.palette = darkPal;

        QImage pbImg(180, 8, QImage::Format_ARGB32_Premultiplied);
        pbImg.fill(Qt::transparent);
        {
            QPainter pp(&pbImg);
            styleFrost.drawControl(QStyle::CE_ProgressBarGroove, &pbSlim, &pp, nullptr);
            styleFrost.drawControl(QStyle::CE_ProgressBarContents, &pbSlim, &pp, nullptr);
        }
        // Top 1 px row should remain transparent due to slim bar breathing room
        QCOMPARE(pbImg.pixelColor(90, 0).alpha(), 0);
        QVERIFY(pbImg.pixelColor(30, 5).alpha() > 0);

        // 5. Verify CT_ProgressBar HIG height
        QStyleOptionProgressBar pbStd = pbSlim;
        pbStd.textVisible = true;
        pbStd.text = QStringLiteral("42%");
        const QSize stdSz = styleFrost.sizeFromContents(QStyle::CT_ProgressBar, &pbStd, QSize(120, 12), nullptr);
        QVERIFY(stdSz.height() >= 20);

        // 6. Render comprehensive 0.2.2 preview image
        const QString outPath = qEnvironmentVariable("KUTE_PREVIEW_022_OUT");
        if (!outPath.isEmpty()) {
            QImage canvas(540, 320, QImage::Format_ARGB32_Premultiplied);
            canvas.fill(darkPal.color(QPalette::Window));
            QPainter p(&canvas);
            p.setRenderHint(QPainter::Antialiasing, true);

            TextureEngine tex;
            tex.setSettings(tsFrost);
            tex.paintWinterFrostOverlay(&p, QRectF(canvas.rect()), QPainterPath(), true, true, true, true, false);

            // Checkboxes & Radio buttons
            QStyleOptionButton chkOn;
            chkOn.rect = QRect(24, 28, 20, 20);
            chkOn.state = QStyle::State_Enabled | QStyle::State_On;
            chkOn.palette = darkPal;
            styleFrost.drawPrimitive(QStyle::PE_IndicatorCheckBox, &chkOn, &p, nullptr);

            QStyleOptionButton chkOff = chkOn;
            chkOff.rect = QRect(56, 28, 20, 20);
            chkOff.state = QStyle::State_Enabled | QStyle::State_Off;
            styleFrost.drawPrimitive(QStyle::PE_IndicatorCheckBox, &chkOff, &p, nullptr);

            QStyleOptionButton radOn;
            radOn.rect = QRect(96, 28, 20, 20);
            radOn.state = QStyle::State_Enabled | QStyle::State_On;
            radOn.palette = darkPal;
            styleFrost.drawPrimitive(QStyle::PE_IndicatorRadioButton, &radOn, &p, nullptr);

            QStyleOptionButton radOff = radOn;
            radOff.rect = QRect(128, 28, 20, 20);
            radOff.state = QStyle::State_Enabled | QStyle::State_Off;
            styleFrost.drawPrimitive(QStyle::PE_IndicatorRadioButton, &radOff, &p, nullptr);

            p.setPen(darkPal.color(QPalette::WindowText));
            p.drawText(QRect(24, 54, 170, 18), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Checks / Radios Frost"));

            // ComboBox & SpinBox
            QStyleOptionComboBox cb;
            cb.rect = QRect(24, 88, 180, 36);
            cb.state = QStyle::State_Enabled;
            cb.palette = darkPal;
            cb.currentText = QStringLiteral("Winter Frost");
            styleFrost.drawComplexControl(QStyle::CC_ComboBox, &cb, &p, nullptr);
            p.setPen(darkPal.color(QPalette::ButtonText));
            p.drawText(QRect(38, 88, 130, 36), Qt::AlignLeft | Qt::AlignVCenter, cb.currentText);

            QStyleOptionSpinBox sb;
            sb.rect = QRect(24, 136, 180, 36);
            sb.state = QStyle::State_Enabled;
            sb.palette = darkPal;
            styleFrost.drawComplexControl(QStyle::CC_SpinBox, &sb, &p, nullptr);
            p.setPen(darkPal.color(QPalette::Text));
            p.drawText(QRect(38, 136, 110, 36), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("72% Opacity"));

            // Dropdown menu panel with translucent selected item + frost
            QStyleOptionMenuItem menuPanel;
            menuPanel.rect = QRect(230, 24, 286, 132);
            menuPanel.state = QStyle::State_Enabled;
            menuPanel.palette = darkPal;
            styleFrost.drawPrimitive(QStyle::PE_PanelMenu, &menuPanel, &p, nullptr);

            const QStringList mItems = {QStringLiteral("Open in New Tab"), QStringLiteral("Move to Trash"), QStringLiteral("Properties")};
            for (int i = 0; i < mItems.size(); ++i) {
                QStyleOptionMenuItem mi;
                mi.rect = QRect(236, 36 + i * 36, 274, 36);
                mi.menuItemType = QStyleOptionMenuItem::Normal;
                mi.text = mItems.at(i);
                mi.palette = darkPal;
                mi.state = QStyle::State_Enabled | (i == 0 ? QStyle::State_Selected : QStyle::State_None);
                styleFrost.drawControl(QStyle::CE_MenuItem, &mi, &p, nullptr);
            }

            // Dolphin-style selected folder item (translucent selection)
            QStyleOptionViewItem folderOpt;
            folderOpt.rect = QRect(24, 198, 190, 40);
            folderOpt.state = QStyle::State_Enabled | QStyle::State_Selected | QStyle::State_Active;
            folderOpt.palette = darkPal;
            styleFrost.drawPrimitive(QStyle::PE_PanelItemViewItem, &folderOpt, &p, nullptr);
            p.setPen(darkPal.color(QPalette::HighlightedText));
            p.drawText(folderOpt.rect.adjusted(14, 0, -14, 0), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Projects (72%)"));

            // Dolphin Places panel capacity bar spacing simulation
            QRect placesCard(230, 184, 286, 62);
            p.setPen(QPen(darkPal.color(QPalette::Mid), 1.0));
            p.setBrush(darkPal.color(QPalette::Base));
            p.drawRoundedRect(placesCard, 6.0, 6.0);
            p.setPen(darkPal.color(QPalette::Text));
            p.drawText(QRect(246, 196, 248, 20), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("58.9 GiB Internal Drive"));
            QStyleOptionProgressBar placesBar;
            placesBar.rect = QRect(246, 218, 254, 8);
            placesBar.minimum = 0;
            placesBar.maximum = 100;
            placesBar.progress = 42;
            placesBar.state = QStyle::State_Enabled | QStyle::State_Horizontal;
            placesBar.palette = darkPal;
            styleFrost.drawControl(QStyle::CE_ProgressBarGroove, &placesBar, &p, nullptr);
            styleFrost.drawControl(QStyle::CE_ProgressBarContents, &placesBar, &p, nullptr);

            // Standard labeled progress bar with Winter Frost
            QStyleOptionProgressBar stdPb;
            stdPb.rect = QRect(24, 268, 492, 24);
            stdPb.minimum = 0;
            stdPb.maximum = 100;
            stdPb.progress = 68;
            stdPb.text = QStringLiteral("68% — Frosted Progress Bar");
            stdPb.textVisible = true;
            stdPb.state = QStyle::State_Enabled | QStyle::State_Horizontal;
            stdPb.palette = darkPal;
            styleFrost.drawControl(QStyle::CE_ProgressBarGroove, &stdPb, &p, nullptr);
            styleFrost.drawControl(QStyle::CE_ProgressBarContents, &stdPb, &p, nullptr);
            styleFrost.drawControl(QStyle::CE_ProgressBarLabel, &stdPb, &p, nullptr);

            QVERIFY(canvas.save(outPath));
        }
    }

    void testV023SelectionNeverBlackOrWhiteInDarkAndLight()
    {
        KdeDecorationColors deco;
        const auto darkOpt = KdeColorScheme::loadPalette(
            QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KuteDark.colors"), &deco);
        const auto lightOpt = KdeColorScheme::loadPalette(
            QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KuteLight.colors"), &deco);
        QVERIFY(darkOpt.has_value());
        QVERIFY(lightOpt.has_value());
        const QPalette darkPal = *darkOpt;
        const QPalette lightPal = *lightOpt;

        KuteStyle style;
        TextureSettings ts;
        ts.selectionOpacity = 0.80;
        ts.seasonalEffect = SeasonalEffect::None;
        style.setTextureSettings(ts);

        const auto verifySelection = [&](const QPalette &pal, QStyleOptionViewItem::ViewItemPosition pos, const char *label) {
            QImage img(160, 36, QImage::Format_ARGB32_Premultiplied);
            img.fill(pal.color(QPalette::Base));
            QStyleOptionViewItem vopt;
            vopt.rect = QRect(0, 0, 160, 36);
            vopt.state = QStyle::State_Enabled | QStyle::State_Selected | QStyle::State_Active;
            vopt.palette = pal;
            vopt.viewItemPosition = pos;
            {
                QPainter painter(&img);
                style.drawPrimitive(QStyle::PE_PanelItemViewItem, &vopt, &painter, nullptr);
            }
            const QColor c = img.pixelColor(80, 18);
            const QColor base = pal.color(QPalette::Base);
            QVERIFY2(c != base, label);
            // Both KuteDark (#5A9CF0) and KuteLight (#1F64B8) have clearly blue-tinted highlights
            QVERIFY2(c.blue() > c.red() + 40, label);
        };

        verifySelection(darkPal, QStyleOptionViewItem::OnlyOne, "dark OnlyOne");
        verifySelection(darkPal, QStyleOptionViewItem::Beginning, "dark Beginning");
        verifySelection(darkPal, QStyleOptionViewItem::Middle, "dark Middle");
        verifySelection(darkPal, QStyleOptionViewItem::End, "dark End");
        verifySelection(lightPal, QStyleOptionViewItem::OnlyOne, "light OnlyOne");
        verifySelection(lightPal, QStyleOptionViewItem::Beginning, "light Beginning");
        verifySelection(lightPal, QStyleOptionViewItem::Middle, "light Middle");
        verifySelection(lightPal, QStyleOptionViewItem::End, "light End");

        const QString outPath = qEnvironmentVariable("KUTE_PREVIEW_023_OUT");
        if (!outPath.isEmpty()) {
            QImage canvas(520, 210, QImage::Format_ARGB32_Premultiplied);
            QPainter p(&canvas);
            p.fillRect(0, 0, 260, 210, darkPal.color(QPalette::Window));
            p.fillRect(260, 0, 260, 210, lightPal.color(QPalette::Window));

            const auto paintSide = [&](int xOff, const QPalette &pal, const QString &title) {
                p.setPen(pal.color(QPalette::WindowText));
                p.drawText(QRect(xOff + 16, 12, 228, 22), Qt::AlignLeft | Qt::AlignVCenter, title);

                // Icon / single item selection
                QStyleOptionViewItem single;
                single.rect = QRect(xOff + 16, 44, 228, 38);
                single.state = QStyle::State_Enabled | QStyle::State_Selected | QStyle::State_Active;
                single.palette = pal;
                single.viewItemPosition = QStyleOptionViewItem::OnlyOne;
                style.drawPrimitive(QStyle::PE_PanelItemViewItem, &single, &p, nullptr);
                p.setPen(pal.color(QPalette::HighlightedText));
                p.drawText(single.rect.adjusted(12, 0, -12, 0), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Single Item (Active)"));

                // Multi-column Beginning / Middle / End (non-QTreeView)
                const QStyleOptionViewItem::ViewItemPosition cols[3] = {
                    QStyleOptionViewItem::Beginning,
                    QStyleOptionViewItem::Middle,
                    QStyleOptionViewItem::End
                };
                for (int i = 0; i < 3; ++i) {
                    QStyleOptionViewItem colOpt;
                    colOpt.rect = QRect(xOff + 16 + i * 76, 94, 76, 36);
                    colOpt.state = QStyle::State_Enabled | QStyle::State_Selected | QStyle::State_Active;
                    colOpt.palette = pal;
                    colOpt.viewItemPosition = cols[i];
                    style.drawPrimitive(QStyle::PE_PanelItemViewItem, &colOpt, &p, nullptr);
                }
                p.setPen(pal.color(QPalette::HighlightedText));
                p.drawText(QRect(xOff + 28, 94, 200, 36), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Multi-Col Row (Active)"));

                // Inactive selection
                QStyleOptionViewItem inact;
                inact.rect = QRect(xOff + 16, 142, 228, 36);
                inact.state = QStyle::State_Enabled | QStyle::State_Selected;
                inact.palette = pal;
                inact.viewItemPosition = QStyleOptionViewItem::OnlyOne;
                style.drawPrimitive(QStyle::PE_PanelItemViewItem, &inact, &p, nullptr);
                p.setPen(pal.color(QPalette::Inactive, QPalette::HighlightedText));
                p.drawText(inact.rect.adjusted(12, 0, -12, 0), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Single Item (Inactive)"));
            };

            paintSide(0, darkPal, QStringLiteral("KuteDark (80% Opacity)"));
            paintSide(260, lightPal, QStringLiteral("KuteLight (80% Opacity)"));
            QVERIFY(canvas.save(outPath));
        }
    }

    void testV030GtkThemeAndSettingsSync()
    {
        // 1. Verify bundled Kute GTK 3/4 theme files exist
        QVERIFY(QFileInfo::exists(QStringLiteral(KUTE_SOURCE_DIR "/data/gtk/Kute/index.theme")));
        QVERIFY(QFileInfo::exists(QStringLiteral(KUTE_SOURCE_DIR "/data/gtk/Kute/gtk-3.0/gtk.css")));
        QVERIFY(QFileInfo::exists(QStringLiteral(KUTE_SOURCE_DIR "/data/gtk/Kute/gtk-3.0/gtk-dark.css")));
        QVERIFY(QFileInfo::exists(QStringLiteral(KUTE_SOURCE_DIR "/data/gtk/Kute/gtk-4.0/gtk.css")));
        QVERIFY(QFileInfo::exists(QStringLiteral(KUTE_SOURCE_DIR "/data/gtk/Kute/gtk-4.0/gtk-dark.css")));
        QVERIFY(QFileInfo::exists(QStringLiteral(KUTE_SOURCE_DIR "/data/gtk/LICENSE-adw-gtk3")));

        // 2. Verify GtkSettings defaults to opt-in OFF and round-trips through Config
        ThemeSettings s;
        QVERIFY(!s.gtk.syncWithKute);
        s.gtk.syncWithKute = true;
        s.gtk.gtkTheme = QStringLiteral("Kute");
        s.gtk.iconTheme = QStringLiteral("Papirus-Dark");
        s.gtk.cursorTheme = QStringLiteral("default");
        s.gtk.cursorSize = 28;
        s.gtk.fontName = QStringLiteral("Sans 10");
        s.gtk.preferDark = true;
        s.gtk.fontHinting = QStringLiteral("slight");
        s.gtk.fontAntialiasing = QStringLiteral("grayscale");
        s.gtk.fontRgbaOrder = QStringLiteral("rgb");
        s.gtk.textScalingFactor = 1.15;
        QVERIFY(Config::save(s));

        const ThemeSettings loaded = Config::load();
        QCOMPARE(loaded.gtk.gtkTheme, QStringLiteral("Kute"));
        QCOMPARE(loaded.gtk.cursorSize, 28);
        QVERIFY(qAbs(loaded.gtk.textScalingFactor - 1.15) < 0.001);

        // 3. Verify GTK 2/3/4, xsettingsd, and kute-colors.css writers
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString ini3 = dir.filePath(QStringLiteral("gtk-3.0/settings.ini"));
        const QString ini4 = dir.filePath(QStringLiteral("gtk-4.0/settings.ini"));
        const QString rc2 = dir.filePath(QStringLiteral(".gtkrc-2.0"));
        const QString xset = dir.filePath(QStringLiteral("xsettingsd/xsettingsd.conf"));
        const QString cssColors = dir.filePath(QStringLiteral("gtk-3.0/kute-colors.css"));
        const QString gtkCss = dir.filePath(QStringLiteral("gtk-3.0/gtk.css"));

        QVERIFY(GtkSettingsManager::writeGtk3SettingsIni(s.gtk, ini3));
        QVERIFY(GtkSettingsManager::writeGtk4SettingsIni(s.gtk, ini4));
        QVERIFY(GtkSettingsManager::writeGtk2Rc(s.gtk, rc2));
        QVERIFY(GtkSettingsManager::writeXsettingsdConf(s.gtk, xset));

        KdeDecorationColors deco;
        const auto darkOpt = KdeColorScheme::loadPalette(
            QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KuteDark.colors"), &deco);
        const auto lightOpt = KdeColorScheme::loadPalette(
            QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KuteLight.colors"), &deco);
        QVERIFY(darkOpt.has_value());
        QVERIFY(lightOpt.has_value());
        QVERIFY(GtkSettingsManager::writeKuteGtkColorsCss(*darkOpt, true, 8.0, 0.80, cssColors));

        QVERIFY(GtkSettingsManager::ensureGtkCssImport(gtkCss, QStringLiteral("kute-colors.css")));
        QVERIFY(GtkSettingsManager::ensureGtkCssImport(gtkCss, QStringLiteral("kute-colors.css"))); // idempotent

        QFile fIni(ini3);
        QVERIFY(fIni.open(QIODevice::ReadOnly | QIODevice::Text));
        const QString ini3Text = QString::fromUtf8(fIni.readAll());
        QVERIFY(ini3Text.contains(QStringLiteral("gtk-theme-name=Kute")));
        QVERIFY(ini3Text.contains(QStringLiteral("gtk-application-prefer-dark-theme=1")));

        QFile fCss(gtkCss);
        QVERIFY(fCss.open(QIODevice::ReadOnly | QIODevice::Text));
        const QString gtkCssText = QString::fromUtf8(fCss.readAll());
        QCOMPARE(gtkCssText.count(QStringLiteral("kute-colors.css")), 1);

        // 4. Verify GTK color CSS contains active accent hex
        QFile fCol(cssColors);
        QVERIFY(fCol.open(QIODevice::ReadOnly | QIODevice::Text));
        const QString colText = QString::fromUtf8(fCol.readAll());
        QVERIFY(colText.contains(darkOpt->color(QPalette::Highlight).name()));

        // 5. Render CSD mockup preview matching KuteWaylandDecoration 0.3.0 design
        const QString outPath = qEnvironmentVariable("KUTE_PREVIEW_030_OUT");
        if (!outPath.isEmpty()) {
            QImage canvas(540, 224, QImage::Format_ARGB32_Premultiplied);
            canvas.fill(QColor(24, 28, 34));
            QPainter p(&canvas);
            p.setRenderHint(QPainter::Antialiasing, true);

            const auto paintBar = [&](int y, const QPalette &pal, const QString &title, bool active, bool maxState, int hovIdx) {
                const QRectF barRect(16, y, 508, 36);
                const QColor baseBg = pal.color(active ? QPalette::Active : QPalette::Inactive, QPalette::Window);
                const bool isDark = baseBg.lightnessF() < 0.5;
                const QColor acc = pal.color(QPalette::Active, QPalette::Highlight);
                const QColor fg = pal.color(active ? QPalette::Active : QPalette::Inactive, QPalette::WindowText);
                const qreal r = maxState ? 0.0 : 8.0;
                QPainterPath bp;
                if (r > 0.0) {
                    bp.addRoundedRect(barRect, r, r);
                } else {
                    bp.addRect(barRect);
                }
                const QColor tBg = active ? (isDark ? baseBg.lighter(114) : QColor(249, 250, 251))
                                          : (isDark ? baseBg.darker(106) : QColor(234, 236, 239));
                p.fillPath(bp, tBg);
                QColor bCol = active ? acc : fg;
                bCol.setAlphaF(active ? 0.30 : 0.14);
                p.setPen(QPen(bCol, 1.0));
                p.drawPath(bp);
                if (active) {
                    p.setPen(QPen(QColor(255, 255, 255, isDark ? 26 : 120), 1.0));
                    p.drawLine(QPointF(barRect.left() + r, barRect.top() + 1.0),
                               QPointF(barRect.right() - r, barRect.top() + 1.0));
                }
                QColor tCol = fg;
                if (!active) tCol.setAlphaF(0.66);
                p.setPen(tCol);
                QFont f = p.font();
                f.setWeight(QFont::DemiBold);
                p.setFont(f);
                p.drawText(barRect.adjusted(14, 0, -110, 0), Qt::AlignVCenter | Qt::AlignLeft, title);

                const QColor danger = isDark ? QColor(242, 125, 114) : QColor(180, 35, 24);
                for (int i = 0; i < 3; ++i) {
                    const QRectF br(barRect.right() - 10 - (3 - i) * 26 - (2 - i) * 6, barRect.top() + 5, 26, 26);
                    const bool isClose = (i == 2);
                    const bool hov = (i == hovIdx);
                    if (hov) {
                        QColor hb = isClose ? danger : acc;
                        hb.setAlphaF(isClose ? 0.86 : 0.22);
                        p.setPen(QPen(isClose ? danger : acc, 1.0));
                        p.setBrush(hb);
                        p.drawRoundedRect(br.adjusted(0.5, 0.5, -0.5, -0.5), 7.0, 7.0);
                    }
                    QColor gc = (isClose && hov) ? (isDark ? QColor(14, 23, 36) : Qt::white) : fg;
                    if (!active && !hov) gc.setAlphaF(0.62);
                    p.setPen(QPen(gc, 1.65, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                    p.setBrush(Qt::NoBrush);
                    const QPointF c = br.center();
                    if (i == 0) {
                        p.drawLine(QPointF(c.x() - 4.8, c.y() + 2.6), QPointF(c.x() + 4.8, c.y() + 2.6));
                    } else if (i == 1) {
                        if (maxState) {
                            const QRectF front(c.x() - 4.4, c.y() - 2.6, 7.2, 7.2);
                            p.drawRoundedRect(front, 1.5, 1.5);
                            QPainterPath rear;
                            rear.moveTo(c.x() - 1.8, c.y() - 4.4);
                            rear.lineTo(c.x() + 3.6, c.y() - 4.4);
                            rear.quadTo(c.x() + 4.6, c.y() - 4.4, c.x() + 4.6, c.y() - 3.4);
                            rear.lineTo(c.x() + 4.6, c.y() + 1.8);
                            p.drawPath(rear);
                        } else {
                            const QRectF fr(c.x() - 4.4, c.y() - 4.4, 8.8, 8.8);
                            p.drawRoundedRect(fr, 1.8, 1.8);
                            p.setPen(QPen(gc, 2.2, Qt::SolidLine, Qt::RoundCap));
                            p.drawLine(QPointF(fr.left() + 2.2, fr.top() + 0.8), QPointF(fr.right() - 2.2, fr.top() + 0.8));
                        }
                    } else {
                        const qreal d = 4.0;
                        p.drawLine(QPointF(c.x() - d, c.y() - d), QPointF(c.x() + d, c.y() + d));
                        p.drawLine(QPointF(c.x() + d, c.y() - d), QPointF(c.x() - d, c.y() + d));
                    }
                }
            };

            paintBar(16, *darkOpt, QStringLiteral("Kute Dark CSD — Active (Close Hover)"), true, false, 2);
            paintBar(68, *darkOpt, QStringLiteral("Kute Dark CSD — Maximized (Restore)"), true, true, 1);
            paintBar(120, *lightOpt, QStringLiteral("Kute Light CSD — Active (Max Hover)"), true, false, 1);
            paintBar(172, *lightOpt, QStringLiteral("Kute Light CSD — Inactive"), false, false, -1);

            QVERIFY(canvas.save(outPath));
        }
    }

    void testV040SwissFlatPivotAndFontconfigWrite()
    {
        // 1. Verify 0.4.0 Swiss Flat defaults
        const ThemeSettings ts;
        QCOMPARE(ts.texture.type, TextureType::None);
        QCOMPARE(ts.texture.cornerRadius, 4);
        QCOMPARE(ts.texture.scrollbarRadius, 4);
        QCOMPARE(ts.texture.borderContrast, 1.15);
        QVERIFY(qAbs(ts.texture.sheenStrength - 0.04) < 0.001);
        QCOMPARE(ts.texture.surfaceTintStrength, 0.0);
        QVERIFY(ts.texture.wellInnerShadows);
        QVERIFY(ts.texture.pointerGlow);
        QCOMPARE(ts.texture.gradientMode, GradientFillMode::None);
        QCOMPARE(ts.texture.gradientStrength, 0.0);
        QCOMPARE(ts.tabBarStyle, TabBarStyle::Underline);

        // 2. Verify KutePitchBlack.colors loads with true OLED #000000 and high contrast
        const QString pitchPath = QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KutePitchBlack.colors");
        const auto pitchOpt = KdeColorScheme::loadPalette(pitchPath);
        QVERIFY(pitchOpt.has_value());
        const QPalette pitchPal = *pitchOpt;
        QCOMPARE(pitchPal.color(QPalette::Window), QColor(0, 0, 0));
        QVERIFY(contrastRatio(pitchPal.color(QPalette::WindowText),
                                           pitchPal.color(QPalette::Window)) >= 15.0);

        // 3. Verify atomic Fontconfig write via Config::syncFontconfig(s, force, refreshCache=false)
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QByteArray oldXdg = qgetenv("XDG_CONFIG_HOME");
        qputenv("XDG_CONFIG_HOME", tmp.path().toUtf8());

        ThemeSettings fcSettings;
        fcSettings.generalFont = QStringLiteral("Calma Sans,10,-1,5,500,0,0,0,0,0");
        fcSettings.fontLiftRegularToMedium = true;
        fcSettings.fontSubpixelRgb = QStringLiteral("none");
        fcSettings.fontHinting = QStringLiteral("hintslight");
        fcSettings.syncFontconfig = false;

        // Without force, syncFontconfig=false does not write
        QVERIFY(Config::syncFontconfig(fcSettings, false, false));
        QVERIFY(!QFileInfo::exists(Config::fontconfigFile()));

        // With force=true (used by "Write Fontconfig Now" button and `kute-ctl sync-fontconfig --force`),
        // writes atomically via QSaveFile
        QVERIFY(Config::syncFontconfig(fcSettings, true, false));
        QVERIFY(QFileInfo::exists(Config::fontconfigFile()));

        QFile written(Config::fontconfigFile());
        QVERIFY(written.open(QIODevice::ReadOnly | QIODevice::Text));
        const QString xml = QString::fromUtf8(written.readAll());
        QVERIFY(xml.contains(QStringLiteral("<rejectfont>")));
        QVERIFY(xml.contains(QStringLiteral("*/CalmaSans-Regular.ttf")));
        QVERIFY(xml.contains(QStringLiteral("<const>lcdnone</const>")));
        QVERIFY(!xml.contains(QStringLiteral("name=\"dpi\"")));

        if (oldXdg.isEmpty()) {
            qunsetenv("XDG_CONFIG_HOME");
        } else {
            qputenv("XDG_CONFIG_HOME", oldXdg);
        }

        // 4. Render 0.4.0 Swiss Flat 3-panel showcase if KUTE_PREVIEW_040_OUT is set
        const QString outPath = qEnvironmentVariable("KUTE_PREVIEW_040_OUT");
        if (!outPath.isEmpty()) {
            const auto darkOpt = KdeColorScheme::loadPalette(QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KuteDark.colors"));
            const auto lightOpt = KdeColorScheme::loadPalette(QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KuteLight.colors"));
            QVERIFY(darkOpt.has_value());
            QVERIFY(lightOpt.has_value());

            QImage canvas(1140, 480, QImage::Format_ARGB32_Premultiplied);
            canvas.fill(QColor(22, 24, 28));
            QPainter p(&canvas);
            p.setRenderHint(QPainter::Antialiasing, true);
            p.setRenderHint(QPainter::TextAntialiasing, true);

            auto style = std::make_unique<KuteStyle>();
            style->setTextureSettings(ts.texture);
            style->setTabBarStyle(TabBarStyle::Underline);

            auto paintPanel = [&](int x, const QPalette &pal, const QString &title) {
                const QRect panelRect(x, 16, 356, 448);

                // Sharp 2px vivid accent active window frame
                p.fillRect(panelRect, pal.color(QPalette::Window));
                p.setPen(QPen(pal.color(QPalette::Highlight), 2.0));
                p.setBrush(Qt::NoBrush);
                p.drawRect(panelRect.adjusted(1, 1, -1, -1));

                // Title header (Swiss typographic hierarchy)
                QFont titleF = p.font();
                titleF.setPointSize(14);
                titleF.setWeight(QFont::Light);
                p.setFont(titleF);
                p.setPen(pal.color(QPalette::WindowText));
                p.drawText(QRect(x + 18, 28, 320, 28), Qt::AlignVCenter | Qt::AlignLeft, title);

                QFont bodyF = p.font();
                bodyF.setPointSize(10);
                bodyF.setWeight(QFont::Medium);
                p.setFont(bodyF);

                // Pivot-style tabs (active crisp + underline, inactive dimmed)
                const QStringList tabs = { QStringLiteral("SYSTEM"), QStringLiteral("DISPLAY"), QStringLiteral("FONTS") };
                int tx = x + 18;
                for (int i = 0; i < tabs.size(); ++i) {
                    QStyleOptionTab tabOpt;
                    tabOpt.palette = pal;
                    tabOpt.rect = QRect(tx, 66, 94, 34);
                    tabOpt.text = tabs[i];
                    tabOpt.state = QStyle::State_Enabled | QStyle::State_Active;
                    if (i == 0) tabOpt.state |= QStyle::State_Selected;
                    style->drawControl(QStyle::CE_TabBarTabShape, &tabOpt, &p, nullptr);
                    style->drawControl(QStyle::CE_TabBarTabLabel, &tabOpt, &p, nullptr);
                    tx += 100;
                }

                // GroupBox with top hairline rule
                QStyleOptionGroupBox gbOpt;
                gbOpt.palette = pal;
                gbOpt.rect = QRect(x + 18, 114, 320, 14);
                gbOpt.state = QStyle::State_Enabled | QStyle::State_Active;
                style->drawPrimitive(QStyle::PE_FrameGroupBox, &gbOpt, &p, nullptr);

                // 3 Buttons: Idle 2px border, Pressed accent inversion, Primary CTA
                auto drawBtn = [&](const QRect &r, const QString &lbl, QStyle::State st, QStyleOptionButton::ButtonFeatures feat) {
                    QStyleOptionButton bo;
                    bo.palette = pal;
                    bo.rect = r;
                    bo.text = lbl;
                    bo.state = QStyle::State_Enabled | QStyle::State_Active | st;
                    bo.features = feat;
                    style->drawPrimitive(QStyle::PE_PanelButtonCommand, &bo, &p, nullptr);
                    style->drawControl(QStyle::CE_PushButtonLabel, &bo, &p, nullptr);
                };
                drawBtn(QRect(x + 18, 134, 98, 36), QStringLiteral("Action"), QStyle::State_Raised, QStyleOptionButton::None);
                drawBtn(QRect(x + 126, 134, 98, 36), QStringLiteral("Pressed"), QStyle::State_Sunken, QStyleOptionButton::None);
                drawBtn(QRect(x + 234, 134, 104, 36), QStringLiteral("Apply"), QStyle::State_Raised, QStyleOptionButton::DefaultButton);

                // Line edits: Idle + Focused (solid 2px accent border)
                auto drawInput = [&](const QRect &r, const QString &txt, bool focused) {
                    QStyleOptionFrame fo;
                    fo.palette = pal;
                    fo.rect = r;
                    fo.lineWidth = 1;
                    fo.state = QStyle::State_Enabled | QStyle::State_Active | (focused ? QStyle::State_HasFocus : QStyle::State_None);
                    style->drawPrimitive(QStyle::PE_PanelLineEdit, &fo, &p, nullptr);
                    p.setPen(pal.color(QPalette::Text));
                    p.drawText(r.adjusted(10, 0, -10, 0), Qt::AlignVCenter | Qt::AlignLeft, txt);
                };
                drawInput(QRect(x + 18, 186, 320, 36), QStringLiteral("Search settings..."), false);
                drawInput(QRect(x + 18, 234, 320, 36), QStringLiteral("Calma Sans — Focused"), true);

                // Checkboxes + Radios
                auto drawCheck = [&](int cx, int cy, bool on, const QString &lbl) {
                    QStyleOptionButton co;
                    co.palette = pal;
                    co.rect = QRect(cx, cy, 18, 18);
                    co.state = QStyle::State_Enabled | QStyle::State_Active | (on ? QStyle::State_On : QStyle::State_Off);
                    style->drawPrimitive(QStyle::PE_IndicatorCheckBox, &co, &p, nullptr);
                    p.setPen(pal.color(QPalette::WindowText));
                    p.drawText(QRect(cx + 26, cy - 2, 130, 22), Qt::AlignVCenter | Qt::AlignLeft, lbl);
                };
                drawCheck(x + 18, 288, true, QStringLiteral("Sync Fontconfig"));
                drawCheck(x + 182, 288, false, QStringLiteral("Wayland Blur"));

                auto drawRadio = [&](int cx, int cy, bool on, const QString &lbl) {
                    QStyleOptionButton ro;
                    ro.palette = pal;
                    ro.rect = QRect(cx, cy, 18, 18);
                    ro.state = QStyle::State_Enabled | QStyle::State_Active | (on ? QStyle::State_On : QStyle::State_Off);
                    style->drawPrimitive(QStyle::PE_IndicatorRadioButton, &ro, &p, nullptr);
                    p.setPen(pal.color(QPalette::WindowText));
                    p.drawText(QRect(cx + 26, cy - 2, 130, 22), Qt::AlignVCenter | Qt::AlignLeft, lbl);
                };
                drawRadio(x + 18, 322, true, QStringLiteral("Swiss Flat (0px)"));
                drawRadio(x + 182, 322, false, QStringLiteral("Rounded"));

                // Progress bar
                QStyleOptionProgressBar pbo;
                pbo.palette = pal;
                pbo.rect = QRect(x + 18, 364, 300, 14);
                pbo.minimum = 0;
                pbo.maximum = 100;
                pbo.progress = 68;
                pbo.state = QStyle::State_Enabled | QStyle::State_Active | QStyle::State_Horizontal;
                style->drawControl(QStyle::CE_ProgressBarGroove, &pbo, &p, nullptr);
                style->drawControl(QStyle::CE_ProgressBarContents, &pbo, &p, nullptr);

                // Sharp 0px scrollbar on right edge
                QStyleOptionSlider sbo;
                sbo.palette = pal;
                sbo.rect = QRect(0, 0, 12, 86);
                sbo.orientation = Qt::Vertical;
                sbo.minimum = 0;
                sbo.maximum = 100;
                sbo.pageStep = 35;
                sbo.sliderPosition = 20;
                sbo.state = QStyle::State_Enabled | QStyle::State_Active;
                sbo.subControls = QStyle::SC_ScrollBarGroove | QStyle::SC_ScrollBarSlider;
                p.save();
                p.translate(x + 332, 358);
                style->drawComplexControl(QStyle::CC_ScrollBar, &sbo, &p, nullptr);
                p.restore();

                // Footer label
                QFont footF = p.font();
                footF.setPointSize(9);
                footF.setWeight(QFont::Normal);
                p.setFont(footF);
                QColor muted = pal.color(QPalette::WindowText);
                muted.setAlphaF(0.60);
                p.setPen(muted);
                p.drawText(QRect(x + 18, 404, 300, 36), Qt::AlignVCenter | Qt::AlignLeft,
                           QStringLiteral("Kute 0.4.0 • 0px grid • 2px borders • Pivot tabs"));
            };

            paintPanel(20, *pitchOpt, QStringLiteral("Kute Pitch Black (OLED)"));
            paintPanel(392, *darkOpt, QStringLiteral("Kute Dark"));
            paintPanel(764, *lightOpt, QStringLiteral("Kute Light"));

            QVERIFY(canvas.save(outPath));
        }
    }

    void testV041TabletTouchpadTilePhysicsAndPointerFollow()
    {
        // 1. Verify 0.4.1 tablet-with-touchpad defaults
        const ThemeSettings ts;
        QCOMPARE(ts.displayDensity, DisplayDensity::Default);
        QVERIFY(ts.texture.pointerGlow);
        QCOMPARE(ts.texture.cornerRadius, 4);
        QCOMPARE(ts.tabBarStyle, TabBarStyle::Underline);

        auto style = std::make_unique<KuteStyle>();
        style->setTextureSettings(ts.texture);
        style->setDisplayDensity(DisplayDensity::Comfortable);
        style->setTabBarStyle(ts.tabBarStyle);

        // Verify 40px tablet-friendly hit targets & 22px indicators under Comfortable default
        QStyleOptionButton btnOpt;
        btnOpt.text = QStringLiteral("Tile");
        QCOMPARE(style->sizeFromContents(QStyle::CT_PushButton, &btnOpt, QSize(40, 16), nullptr).height(), 40);
        QCOMPARE(style->pixelMetric(QStyle::PM_IndicatorWidth, nullptr, nullptr), 22);

        // 2. Verify springReboundCurve boundaries & tactile elasticity
        QCOMPARE(KuteAnimator::springReboundCurve(0.0), 0.0);
        QCOMPARE(KuteAnimator::springReboundCurve(1.0), 1.0);
        qreal peak = 0.0;
        for (int i = 1; i < 40; ++i) {
            peak = qMax(peak, KuteAnimator::springReboundCurve(qreal(i) / 40.0));
        }
        QVERIFY(peak > 1.0); // Crisp subtle spring rebound overshoot before settling at 1.0

        // 3. Verify area-aware 3D tilt transform geometry
        const QRectF tileRect(100.0, 100.0, 140.0, 96.0);
        const QTransform centerXf = KuteAnimator::areaAwareTiltTransform(tileRect, QPointF(0.0, 0.0), 1.0);
        const QTransform leftXf   = KuteAnimator::areaAwareTiltTransform(tileRect, QPointF(-0.85, 0.0), 1.0);
        const QTransform rightXf  = KuteAnimator::areaAwareTiltTransform(tileRect, QPointF(0.85, 0.0), 1.0);
        const QTransform topXf    = KuteAnimator::areaAwareTiltTransform(tileRect, QPointF(0.0, -0.85), 1.0);
        const QTransform bottomXf = KuteAnimator::areaAwareTiltTransform(tileRect, QPointF(0.0, 0.85), 1.0);

        // Center press is pure symmetric scale (no perspective m13/m23)
        QVERIFY(qFuzzyIsNull(centerXf.m13()));
        QVERIFY(qFuzzyIsNull(centerXf.m23()));
        QVERIFY(centerXf.m11() < 0.98);

        // Left vs Right edge presses produce opposite perspective Y-tilts
        QVERIFY(!qFuzzyIsNull(leftXf.m13()));
        QVERIFY(leftXf.m13() * rightXf.m13() < 0.0);

        // Top vs Bottom edge presses produce opposite perspective X-tilts
        QVERIFY(!qFuzzyIsNull(topXf.m23()));
        QVERIFY(topXf.m23() * bottomXf.m23() < 0.0);

        // 4. Verify pointer tracking + press anchor recording on a real QPushButton
        QPushButton btn(QStringLiteral("Tile"));
        btn.resize(140, 96);
        style->polish(&btn);
        QMouseEvent pressEv(QEvent::MouseButtonPress, QPointF(126.0, 14.0), QPointF(126.0, 14.0),
                            Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&btn, &pressEv);
        QHoverEvent hoverEv(QEvent::HoverMove, QPointF(110.0, 22.0), QPointF(110.0, 22.0), QPointF(0.0, 0.0));
        QCoreApplication::sendEvent(&btn, &hoverEv);

        // 5. Render 0.4.1 Tablet Tile Physics & Pointer-Follow Showcase if KUTE_PREVIEW_041_OUT is set
        const QString outPath = qEnvironmentVariable("KUTE_PREVIEW_041_OUT");
        if (!outPath.isEmpty()) {
            const auto pitchOpt = KdeColorScheme::loadPalette(QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KutePitchBlack.colors"));
            const auto darkOpt  = KdeColorScheme::loadPalette(QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KuteDark.colors"));
            const auto lightOpt = KdeColorScheme::loadPalette(QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KuteLight.colors"));
            QVERIFY(pitchOpt.has_value());
            QVERIFY(darkOpt.has_value());
            QVERIFY(lightOpt.has_value());

            QImage canvas(1140, 520, QImage::Format_ARGB32_Premultiplied);
            canvas.fill(QColor(22, 24, 28));
            QPainter p(&canvas);
            p.setRenderHint(QPainter::Antialiasing, true);
            p.setRenderHint(QPainter::TextAntialiasing, true);

            auto paintPanel = [&](int x, const QPalette &pal, const QString &title) {
                const QRect panelRect(x, 16, 356, 488);
                p.fillRect(panelRect, pal.color(QPalette::Window));
                p.setPen(QPen(pal.color(QPalette::Highlight), 2.0));
                p.setBrush(Qt::NoBrush);
                p.drawRect(panelRect.adjusted(1, 1, -1, -1));

                QFont titleF = p.font();
                titleF.setPointSize(14);
                titleF.setWeight(QFont::Light);
                p.setFont(titleF);
                p.setPen(pal.color(QPalette::WindowText));
                p.drawText(QRect(x + 18, 28, 320, 28), Qt::AlignVCenter | Qt::AlignLeft, title);

                QFont secF = p.font();
                secF.setPointSize(8);
                secF.setWeight(QFont::DemiBold);
                p.setFont(secF);
                QColor muted = pal.color(QPalette::WindowText);
                muted.setAlphaF(0.62);
                p.setPen(muted);
                p.drawText(QRect(x + 18, 62, 320, 16), Qt::AlignVCenter | Qt::AlignLeft,
                           QStringLiteral("POINTER-FOLLOWING TILES (TOUCHPAD HOVER)"));

                QFont bodyF = p.font();
                bodyF.setPointSize(10);
                bodyF.setWeight(QFont::Medium);
                p.setFont(bodyF);

                // Row 1: Two adjacent tiles with pointer hovering near the right edge of Tile 1
                // Use real QPushButtons polished by KuteStyle so m_animator has exact live pointer pos
                QPushButton tileA, tileB;
                tileA.resize(154, 78);
                tileB.resize(154, 78);
                style->polish(&tileA);
                style->polish(&tileB);

                // Pointer at (134, 24) inside tileA (near top-right edge) -> lights up surface + 2px border
                QHoverEvent ha(QEvent::HoverMove, QPointF(134.0, 24.0), QPointF(134.0, 24.0), QPointF(0.0, 0.0));
                QCoreApplication::sendEvent(&tileA, &ha);

                auto drawLiveTile = [&](const QRect &r, QPushButton *w, const QString &lbl, QStyle::State st,
                                        QStyleOptionButton::ButtonFeatures feat = QStyleOptionButton::None) {
                    QStyleOptionButton bo;
                    bo.palette = pal;
                    bo.rect = QRect(0, 0, r.width(), r.height());
                    bo.text = lbl;
                    bo.state = QStyle::State_Enabled | QStyle::State_Active | st;
                    bo.features = feat;
                    p.save();
                    p.translate(r.topLeft());
                    style->drawPrimitive(QStyle::PE_PanelButtonCommand, &bo, &p, w);
                    style->drawControl(QStyle::CE_PushButtonLabel, &bo, &p, w);
                    p.restore();
                };

                drawLiveTile(QRect(x + 18, 84, 154, 78), &tileA, QStringLiteral("Hover Tile"),
                             QStyle::State_Raised | QStyle::State_MouseOver);
                drawLiveTile(QRect(x + 184, 84, 154, 78), &tileB, QStringLiteral("Idle Tile"),
                             QStyle::State_Raised);

                // Subtle cursor dot showing where pointer is over Hover Tile
                p.save();
                p.setPen(QPen(pal.color(QPalette::Highlight), 1.5));
                p.setBrush(Qt::white);
                p.drawEllipse(QPointF(x + 18 + 134, 84 + 24), 4.0, 4.0);
                p.restore();

                // Section 2: Area-Aware Spring Press (Center vs Left-Edge vs Corner)
                p.setFont(secF);
                p.setPen(muted);
                p.drawText(QRect(x + 18, 178, 320, 16), Qt::AlignVCenter | Qt::AlignLeft,
                           QStringLiteral("AREA-AWARE SPRING PRESS (3D TILT + SINK)"));
                p.setFont(bodyF);

                QPushButton pressCenter, pressLeft, pressCorner;
                pressCenter.resize(100, 74);
                pressLeft.resize(100, 74);
                pressCorner.resize(100, 74);
                style->polish(&pressCenter);
                style->polish(&pressLeft);
                style->polish(&pressCorner);

                QMouseEvent evC(QEvent::MouseButtonPress, QPointF(50.0, 37.0), QPointF(50.0, 37.0),
                                Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
                QMouseEvent evL(QEvent::MouseButtonPress, QPointF(8.0, 37.0), QPointF(8.0, 37.0),
                                Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
                QMouseEvent evR(QEvent::MouseButtonPress, QPointF(92.0, 10.0), QPointF(92.0, 10.0),
                                Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
                QCoreApplication::sendEvent(&pressCenter, &evC);
                QCoreApplication::sendEvent(&pressLeft, &evL);
                QCoreApplication::sendEvent(&pressCorner, &evR);

                drawLiveTile(QRect(x + 18, 200, 100, 74), &pressCenter, QStringLiteral("Center"),
                             QStyle::State_Sunken);
                drawLiveTile(QRect(x + 128, 200, 100, 74), &pressLeft, QStringLiteral("Left Edge"),
                             QStyle::State_Sunken);
                drawLiveTile(QRect(x + 238, 200, 100, 74), &pressCorner, QStringLiteral("Top-Right"),
                             QStyle::State_Sunken);

                // Section 3: Tablet-Touchpad Comfortable Controls (40px height, 22px checks)
                p.setFont(secF);
                p.setPen(muted);
                p.drawText(QRect(x + 18, 290, 320, 16), Qt::AlignVCenter | Qt::AlignLeft,
                           QStringLiteral("TABLET-TOUCHPAD 40PX TARGETS"));
                p.setFont(bodyF);

                // Pivot tabs (40px tall)
                const QStringList tabs = { QStringLiteral("TILES"), QStringLiteral("GESTURES"), QStringLiteral("FONT") };
                int tx = x + 18;
                for (int i = 0; i < tabs.size(); ++i) {
                    QStyleOptionTab tabOpt;
                    tabOpt.palette = pal;
                    tabOpt.rect = QRect(tx, 310, 98, 40);
                    tabOpt.text = tabs[i];
                    tabOpt.state = QStyle::State_Enabled | QStyle::State_Active;
                    if (i == 0) tabOpt.state |= QStyle::State_Selected;
                    style->drawControl(QStyle::CE_TabBarTabShape, &tabOpt, &p, nullptr);
                    style->drawControl(QStyle::CE_TabBarTabLabel, &tabOpt, &p, nullptr);
                    tx += 104;
                }

                // 40px focused input
                QStyleOptionFrame fo;
                fo.palette = pal;
                fo.rect = QRect(x + 18, 362, 320, 40);
                fo.lineWidth = 1;
                fo.state = QStyle::State_Enabled | QStyle::State_Active | QStyle::State_HasFocus;
                style->drawPrimitive(QStyle::PE_PanelLineEdit, &fo, &p, nullptr);
                p.setPen(pal.color(QPalette::Text));
                p.drawText(fo.rect.adjusted(12, 0, -12, 0), Qt::AlignVCenter | Qt::AlignLeft,
                           QStringLiteral("Touchpad-ready 40px input"));

                // 22x22 checkbox + radio
                QStyleOptionButton co;
                co.palette = pal;
                co.rect = QRect(x + 18, 418, 22, 22);
                co.state = QStyle::State_Enabled | QStyle::State_Active | QStyle::State_On;
                style->drawPrimitive(QStyle::PE_IndicatorCheckBox, &co, &p, nullptr);
                p.setPen(pal.color(QPalette::WindowText));
                p.drawText(QRect(x + 48, 416, 130, 26), Qt::AlignVCenter | Qt::AlignLeft, QStringLiteral("Pointer Follow"));

                QStyleOptionButton ro;
                ro.palette = pal;
                ro.rect = QRect(x + 182, 418, 22, 22);
                ro.state = QStyle::State_Enabled | QStyle::State_Active | QStyle::State_On;
                style->drawPrimitive(QStyle::PE_IndicatorRadioButton, &ro, &p, nullptr);
                p.setPen(pal.color(QPalette::WindowText));
                p.drawText(QRect(x + 212, 416, 130, 26), Qt::AlignVCenter | Qt::AlignLeft, QStringLiteral("Spring Tilt"));

                // Footer
                QFont footF = p.font();
                footF.setPointSize(9);
                footF.setWeight(QFont::Normal);
                p.setFont(footF);
                p.setPen(muted);
                p.drawText(QRect(x + 18, 458, 320, 30), Qt::AlignVCenter | Qt::AlignLeft,
                           QStringLiteral("Kute 0.4.1 • 40px tablet grid • Pointer glow • Spring tilt"));
            };

            paintPanel(20, *pitchOpt, QStringLiteral("Kute Pitch Black (OLED)"));
            paintPanel(392, *darkOpt, QStringLiteral("Kute Dark"));
            paintPanel(764, *lightOpt, QStringLiteral("Kute Light"));

            QVERIFY(canvas.save(outPath));
        }
    }

    void testV042RealQtAppTreeViewAndInactiveSelectionContrast()
    {
        // 1. Verify Inactive HighlightedText meets >= 4.5 WCAG contrast on Dark and Pitch Black schemes
        for (const char *rel : {"/data/colors/KuteDark.colors", "/data/colors/KutePitchBlack.colors", "/data/colors/KuteLight.colors"}) {
            const auto palOpt = KdeColorScheme::loadPalette(QStringLiteral(KUTE_SOURCE_DIR) + QString::fromUtf8(rel));
            QVERIFY(palOpt.has_value());
            const QColor inactBg = palOpt->color(QPalette::Inactive, QPalette::Highlight);
            const QColor inactFg = palOpt->color(QPalette::Inactive, QPalette::HighlightedText);
            QVERIFY2(contrastRatio(inactFg, inactBg) >= 4.5, rel);
        }

        // 2. Regression test: QTreeWidget with alternating rows + 4 columns must NOT erase columns 0..2
        auto style = std::make_unique<KuteStyle>();
        const auto darkOpt = KdeColorScheme::loadPalette(QStringLiteral(KUTE_SOURCE_DIR "/data/colors/KuteDark.colors"));
        QVERIFY(darkOpt.has_value());

        QTreeWidget tree;
        tree.setStyle(style.get());
        tree.setPalette(*darkOpt);
        tree.setHeaderLabels({QStringLiteral("Name"), QStringLiteral("Size"), QStringLiteral("Type"), QStringLiteral("Modified")});
        tree.setAlternatingRowColors(true);
        tree.setSelectionBehavior(QAbstractItemView::SelectRows);
        for (int i = 0; i < 4; ++i) {
            new QTreeWidgetItem(&tree, {
                QStringLiteral("item_%1.cpp").arg(i),
                QStringLiteral("12.4 KiB"),
                QStringLiteral("C++ Source"),
                QStringLiteral("Today 15:10")
            });
        }
        tree.resize(640, 240);
        tree.show();
        QCoreApplication::processEvents();
        const QImage img = tree.grab().toImage().convertToFormat(QImage::Format_ARGB32);

        // Check row 1 (alternating row) in column 0 (x in [10..110]) has bright text pixels (not wiped by AlternateBase)
        const QRect r1 = tree.visualItemRect(tree.topLevelItem(1));
        QVERIFY(r1.isValid());
        const QPoint vpOff = tree.viewport()->mapTo(&tree, QPoint(0, 0));
        int brightPixels = 0;
        const QColor altBg = darkOpt->color(QPalette::AlternateBase);
        for (int y = vpOff.y() + r1.top(); y < vpOff.y() + r1.bottom() && y < img.height(); ++y) {
            for (int x = vpOff.x() + 6; x < vpOff.x() + 120 && x < img.width(); ++x) {
                const QColor px = img.pixelColor(x, y);
                if (qAbs(px.red() - altBg.red()) + qAbs(px.green() - altBg.green()) + qAbs(px.blue() - altBg.blue()) > 60) {
                    ++brightPixels;
                }
            }
        }
        QVERIFY2(brightPixels > 25, "Alternating row column 0 text must remain visible (not overwritten by PE_PanelItemViewRow)");

        // 3. Verify unpolish cleanly detaches viewport event filter
        style->unpolish(&tree);
    }

    void testV043LargeSwissTypographyScale()
    {
        auto style = std::make_unique<KuteStyle>();
        const ThemeSettings ts;
        style->setTextureSettings(ts.texture);
        style->setDisplayDensity(DisplayDensity::Comfortable);
        style->setTabBarStyle(TabBarStyle::Underline);

        // Pivot tabs in Swiss Flat Comfortable density are tall typographic headers (>= 48px)
        QStyleOptionTab tabOpt;
        tabOpt.text = QStringLiteral("SYSTEM");
        const QSize pivotSz = style->sizeFromContents(QStyle::CT_TabBarTab, &tabOpt, QSize(50, 16), nullptr);
        QVERIFY(pivotSz.height() >= 48);

        // Compare against Card tab height (40px): Pivot header is noticeably taller and wider
        style->setTabBarStyle(TabBarStyle::Card);
        const QSize cardSz = style->sizeFromContents(QStyle::CT_TabBarTab, &tabOpt, QSize(50, 16), nullptr);
        QCOMPARE(cardSz.height(), 40);
        QVERIFY(pivotSz.height() > cardSz.height());
        QVERIFY(pivotSz.width() > cardSz.width());
    }

    void testV050NonDestructiveConfigMigrationAndHigV12()
    {
        // 1. Verify HIG v1.2 defaults
        const ThemeSettings def;
        QCOMPARE(def.configVersion, ThemeSettings::kCurrentConfigVersion);
        QCOMPARE(def.displayDensity, DisplayDensity::Default);
        QCOMPARE(def.tabBarStyle, TabBarStyle::Underline);
        QCOMPARE(def.texture.type, TextureType::None);
        QCOMPARE(def.texture.cornerRadius, 4);
        QCOMPARE(def.texture.scrollbarRadius, 4);
        QVERIFY(qAbs(def.texture.sheenStrength - 0.04) < 0.001);
        QVERIFY(def.texture.wellInnerShadows);
        QVERIFY(def.texture.pointerGlow);
        QCOMPARE(def.texture.seasonalEffect, SeasonalEffect::None);
        QCOMPARE(def.texture.animationDurationMs, 100);

        // 2. Non-destructive one-time migration from legacy kute.conf (no config_version)
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QByteArray prevEnv = qgetenv("KUTE_CONFIG_DIR");
        qputenv("KUTE_CONFIG_DIR", tmp.path().toUtf8());

        const QString cfgFile = tmp.filePath(QStringLiteral("kute.conf"));
        {
            QFile f(cfgFile);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
            f.write(
                "[Appearance]\n"
                "color_scheme_path=/usr/share/kute/colors/KuteLight.colors\n"
                "custom_palette=true\n"
                "icon_theme=breeze\n"
                "style=Kute\n"
                "[Cursor]\n"
                "size=24\n"
                "theme=Notwaita-Gray\n"
                "[Fonts]\n"
                "general=\"Calma Sans,10,-1,5,400,0,0,0,0,0,0,0,0,0,0,129,,0,0\"\n"
                "hinting=hintslight\n"
                "lift_regular_to_medium=true\n"
                "subpixel_rgb=none\n"
                "sync_fontconfig=true\n"
                "[Gtk]\n"
                "sync_with_kute=false\n"
                "cursor_theme=Notwaita-Gray\n"
                "[Interface]\n"
                "display_density=1\n"
                "reduced_motion=true\n"
                "tab_bar_style=3\n"
                "wheel_scroll_lines=5\n"
                "[Texture]\n"
                "corner_radius=0\n"
                "gradient_mode=radial\n"
                "gradient_strength=0.06\n"
                "seasonal_effect=winter_frost\n"
                "sheen_strength=0.12\n"
                "type=brushed_metal\n"
                "well_inner_shadows=false\n"
            );
        }

        const ThemeSettings migrated = Config::load();
        // Changed HIG v1.2 UI keys were automatically upgraded:
        QCOMPARE(migrated.configVersion, ThemeSettings::kCurrentConfigVersion);
        QCOMPARE(migrated.displayDensity, DisplayDensity::Default);
        QCOMPARE(migrated.tabBarStyle, TabBarStyle::Underline);
        QCOMPARE(migrated.reducedMotion, false);
        QCOMPARE(migrated.texture.type, TextureType::None);
        QCOMPARE(migrated.texture.cornerRadius, 4);
        QCOMPARE(migrated.texture.seasonalEffect, SeasonalEffect::None);
        QCOMPARE(migrated.texture.gradientMode, GradientFillMode::None);
        QVERIFY(qAbs(migrated.texture.sheenStrength - 0.04) < 0.001);
        QVERIFY(migrated.texture.wellInnerShadows);

        // Untouched user preferences were 100% preserved:
        QCOMPARE(migrated.colorSchemePath, QStringLiteral("/usr/share/kute/colors/KuteLight.colors"));
        QCOMPARE(migrated.iconTheme, QStringLiteral("breeze"));
        QCOMPARE(migrated.cursorTheme, QStringLiteral("Notwaita-Gray"));
        QCOMPARE(migrated.cursorSize, 24);
        QVERIFY(migrated.generalFont.startsWith(QStringLiteral("Calma Sans,10")));
        QCOMPARE(migrated.fontLiftRegularToMedium, true);
        QCOMPARE(migrated.fontSubpixelRgb, QStringLiteral("none"));
        QCOMPARE(migrated.gtk.syncWithKute, false);
        QCOMPARE(migrated.wheelScrollLines, 5);

        // 3. Subsequent user edits after migration must NEVER be overwritten again
        ThemeSettings userEdit = migrated;
        userEdit.texture.cornerRadius = 0;
        userEdit.displayDensity = DisplayDensity::Comfortable;
        userEdit.reducedMotion = true;
        QVERIFY(Config::save(userEdit));

        const ThemeSettings reloaded = Config::load();
        QCOMPARE(reloaded.texture.cornerRadius, 0);
        QCOMPARE(reloaded.displayDensity, DisplayDensity::Comfortable);
        QCOMPARE(reloaded.reducedMotion, true);
        QCOMPARE(reloaded.cursorTheme, QStringLiteral("Notwaita-Gray"));

        if (prevEnv.isEmpty()) {
            qunsetenv("KUTE_CONFIG_DIR");
        } else {
            qputenv("KUTE_CONFIG_DIR", prevEnv);
        }

        // 4. Verify HIG v1.2 default Pivot height (40px) & button height (36px)
        auto style = std::make_unique<KuteStyle>();
        style->setTextureSettings(def.texture);
        style->setDisplayDensity(DisplayDensity::Default);
        style->setTabBarStyle(TabBarStyle::Underline);
        QStyleOptionTab tabOpt;
        tabOpt.text = QStringLiteral("Overview");
        const QSize pivotDefault = style->sizeFromContents(QStyle::CT_TabBarTab, &tabOpt, QSize(50, 16), nullptr);
        QVERIFY(pivotDefault.height() >= 40);
        QStyleOptionButton btnOpt;
        btnOpt.text = QStringLiteral("Save");
        const QSize btnDefault = style->sizeFromContents(QStyle::CT_PushButton, &btnOpt, QSize(40, 16), nullptr);
        QCOMPARE(btnDefault.height(), 36);
        QVERIFY(btnDefault.width() >= 88);
    }
};

QTEST_MAIN(TestKute)
#include "test_kute.moc"
