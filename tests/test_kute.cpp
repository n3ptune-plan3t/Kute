#include "kdecolorscheme.h"
#include "kuteanimator.h"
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
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QSlider>
#include <QSpinBox>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWindow>
#include <QtTest>

using namespace Kute;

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

        QVERIFY(Config::save(s));
        const ThemeSettings loaded = Config::load();
        QCOMPARE(loaded.style, QStringLiteral("Kute"));
        QCOMPARE(loaded.preferPlasmaUnion, true);
        QCOMPARE(loaded.texture.type, TextureType::BrushedMetal);
        QVERIFY(qAbs(loaded.texture.opacity - 0.14) < 0.001);
        QCOMPARE(loaded.texture.cornerRadius, 8);
        QCOMPARE(loaded.texture.blend, TextureBlend::Overlay);
        QCOMPARE(loaded.texture.blurBehindMenus, true);
        QVERIFY(qAbs(loaded.texture.menuOpacity - 0.88) < 0.001);
        QCOMPARE(loaded.texture.animationDurationMs, 120);

        const TextureProfile loadedMenu = loaded.texture.profileForSurface(SurfaceMenus);
        QCOMPARE(loadedMenu.type, TextureType::FrostedGlass);
        QVERIFY(qAbs(loadedMenu.opacity - 0.18) < 0.001);

        // Verify [AppOverride_<app>] per-application override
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

    void testKdeColorSchemeParserAndGenerator()
    {
        const QString jadePath = QStringLiteral(KUTE_SOURCE_DIR "/data/colors/OsakaJade.colors");
        QVERIFY(KdeColorScheme::isKdeColorSchemeFile(jadePath));
        QCOMPARE(KdeColorScheme::schemeDisplayName(jadePath), QStringLiteral("Osaka Jade"));

        KdeDecorationColors deco;
        const auto pal = KdeColorScheme::loadPalette(jadePath, &deco);
        QVERIFY(pal.has_value());
        QVERIFY(KdeColorScheme::isDarkPalette(*pal));
        QCOMPARE(pal->color(QPalette::Active, QPalette::Window), QColor(17, 28, 24));
        QCOMPARE(pal->color(QPalette::Active, QPalette::Highlight), QColor(62, 126, 95));
        QCOMPARE(deco.focus, QColor(84, 158, 122));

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
        s.colorSchemePath = QStringLiteral(KUTE_SOURCE_DIR "/data/colors/OsakaJade.colors");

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
        QVERIFY(content.contains(QStringLiteral("[ColorEffects:Disabled]")));
        QVERIFY(!content.contains(QStringLiteral("Colors%3AWindow")));
        QVERIFY(content.contains(QStringLiteral("widgetStyle=Kute")));

        // Verify kdeSingleClick() default false and explicit true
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
        // Radius 0 -> single full rectangle
        const QVector<QRect> flat = WaylandBlurManager::roundedBlurRegionRects(200, 120, 0);
        QCOMPARE(flat.size(), 1);
        QCOMPARE(flat.first(), QRect(0, 0, 200, 120));

        // Radius 8 -> 8 top strips + 1 center body + 8 bottom strips = 17 rects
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

        // KDE HIG metrics & hints
        QCOMPARE(style->pixelMetric(QStyle::PM_LayoutHorizontalSpacing), 8);
        QCOMPARE(style->pixelMetric(QStyle::PM_LayoutVerticalSpacing), 8);
        QCOMPARE(style->pixelMetric(QStyle::PM_ToolBarIconSize), 22);
        QCOMPARE(style->styleHint(QStyle::SH_Menu_SloppySubMenus), 1);
        QCOMPARE(style->styleHint(QStyle::SH_ItemView_ShowDecorationSelected), 1);
        QCOMPARE(style->styleHint(QStyle::SH_Slider_AbsoluteSetButtons),
                 int(Qt::LeftButton | Qt::MiddleButton));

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

    void testOffscreenStyleRenderV3()
    {
        const QString jadePath = QStringLiteral(KUTE_SOURCE_DIR "/data/colors/OsakaJade.colors");
        const auto pal = KdeColorScheme::loadPalette(jadePath);
        QVERIFY(pal.has_value());

        auto *style = new KuteStyle();
        TextureSettings ts;
        ts.type = TextureType::BrushedMetal;
        ts.opacity = 0.16;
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
        win.resize(640, 560);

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
        presetMenu->addAction(QStringLiteral("Osaka Jade Metal"));
        presetMenu->addAction(QStringLiteral("Frosted Minimal"));
        splitBtn->setMenu(presetMenu);
        toolBar->addWidget(splitBtn);
        toolBar->addSeparator();
        toolBar->addAction(QStringLiteral("Sync KDE"));
        toolBar->addAction(QStringLiteral("Doctor"));
        lay->addWidget(toolBar);

        auto *title = new QLabel(QStringLiteral("Kute 0.0.3 — KDE HIG Polish + Window-Anchored Brushed Metal"), &win);
        QFont tf = title->font();
        tf.setBold(true);
        tf.setPointSize(tf.pointSize() + 1);
        title->setFont(tf);
        lay->addWidget(title);

        auto *divider = new QFrame(&win);
        divider->setFrameShape(QFrame::HLine);
        lay->addWidget(divider);

        auto *tabs = new QTabWidget(&win);
        auto *tab1 = new QWidget(tabs);
        auto *t1Lay = new QVBoxLayout(tab1);

        auto *edit = new QLineEdit(QStringLiteral("Lazy portal dialogs + full kdeglobals sync + HIG 8px grid"), tab1);
        t1Lay->addWidget(edit);

        auto *row1 = new QHBoxLayout();
        auto *combo = new QComboBox(tab1);
        combo->addItems({QStringLiteral("Brushed Metal"), QStringLiteral("Palette-Aware SVG"), QStringLiteral("Frosted Glass")});
        auto *spin = new QSpinBox(tab1);
        spin->setRange(0, 100);
        spin->setValue(76);
        spin->setSuffix(QStringLiteral("%"));
        auto *dial = new QDial(tab1);
        dial->setRange(0, 100);
        dial->setValue(76);
        dial->setFixedSize(44, 44);
        row1->addWidget(combo, 2);
        row1->addWidget(spin, 1);
        row1->addWidget(dial);
        t1Lay->addLayout(row1);

        auto *grp = new QGroupBox(QStringLiteral("Kute HIG Surface Controls"), tab1);
        auto *grpLay = new QVBoxLayout(grp);

        auto *btnRow = new QHBoxLayout();
        auto *b1 = new QPushButton(QStringLiteral("Secondary"), grp);
        auto *b2 = new QPushButton(QStringLiteral("Primary Action"), grp);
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
        slider->setValue(76);
        grpLay->addWidget(slider);

        auto *prog = new QProgressBar(grp);
        prog->setValue(76);
        grpLay->addWidget(prog);

        auto *table = new QTableWidget(2, 2, grp);
        table->setAlternatingRowColors(true);
        table->setHorizontalHeaderLabels({QStringLiteral("Surface"), QStringLiteral("Material")});
        table->horizontalHeader()->setStretchLastSection(true);
        table->verticalHeader()->setVisible(false);
        table->setItem(0, 0, new QTableWidgetItem(QStringLiteral("Menus")));
        table->setItem(0, 1, new QTableWidgetItem(QStringLiteral("Frosted Glass + Blur")));
        table->setItem(1, 0, new QTableWidgetItem(QStringLiteral("Controls")));
        table->setItem(1, 1, new QTableWidgetItem(QStringLiteral("Brushed Metal")));
        table->setFixedHeight(86);
        grpLay->addWidget(table);

        t1Lay->addWidget(grp);

        tabs->addTab(tab1, QStringLiteral("Controls"));
        tabs->addTab(new QWidget(tabs), QStringLiteral("Blur && Materials"));
        lay->addWidget(tabs);

        auto *statusBar = new QStatusBar(&win);
        statusBar->showMessage(QStringLiteral("Ready — Kute 0.0.3 (Zero-Latency Startup, KDE HIG, Live Sync)"));
        lay->addWidget(statusBar);

        win.show();
        QTest::qWait(25);

        const QPixmap shot = win.grab();
        QVERIFY(!shot.isNull());
        QCOMPARE(shot.size(), win.size());

        const QString previewPath = qEnvironmentVariable("KUTE_PREVIEW_OUT");
        if (!previewPath.isEmpty()) {
            QVERIFY(shot.save(previewPath));
        }
    }
};

QTEST_MAIN(TestKute)
#include "test_kute.moc"
