#include "kdecolorscheme.h"
#include "kuteanimator.h"
#include "kuteconfig.h"
#include "kutestyle.h"
#include "textureengine.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDial>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenuBar>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QSlider>
#include <QSpinBox>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QVBoxLayout>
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

        // Verify Disabled color effect is distinct from Active
        QVERIFY(pal->color(QPalette::Disabled, QPalette::WindowText)
                != pal->color(QPalette::Active, QPalette::WindowText));

        // Test dynamic KDE .colors file generation (Noctalia/Matugen workflow)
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

        // Palette-aware SVG texture recoloring (.ColorScheme-Highlight / .ColorScheme-Text)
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

    void testZeroIdleCostAnimator()
    {
        KuteAnimator anim;
        QPushButton btn(QStringLiteral("Animated"));

        // Reduced motion / disabled => immediate snap with zero timers
        anim.setEnabled(false);
        QCOMPARE(anim.hoverProgress(&btn, true), 1.0);
        QCOMPARE(anim.hoverProgress(&btn, false), 0.0);

        // Enabled => starts smooth transition
        anim.setEnabled(true);
        anim.setDurationMs(80);
        const qreal startVal = anim.hoverProgress(&btn, true);
        QVERIFY(startVal >= 0.0 && startVal <= 1.0);
        QTest::qWait(110);
        QVERIFY(anim.hoverProgress(&btn, true) >= 0.99);
    }

    void testOffscreenStyleRenderV2()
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
        ts.enableAnimations = false; // deterministic snapshot
        style->setTextureSettings(ts);

        qApp->setStyle(style);
        qApp->setPalette(*pal);

        QWidget win;
        win.setAutoFillBackground(true);
        win.setPalette(*pal);
        win.resize(580, 440);

        auto *lay = new QVBoxLayout(&win);
        lay->setContentsMargins(14, 10, 14, 14);
        lay->setSpacing(10);

        auto *menuBar = new QMenuBar(&win);
        menuBar->addMenu(QStringLiteral("File"));
        menuBar->addMenu(QStringLiteral("Appearance"));
        menuBar->addMenu(QStringLiteral("Wayland"));
        lay->addWidget(menuBar);

        auto *title = new QLabel(QStringLiteral("Kute v2.0 — Osaka Jade + Window-Anchored Brushed Metal"), &win);
        QFont tf = title->font();
        tf.setBold(true);
        tf.setPointSize(tf.pointSize() + 1);
        title->setFont(tf);
        lay->addWidget(title);

        auto *tabs = new QTabWidget(&win);
        auto *tab1 = new QWidget(tabs);
        auto *t1Lay = new QVBoxLayout(tab1);

        auto *edit = new QLineEdit(QStringLiteral("ext-background-effect-v1 + Plasma 6.7 Union ready"), tab1);
        t1Lay->addWidget(edit);

        auto *row1 = new QHBoxLayout();
        auto *combo = new QComboBox(tab1);
        combo->addItems({QStringLiteral("Brushed Metal"), QStringLiteral("Palette-Aware SVG"), QStringLiteral("Frosted Glass")});
        auto *spin = new QSpinBox(tab1);
        spin->setRange(0, 100);
        spin->setValue(72);
        spin->setSuffix(QStringLiteral("%"));
        auto *dial = new QDial(tab1);
        dial->setRange(0, 100);
        dial->setValue(72);
        dial->setFixedSize(44, 44);
        row1->addWidget(combo, 2);
        row1->addWidget(spin, 1);
        row1->addWidget(dial);
        t1Lay->addLayout(row1);

        auto *grp = new QGroupBox(QStringLiteral("Kute Surface Controls"), tab1);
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
        auto *rad = new QRadioButton(QStringLiteral("Wayland Blur"), grp);
        rad->setChecked(true);
        chkRow->addWidget(chk);
        chkRow->addWidget(rad);
        grpLay->addLayout(chkRow);

        auto *slider = new QSlider(Qt::Horizontal, grp);
        slider->setValue(72);
        grpLay->addWidget(slider);

        auto *prog = new QProgressBar(grp);
        prog->setValue(72);
        grpLay->addWidget(prog);

        t1Lay->addWidget(grp);

        tabs->addTab(tab1, QStringLiteral("Controls v2"));
        tabs->addTab(new QWidget(tabs), QStringLiteral("Blur && Materials"));
        lay->addWidget(tabs);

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
