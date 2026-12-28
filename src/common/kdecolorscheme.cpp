#include "kdecolorscheme.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QMap>
#include <QSettings>
#include <QTextStream>
#include <cmath>

#if defined(KUTE_HAS_KF6_CONFIG) && defined(KUTE_HAS_KF6_COLORSCHEME)
#include <KColorScheme>
#include <KConfigGroup>
#include <KSharedConfig>
#endif

#ifdef KUTE_HAS_DBUS
#include <QDBusConnection>
#include <QDBusMessage>
#endif

namespace Kute {

namespace {

using IniSections = QHash<QString, QHash<QString, QString>>;
using OrderedIniSections = QMap<QString, QMap<QString, QString>>;

IniSections parseKdeIni(const QString &filePath)
{
    IniSections sections;
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return sections;
    }

    QString currentSection;
    QTextStream in(&f);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#')) || line.startsWith(QLatin1Char(';'))) {
            continue;
        }
        if (line.startsWith(QLatin1Char('[')) && line.endsWith(QLatin1Char(']'))) {
            currentSection = line.mid(1, line.size() - 2).trimmed();
            continue;
        }
        const int eq = line.indexOf(QLatin1Char('='));
        if (eq > 0 && !currentSection.isEmpty()) {
            sections[currentSection].insert(line.left(eq).trimmed(), line.mid(eq + 1).trimmed());
        }
    }
    return sections;
}

OrderedIniSections parseKdeIniOrdered(const QString &filePath)
{
    OrderedIniSections sections;
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return sections;
    }

    QString currentSection;
    QTextStream in(&f);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#')) || line.startsWith(QLatin1Char(';'))) {
            continue;
        }
        if (line.startsWith(QLatin1Char('[')) && line.endsWith(QLatin1Char(']'))) {
            currentSection = line.mid(1, line.size() - 2).trimmed();
            continue;
        }
        const int eq = line.indexOf(QLatin1Char('='));
        if (eq > 0 && !currentSection.isEmpty()) {
            sections[currentSection].insert(line.left(eq).trimmed(), line.mid(eq + 1).trimmed());
        }
    }
    return sections;
}

bool writeKdeIniOrdered(const QString &filePath, const OrderedIniSections &sections)
{
    QDir().mkpath(QFileInfo(filePath).absolutePath());
    QFile f(filePath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        return false;
    }
    QTextStream out(&f);
    bool first = true;
    for (auto sit = sections.cbegin(); sit != sections.cend(); ++sit) {
        if (!first) {
            out << "\n";
        }
        first = false;
        out << "[" << sit.key() << "]\n";
        for (auto kit = sit.value().cbegin(); kit != sit.value().cend(); ++kit) {
            out << kit.key() << "=" << kit.value() << "\n";
        }
    }
    return f.flush();
}

const QStringList &kdeColorSyncGroups()
{
    static const QStringList groups = {
        QStringLiteral("ColorEffects:Disabled"),
        QStringLiteral("ColorEffects:Inactive"),
        QStringLiteral("Colors:Button"),
        QStringLiteral("Colors:Complementary"),
        QStringLiteral("Colors:Header"),
        QStringLiteral("Colors:Header][Inactive"),
        QStringLiteral("Colors:Selection"),
        QStringLiteral("Colors:Tooltip"),
        QStringLiteral("Colors:View"),
        QStringLiteral("Colors:Window"),
        QStringLiteral("WM")
    };
    return groups;
}

QColor parseKdeColor(const QString &raw, const QColor &fallback = QColor())
{
    if (raw.isEmpty()) {
        return fallback;
    }
    if (raw.startsWith(QLatin1Char('#'))) {
        QColor c(raw);
        return c.isValid() ? c : fallback;
    }
    const QStringList parts = raw.split(QLatin1Char(','), Qt::SkipEmptyParts);
    if (parts.size() >= 3) {
        bool okR = false, okG = false, okB = false;
        const int r = parts[0].trimmed().toInt(&okR);
        const int g = parts[1].trimmed().toInt(&okG);
        const int b = parts[2].trimmed().toInt(&okB);
        int a = 255;
        if (parts.size() >= 4) {
            bool okA = false;
            const int parsedA = parts[3].trimmed().toInt(&okA);
            if (okA) a = parsedA;
        }
        if (okR && okG && okB) {
            return QColor(qBound(0, r, 255), qBound(0, g, 255), qBound(0, b, 255), qBound(0, a, 255));
        }
    }
    return fallback;
}

QColor blendColor(const QColor &a, const QColor &b, qreal ratio)
{
    const qreal t = qBound(0.0, ratio, 1.0);
    return QColor::fromRgbF(
        a.redF() * (1.0 - t) + b.redF() * t,
        a.greenF() * (1.0 - t) + b.greenF() * t,
        a.blueF() * (1.0 - t) + b.blueF() * t,
        a.alphaF() * (1.0 - t) + b.alphaF() * t
    );
}

qreal relativeLuminance(const QColor &c)
{
    auto lin = [](qreal ch) {
        return ch <= 0.03928 ? ch / 12.92 : std::pow((ch + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * lin(c.redF()) + 0.7152 * lin(c.greenF()) + 0.0722 * lin(c.blueF());
}

// Implements KDE KColorScheme ColorEffects math (Intensity, Color/Desaturate/Tint, Contrast/Fade)
struct KdeColorEffect {
    bool enabled = false;
    int intensityEffect = 0; // 0=None, 1=Shade, 2=Darken, 3=Lighten
    qreal intensityAmount = 0.0;
    int colorEffect = 0;     // 0=None, 1=Desaturate, 2=Fade, 3=Tint
    qreal colorAmount = 0.0;
    QColor color;
    int contrastEffect = 0;  // 0=None, 1=Fade, 2=Tint
    qreal contrastAmount = 0.0;
    bool changeSelectionColor = false;

    static KdeColorEffect parse(const IniSections &sec, const QString &group, bool defaultEnabled)
    {
        KdeColorEffect e;
        const auto git = sec.constFind(group);
        if (git == sec.constEnd()) {
            e.enabled = defaultEnabled;
            if (defaultEnabled) {
                e.contrastEffect = 1;
                e.contrastAmount = (group.contains(QStringLiteral("Disabled"))) ? 0.55 : 0.14;
            }
            return e;
        }
        const auto &m = *git;
        e.enabled = m.value(QStringLiteral("Enable"), defaultEnabled ? QStringLiteral("true") : QStringLiteral("false"))
                        .compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0;
        e.intensityEffect = m.value(QStringLiteral("IntensityEffect"), QStringLiteral("0")).toInt();
        e.intensityAmount = m.value(QStringLiteral("IntensityAmount"), QStringLiteral("0")).toDouble();
        e.colorEffect = m.value(QStringLiteral("ColorEffect"), QStringLiteral("0")).toInt();
        e.colorAmount = m.value(QStringLiteral("ColorAmount"), QStringLiteral("0")).toDouble();
        e.color = parseKdeColor(m.value(QStringLiteral("Color")), QColor(128, 128, 128));
        e.contrastEffect = m.value(QStringLiteral("ContrastEffect"), QStringLiteral("0")).toInt();
        e.contrastAmount = m.value(QStringLiteral("ContrastAmount"), QStringLiteral("0")).toDouble();
        e.changeSelectionColor = m.value(QStringLiteral("ChangeSelectionColor"), QStringLiteral("false"))
                                     .compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0;
        return e;
    }

    QColor applyBg(const QColor &c) const
    {
        if (!enabled) return c;
        QColor out = c;
        if (intensityEffect == 2) { // Darken
            out = blendColor(out, Qt::black, qBound(0.0, intensityAmount, 1.0));
        } else if (intensityEffect == 3) { // Lighten
            out = blendColor(out, Qt::white, qBound(0.0, intensityAmount, 1.0));
        }
        if (colorEffect == 1) { // Desaturate
            const int gray = qGray(out.rgb());
            out = blendColor(out, QColor(gray, gray, gray, out.alpha()), qBound(0.0, colorAmount, 1.0));
        } else if (colorEffect == 2 || colorEffect == 3) { // Fade / Tint
            out = blendColor(out, color, qBound(0.0, colorAmount, 1.0));
        }
        return out;
    }

    QColor applyFg(const QColor &fg, const QColor &bg) const
    {
        if (!enabled) return fg;
        QColor out = applyBg(fg);
        if (contrastEffect == 1) { // Fade toward background
            out = blendColor(out, bg, qBound(0.0, contrastAmount, 1.0));
        } else if (contrastEffect == 2) { // Tint toward background
            out = blendColor(out, bg, qBound(0.0, contrastAmount * 0.75, 1.0));
        }
        return out;
    }
};

#if !(defined(KUTE_HAS_KF6_CONFIG) && defined(KUTE_HAS_KF6_COLORSCHEME))
std::optional<QPalette> loadNativeKdeScheme(const QString &filePath, KdeDecorationColors *outDecorations)
{
    const IniSections sec = parseKdeIni(filePath);
    if (!sec.contains(QStringLiteral("Colors:Window")) && !sec.contains(QStringLiteral("Colors:View"))) {
        return std::nullopt;
    }

    auto get = [&](const QString &group, const QString &key, const QColor &fallback) -> QColor {
        const auto git = sec.constFind(group);
        if (git == sec.constEnd()) return fallback;
        const auto kit = git->constFind(key);
        if (kit == git->constEnd()) return fallback;
        return parseKdeColor(*kit, fallback);
    };

    const QColor winBg      = get(QStringLiteral("Colors:Window"), QStringLiteral("BackgroundNormal"), QColor(32, 36, 40));
    const QColor winAltBg   = get(QStringLiteral("Colors:Window"), QStringLiteral("BackgroundAlternate"), winBg.darker(106));
    const QColor winFg      = get(QStringLiteral("Colors:Window"), QStringLiteral("ForegroundNormal"), QColor(235, 240, 242));
    const QColor winInactive = get(QStringLiteral("Colors:Window"), QStringLiteral("ForegroundInactive"), blendColor(winFg, winBg, 0.48));

    const QColor viewBg     = get(QStringLiteral("Colors:View"), QStringLiteral("BackgroundNormal"), winBg.darker(110));
    const QColor viewAltBg  = get(QStringLiteral("Colors:View"), QStringLiteral("BackgroundAlternate"), winAltBg);
    const QColor viewFg     = get(QStringLiteral("Colors:View"), QStringLiteral("ForegroundNormal"), winFg);
    const QColor viewLink   = get(QStringLiteral("Colors:View"), QStringLiteral("ForegroundLink"), QColor(74, 158, 255));
    const QColor viewVisited = get(QStringLiteral("Colors:View"), QStringLiteral("ForegroundVisited"), QColor(155, 114, 219));
    const QColor viewInactive = get(QStringLiteral("Colors:View"), QStringLiteral("ForegroundInactive"), winInactive);

    const QColor btnBg      = get(QStringLiteral("Colors:Button"), QStringLiteral("BackgroundNormal"), winBg.lighter(112));
    const QColor btnFg      = get(QStringLiteral("Colors:Button"), QStringLiteral("ForegroundNormal"), winFg);

    const QColor selBg      = get(QStringLiteral("Colors:Selection"), QStringLiteral("BackgroundNormal"), QColor(61, 174, 233));
    const QColor selFg      = get(QStringLiteral("Colors:Selection"), QStringLiteral("ForegroundNormal"), QColor(255, 255, 255));

    const QColor tipBg      = get(QStringLiteral("Colors:Tooltip"), QStringLiteral("BackgroundNormal"), winBg);
    const QColor tipFg      = get(QStringLiteral("Colors:Tooltip"), QStringLiteral("ForegroundNormal"), winFg);

    const QColor decoFocus  = get(QStringLiteral("Colors:Button"), QStringLiteral("DecorationFocus"), selBg);
    const QColor decoHover  = get(QStringLiteral("Colors:Button"), QStringLiteral("DecorationHover"), decoFocus.lighter(112));
    const QColor fgPos      = get(QStringLiteral("Colors:Window"), QStringLiteral("ForegroundPositive"), QColor(39, 174, 96));
    const QColor fgNeu      = get(QStringLiteral("Colors:Window"), QStringLiteral("ForegroundNeutral"), QColor(246, 116, 0));
    const QColor fgNeg      = get(QStringLiteral("Colors:Window"), QStringLiteral("ForegroundNegative"), QColor(218, 68, 83));

    const KdeColorEffect inactiveFx = KdeColorEffect::parse(sec, QStringLiteral("ColorEffects:Inactive"), false);
    const KdeColorEffect disabledFx = KdeColorEffect::parse(sec, QStringLiteral("ColorEffects:Disabled"), true);

    if (outDecorations) {
        outDecorations->focus = decoFocus;
        outDecorations->hover = decoHover;
        outDecorations->positive = fgPos;
        outDecorations->neutral = fgNeu;
        outDecorations->negative = fgNeg;

        const QString fcStr = sec.value(QStringLiteral("KDE")).value(QStringLiteral("frameContrast"));
        if (!fcStr.isEmpty()) {
            bool ok = false;
            const double fc = fcStr.toDouble(&ok);
            if (ok) outDecorations->frameContrast = qBound(0.05, fc, 1.0);
        }
        outDecorations->animationDurationFactor = KdeColorScheme::kdeAnimationDurationFactor();
    }

    QPalette pal;
    auto setGroup = [&](QPalette::ColorGroup g, const KdeColorEffect *fx, bool isInactive) {
        auto bg = [&](const QColor &c) { return fx ? fx->applyBg(c) : c; };
        auto fg = [&](const QColor &c, const QColor &b) { return fx ? fx->applyFg(c, b) : c; };

        const QColor gWin = bg(winBg);
        const QColor gView = bg(viewBg);
        const QColor gBtn = bg(btnBg);
        const QColor gTip = bg(tipBg);
        QColor gSel = selBg;
        if (fx) {
            gSel = (isInactive && fx->changeSelectionColor) ? blendColor(selBg, gWin, 0.40) : fx->applyBg(selBg);
        }

        pal.setColor(g, QPalette::Window, gWin);
        pal.setColor(g, QPalette::WindowText, fg(winFg, gWin));
        pal.setColor(g, QPalette::Base, gView);
        pal.setColor(g, QPalette::AlternateBase, bg(viewAltBg));
        pal.setColor(g, QPalette::Text, fg(viewFg, gView));
        pal.setColor(g, QPalette::Button, gBtn);
        pal.setColor(g, QPalette::ButtonText, fg(btnFg, gBtn));
        pal.setColor(g, QPalette::BrightText, selFg);
        QColor gSelFg = fg(selFg, gSel);
        auto wcagContrast = [](const QColor &a, const QColor &b) {
            const qreal la = relativeLuminance(a);
            const qreal lb = relativeLuminance(b);
            return (qMax(la, lb) + 0.05) / (qMin(la, lb) + 0.05);
        };
        if (wcagContrast(gSelFg, gSel) < 4.5) {
            const QColor lightOpt(255, 255, 255);
            const QColor darkOpt(15, 20, 29);
            gSelFg = (wcagContrast(lightOpt, gSel) >= wcagContrast(darkOpt, gSel)) ? lightOpt : darkOpt;
        }
        pal.setColor(g, QPalette::Highlight, gSel);
        pal.setColor(g, QPalette::HighlightedText, gSelFg);
        pal.setColor(g, QPalette::Link, fg(viewLink, gView));
        pal.setColor(g, QPalette::LinkVisited, fg(viewVisited, gView));
        pal.setColor(g, QPalette::ToolTipBase, gTip);
        pal.setColor(g, QPalette::ToolTipText, fg(tipFg, gTip));
        pal.setColor(g, QPalette::PlaceholderText, fg(viewInactive, gView));

        const bool dark = relativeLuminance(gWin) < relativeLuminance(winFg);
        pal.setColor(g, QPalette::Light, dark ? gWin.lighter(145) : gWin.lighter(115));
        pal.setColor(g, QPalette::Midlight, dark ? gWin.lighter(122) : gWin.lighter(106));
        pal.setColor(g, QPalette::Mid, dark ? gWin.darker(118) : gWin.darker(115));
        pal.setColor(g, QPalette::Dark, dark ? gWin.darker(155) : gWin.darker(140));
        pal.setColor(g, QPalette::Shadow, dark ? QColor(8, 10, 12) : gWin.darker(185));

#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
        pal.setColor(g, QPalette::Accent, fx ? fx->applyBg(decoFocus) : decoFocus);
#endif
    };

    setGroup(QPalette::Active, nullptr, false);
    setGroup(QPalette::Inactive, &inactiveFx, true);
    setGroup(QPalette::Disabled, &disabledFx, false);
    return pal;
}

#endif

std::optional<QPalette> loadQt6CtConfScheme(const QString &filePath)
{
    QSettings ini(filePath, QSettings::IniFormat);
    ini.beginGroup(QStringLiteral("ColorScheme"));
    QStringList active = ini.value(QStringLiteral("active_colors")).toStringList();
    QStringList inactive = ini.value(QStringLiteral("inactive_colors")).toStringList();
    QStringList disabled = ini.value(QStringLiteral("disabled_colors")).toStringList();
    ini.endGroup();

#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    if (active.size() == QPalette::Accent) active << active.at(QPalette::Highlight);
    if (inactive.size() == QPalette::Accent) inactive << inactive.at(QPalette::Highlight);
    if (disabled.size() == QPalette::Accent) disabled << disabled.at(QPalette::Highlight);
#endif

    if (active.size() < QPalette::NColorRoles
        || inactive.size() < QPalette::NColorRoles
        || disabled.size() < QPalette::NColorRoles) {
        return std::nullopt;
    }

    QPalette pal;
    for (int i = 0; i < QPalette::NColorRoles; ++i) {
        const auto role = static_cast<QPalette::ColorRole>(i);
        pal.setColor(QPalette::Active, role, QColor(active.at(i)));
        pal.setColor(QPalette::Inactive, role, QColor(inactive.at(i)));
        pal.setColor(QPalette::Disabled, role, QColor(disabled.at(i)));
    }
    return pal;
}

QString toRgbTuple(const QColor &c)
{
    return QStringLiteral("%1,%2,%3").arg(c.red()).arg(c.green()).arg(c.blue());
}

} // namespace

bool KdeColorScheme::isKdeColorSchemeFile(const QString &filePath)
{
    const QString lower = filePath.toLower();
    return lower.endsWith(QStringLiteral(".colors"))
           || QFileInfo(filePath).fileName() == QStringLiteral("kdeglobals");
}

QString KdeColorScheme::schemeDisplayName(const QString &filePath)
{
    const QFileInfo fi(filePath);
    if (isKdeColorSchemeFile(filePath)) {
        const IniSections sec = parseKdeIni(filePath);
        const QString name = sec.value(QStringLiteral("General")).value(QStringLiteral("Name"));
        if (!name.isEmpty()) {
            return name;
        }
    }
    return fi.baseName();
}

qreal KdeColorScheme::kdeAnimationDurationFactor()
{
    const QString path = Config::kdeGlobalsFile();
    if (!QFileInfo::exists(path)) {
        return 1.0;
    }
    const IniSections sec = parseKdeIni(path);
    const QString val = sec.value(QStringLiteral("KDE")).value(QStringLiteral("AnimationDurationFactor"));
    if (val.isEmpty()) {
        return 1.0;
    }
    bool ok = false;
    const double f = val.toDouble(&ok);
    return ok ? qMax(0.0, f) : 1.0;
}

bool KdeColorScheme::kdeSingleClick()
{
    const QString path = Config::kdeGlobalsFile();
    if (!QFileInfo::exists(path)) {
        return false;
    }
    const IniSections sec = parseKdeIni(path);
    const QString val = sec.value(QStringLiteral("KDE")).value(QStringLiteral("SingleClick"));
    if (val.isEmpty()) {
        return false;
    }
    return val.compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0
           || val == QStringLiteral("1");
}

std::optional<QPalette> KdeColorScheme::loadPalette(const QString &filePath,
                                                    KdeDecorationColors *outDecorations)
{
    if (filePath.isEmpty() || !QFileInfo::exists(filePath)) {
        return std::nullopt;
    }

    if (isKdeColorSchemeFile(filePath)) {
#if defined(KUTE_HAS_KF6_CONFIG) && defined(KUTE_HAS_KF6_COLORSCHEME)
        auto cfg = KSharedConfig::openConfig(filePath, KConfig::SimpleConfig);
        QPalette pal = KColorScheme::createApplicationPalette(cfg);
        if (outDecorations) {
            KColorScheme btnScheme(QPalette::Active, KColorScheme::Button, cfg);
            KColorScheme winScheme(QPalette::Active, KColorScheme::Window, cfg);
            outDecorations->focus = btnScheme.decoration(KColorScheme::FocusColor).color();
            outDecorations->hover = btnScheme.decoration(KColorScheme::HoverColor).color();
            outDecorations->positive = winScheme.foreground(KColorScheme::PositiveText).color();
            outDecorations->neutral = winScheme.foreground(KColorScheme::NeutralText).color();
            outDecorations->negative = winScheme.foreground(KColorScheme::NegativeText).color();
            outDecorations->frameContrast = KColorScheme::frameContrast(cfg);
            outDecorations->animationDurationFactor = kdeAnimationDurationFactor();
        }
        return pal;
#else
        return loadNativeKdeScheme(filePath, outDecorations);
#endif
    }

    return loadQt6CtConfScheme(filePath);
}

std::optional<QPalette> KdeColorScheme::loadFromKdeGlobals(KdeDecorationColors *outDecorations)
{
    const QString globalsPath = Config::kdeGlobalsFile();
    if (!QFileInfo::exists(globalsPath)) {
        return std::nullopt;
    }
    return loadPalette(globalsPath, outDecorations);
}

QVector<ColorSchemeInfo> KdeColorScheme::discoverSchemes()
{
    QVector<ColorSchemeInfo> results;
    QSet<QString> seenPaths;

    for (const QString &dirPath : Config::colorSchemeSearchPaths()) {
        QDir dir(dirPath);
        if (!dir.exists()) {
            continue;
        }
        const QFileInfoList entries = dir.entryInfoList(
            {QStringLiteral("*.colors"), QStringLiteral("*.conf")},
            QDir::Files | QDir::Readable,
            QDir::Name
        );
        for (const QFileInfo &fi : entries) {
            const QString canonical = fi.canonicalFilePath();
            if (seenPaths.contains(canonical)) {
                continue;
            }
            seenPaths.insert(canonical);

            const auto pal = loadPalette(canonical);
            if (!pal) {
                continue;
            }
            ColorSchemeInfo info;
            info.filePath = canonical;
            info.isKdeScheme = isKdeColorSchemeFile(canonical);
            info.name = schemeDisplayName(canonical);
            info.isDark = isDarkPalette(*pal);
            info.previewWindow = pal->color(QPalette::Active, QPalette::Window);
            info.previewAccent = pal->color(QPalette::Active, QPalette::Highlight);
            results.push_back(info);
        }
    }
    return results;
}

bool KdeColorScheme::generateSchemeFile(const DynamicPaletteSpec &spec, const QString &outFilePath)
{
    if (!spec.windowBg.isValid() || !spec.windowFg.isValid() || !spec.accent.isValid()) {
        return false;
    }
    QDir().mkpath(QFileInfo(outFilePath).absolutePath());
    QFile f(outFilePath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        return false;
    }

    const bool dark = relativeLuminance(spec.windowBg) < relativeLuminance(spec.windowFg);
    const QColor viewBg = spec.viewBg.isValid() ? spec.viewBg : (dark ? spec.windowBg.darker(118) : spec.windowBg.lighter(104));
    const QColor btnBg = spec.buttonBg.isValid() ? spec.buttonBg : (dark ? spec.windowBg.lighter(122) : spec.windowBg.darker(105));
    const QColor winAlt = dark ? spec.windowBg.lighter(112) : spec.windowBg.darker(104);
    const QColor viewAlt = dark ? viewBg.lighter(114) : viewBg.darker(103);
    const QColor fgInactive = blendColor(spec.windowFg, spec.windowBg, 0.42);
    const QColor selFg = (relativeLuminance(spec.accent) > 0.42) ? QColor(18, 20, 22) : QColor(246, 250, 248);
    const QColor hover = dark ? spec.accent.lighter(114) : spec.accent.darker(108);

    QString safeId = spec.name;
    safeId.remove(QLatin1Char(' '));

    QTextStream out(&f);
    out << "[General]\n"
        << "ColorScheme=" << safeId << "\n"
        << "Name=" << spec.name << "\n"
        << "shadeSortColumn=true\n\n"
        << "[ColorEffects:Disabled]\n"
        << "Color=56,56,56\n"
        << "ColorAmount=0\n"
        << "ColorEffect=0\n"
        << "ContrastAmount=0.55\n"
        << "ContrastEffect=1\n"
        << "Enable=true\n"
        << "IntensityAmount=0.1\n"
        << "IntensityEffect=2\n\n"
        << "[ColorEffects:Inactive]\n"
        << "ChangeSelectionColor=true\n"
        << "Color=112,111,110\n"
        << "ColorAmount=0.025\n"
        << "ColorEffect=2\n"
        << "ContrastAmount=0.1\n"
        << "ContrastEffect=2\n"
        << "Enable=true\n"
        << "IntensityAmount=0\n"
        << "IntensityEffect=0\n\n"
        << "[Colors:Window]\n"
        << "BackgroundAlternate=" << toRgbTuple(winAlt) << "\n"
        << "BackgroundNormal=" << toRgbTuple(spec.windowBg) << "\n"
        << "DecorationFocus=" << toRgbTuple(spec.accent) << "\n"
        << "DecorationHover=" << toRgbTuple(hover) << "\n"
        << "ForegroundInactive=" << toRgbTuple(fgInactive) << "\n"
        << "ForegroundNormal=" << toRgbTuple(spec.windowFg) << "\n"
        << "ForegroundLink=" << toRgbTuple(hover) << "\n"
        << "ForegroundPositive=86,188,128\n"
        << "ForegroundNeutral=224,174,88\n"
        << "ForegroundNegative=220,96,96\n\n"
        << "[Colors:View]\n"
        << "BackgroundAlternate=" << toRgbTuple(viewAlt) << "\n"
        << "BackgroundNormal=" << toRgbTuple(viewBg) << "\n"
        << "DecorationFocus=" << toRgbTuple(spec.accent) << "\n"
        << "DecorationHover=" << toRgbTuple(hover) << "\n"
        << "ForegroundInactive=" << toRgbTuple(fgInactive) << "\n"
        << "ForegroundNormal=" << toRgbTuple(spec.windowFg) << "\n"
        << "ForegroundLink=" << toRgbTuple(hover) << "\n\n"
        << "[Colors:Button]\n"
        << "BackgroundAlternate=" << toRgbTuple(btnBg.lighter(108)) << "\n"
        << "BackgroundNormal=" << toRgbTuple(btnBg) << "\n"
        << "DecorationFocus=" << toRgbTuple(spec.accent) << "\n"
        << "DecorationHover=" << toRgbTuple(hover) << "\n"
        << "ForegroundInactive=" << toRgbTuple(fgInactive) << "\n"
        << "ForegroundNormal=" << toRgbTuple(spec.windowFg) << "\n\n"
        << "[Colors:Selection]\n"
        << "BackgroundNormal=" << toRgbTuple(spec.accent) << "\n"
        << "ForegroundNormal=" << toRgbTuple(selFg) << "\n\n"
        << "[Colors:Tooltip]\n"
        << "BackgroundNormal=" << toRgbTuple(winAlt) << "\n"
        << "ForegroundNormal=" << toRgbTuple(spec.windowFg) << "\n";

    return true;
}

void KdeColorScheme::notifyKdeAppsChanged()
{
#ifdef KUTE_HAS_DBUS
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        return;
    }

    // 0 = PaletteChanged in KGlobalSettings::ChangeType
    QDBusMessage paletteSig = QDBusMessage::createSignal(
        QStringLiteral("/KGlobalSettings"),
        QStringLiteral("org.kde.KGlobalSettings"),
        QStringLiteral("notifyChange")
    );
    paletteSig << 0 << 0;
    bus.send(paletteSig);

    // 0 = KIconLoader::Desktop (triggers full icon cache reload in Kirigami/KIO apps)
    QDBusMessage iconSig = QDBusMessage::createSignal(
        QStringLiteral("/KIconLoader"),
        QStringLiteral("org.kde.KIconLoader"),
        QStringLiteral("iconChanged")
    );
    iconSig << 0;
    bus.send(iconSig);
#endif
}

bool KdeColorScheme::syncToKdeGlobals(const ThemeSettings &settings)
{
    if (!settings.syncKdeGlobals) {
        return false;
    }

    const bool hasKdeColors = settings.customPalette
                              && isKdeColorSchemeFile(settings.colorSchemePath)
                              && QFileInfo::exists(settings.colorSchemePath);
    const OrderedIniSections schemeSections = hasKdeColors
                                                  ? parseKdeIniOrdered(settings.colorSchemePath)
                                                  : OrderedIniSections();

    bool ok = false;

#if defined(KUTE_HAS_KF6_CONFIG)
    auto cfg = KSharedConfig::openConfig(QStringLiteral("kdeglobals"));
    {
        KConfigGroup kde(cfg, QStringLiteral("KDE"));
        kde.writeEntry(QStringLiteral("widgetStyle"), settings.style);
    }
    if (!settings.iconTheme.isEmpty()) {
        KConfigGroup icons(cfg, QStringLiteral("Icons"));
        icons.writeEntry(QStringLiteral("Theme"), settings.iconTheme);
    }
    if (hasKdeColors) {
        KConfigGroup gen(cfg, QStringLiteral("General"));
        gen.writeEntry(QStringLiteral("ColorScheme"), QFileInfo(settings.colorSchemePath).baseName());
        for (const QString &groupName : kdeColorSyncGroups()) {
            const auto sit = schemeSections.constFind(groupName);
            if (sit == schemeSections.constEnd()) {
                continue;
            }
            KConfigGroup dst(cfg, groupName);
            dst.deleteGroup();
            for (auto kit = sit->cbegin(); kit != sit->cend(); ++kit) {
                dst.writeEntry(kit.key(), kit.value());
            }
        }
    }
    auto syncConfig = [](auto &c) -> bool {
        if constexpr (requires { c->syncNow(); }) {
            return c->syncNow();
        } else {
            return c->sync();
        }
    };
    ok = syncConfig(cfg);
#else
    const QString path = Config::kdeGlobalsFile();
    OrderedIniSections kdeIni = parseKdeIniOrdered(path);

    kdeIni[QStringLiteral("KDE")].insert(QStringLiteral("widgetStyle"), settings.style);
    if (!settings.iconTheme.isEmpty()) {
        kdeIni[QStringLiteral("Icons")].insert(QStringLiteral("Theme"), settings.iconTheme);
    }
    if (hasKdeColors) {
        kdeIni[QStringLiteral("General")].insert(
            QStringLiteral("ColorScheme"), QFileInfo(settings.colorSchemePath).baseName());
        for (const QString &groupName : kdeColorSyncGroups()) {
            const auto sit = schemeSections.constFind(groupName);
            if (sit != schemeSections.constEnd()) {
                kdeIni[groupName] = *sit;
            }
        }
    }
    ok = writeKdeIniOrdered(path, kdeIni);
#endif

    if (ok) {
        notifyKdeAppsChanged();
    }
    return ok;
}

bool KdeColorScheme::isDarkPalette(const QPalette &palette)
{
    const QColor bg = palette.color(QPalette::Active, QPalette::Window);
    const QColor fg = palette.color(QPalette::Active, QPalette::WindowText);
    return relativeLuminance(fg) > relativeLuminance(bg);
}

} // namespace Kute
