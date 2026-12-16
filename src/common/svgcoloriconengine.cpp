#include "svgcoloriconengine.h"
#include "kdecolorscheme.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QPainter>
#include <QPalette>
#include <QPixmapCache>
#include <QRegularExpression>

#ifdef KUTE_HAS_SVG
#include <QSvgRenderer>
#endif

#ifdef KUTE_HAS_ZLIB
#include <zlib.h>
#endif

namespace Kute {

namespace {

QByteArray readSvgBytes(const QString &svgPath)
{
    QFile f(svgPath);
    if (!f.open(QIODevice::ReadOnly)) {
        return {};
    }
    const QByteArray raw = f.readAll();
    if (raw.size() >= 2
        && static_cast<unsigned char>(raw.at(0)) == 0x1f
        && static_cast<unsigned char>(raw.at(1)) == 0x8b) {
#ifdef KUTE_HAS_ZLIB
        z_stream zs{};
        zs.next_in = reinterpret_cast<Bytef *>(const_cast<char *>(raw.constData()));
        zs.avail_in = static_cast<uInt>(raw.size());
        if (inflateInit2(&zs, 16 + MAX_WBITS) != Z_OK) {
            return {};
        }
        QByteArray out;
        char chunk[16384];
        int ret = Z_OK;
        while (ret == Z_OK) {
            zs.next_out = reinterpret_cast<Bytef *>(chunk);
            zs.avail_out = sizeof(chunk);
            ret = inflate(&zs, Z_NO_FLUSH);
            const qsizetype produced = static_cast<qsizetype>(sizeof(chunk) - zs.avail_out);
            if (produced > 0) {
                out.append(chunk, produced);
            }
            if (out.size() > 8 * 1024 * 1024) {
                break; // Guard against malformed decompression bombs
            }
        }
        inflateEnd(&zs);
        return (ret == Z_STREAM_END) ? out : QByteArray();
#else
        return {};
#endif
    }
    return raw;
}

} // namespace

SvgColorIconEngine::SvgColorIconEngine(const QString &iconName)
    : m_iconName(iconName)
{
}

QIconEngine *SvgColorIconEngine::clone() const
{
    return new SvgColorIconEngine(m_iconName);
}

QString SvgColorIconEngine::key() const
{
    return QStringLiteral("KuteSvgColorIconEngine");
}

QString SvgColorIconEngine::iconName()
{
    return m_iconName;
}

bool SvgColorIconEngine::isNull()
{
    if (m_iconName.isEmpty()) {
        return true;
    }
    return resolveSvgPath(QSize(24, 24)).isEmpty() && !QIcon::hasThemeIcon(m_iconName);
}

QString SvgColorIconEngine::resolveSvgPath(const QSize &targetSize) const
{
    if (m_iconName.isEmpty()) {
        return {};
    }
    if (QFileInfo::exists(m_iconName)
        && (m_iconName.endsWith(QStringLiteral(".svg"), Qt::CaseInsensitive)
            || m_iconName.endsWith(QStringLiteral(".svgz"), Qt::CaseInsensitive))) {
        return m_iconName;
    }

    const bool dark = KdeColorScheme::isDarkPalette(QGuiApplication::palette());

    QStringList themes;
    if (!QIcon::themeName().isEmpty()) {
        themes << QIcon::themeName();
    }
    if (!QIcon::fallbackThemeName().isEmpty()) {
        themes << QIcon::fallbackThemeName();
    }
    if (dark) {
        themes << QStringLiteral("breeze-dark") << QStringLiteral("breeze") << QStringLiteral("hicolor");
    } else {
        themes << QStringLiteral("breeze") << QStringLiteral("breeze-dark") << QStringLiteral("hicolor");
    }
    themes.removeDuplicates();

    const int desired = qMax(targetSize.width(), targetSize.height());
    const QStringList subdirs = {
        desired <= 16 ? QStringLiteral("actions/16") : QStringLiteral("actions/22"),
        QStringLiteral("actions/24"),
        QStringLiteral("actions/32"),
        QStringLiteral("actions/symbolic"),
        desired <= 16 ? QStringLiteral("status/16") : QStringLiteral("status/22"),
        QStringLiteral("places/22"),
        QStringLiteral("devices/22"),
        QStringLiteral("categories/22"),
        QStringLiteral("apps/scalable"),
        QStringLiteral("scalable/actions"),
        QStringLiteral("scalable/status"),
        QStringLiteral("scalable/places"),
        QStringLiteral("scalable/apps")
    };

    static const QStringList exts = {QStringLiteral(".svg"), QStringLiteral(".svgz")};

    for (const QString &searchPath : Config::iconThemeSearchPaths()) {
        for (const QString &theme : themes) {
            for (const QString &sub : subdirs) {
                for (const QString &ext : exts) {
                    const QString candidate = QStringLiteral("%1/%2/%3/%4%5")
                                                  .arg(searchPath, theme, sub, m_iconName, ext);
                    if (QFileInfo::exists(candidate)) {
                        return candidate;
                    }
                }
            }
        }
    }
    return {};
}

QByteArray SvgColorIconEngine::injectColorSchemeCss(const QByteArray &svgBytes, QIcon::Mode mode) const
{
    if (!svgBytes.contains("ColorScheme-")) {
        return svgBytes;
    }

    const QPalette pal = QGuiApplication::palette();
    const bool isDark = KdeColorScheme::isDarkPalette(pal);
    const QPalette::ColorGroup group = (mode == QIcon::Disabled) ? QPalette::Disabled : QPalette::Active;

    // Keep QIcon::Active (hover) crisp at WindowText so light-mode icons never wash out;
    // switch to HighlightedText only when explicitly QIcon::Selected (on accent fills).
    const QColor textColor = (mode == QIcon::Selected)
                                 ? pal.color(group, QPalette::HighlightedText)
                                 : pal.color(group, QPalette::WindowText);
    const QColor bgColor = pal.color(group, QPalette::Window);
    const QColor highlightColor = (mode == QIcon::Selected)
                                      ? pal.color(group, QPalette::HighlightedText)
                                      : pal.color(group, QPalette::Highlight);
    const QColor btnText = (mode == QIcon::Selected)
                               ? pal.color(group, QPalette::HighlightedText)
                               : pal.color(group, QPalette::ButtonText);

    // Calm mineral semantic tones matching KuteDark / KuteLight
    const QString posHex = isDark ? QStringLiteral("#74b88e") : QStringLiteral("#347650");
    const QString neuHex = isDark ? QStringLiteral("#d1a768") : QStringLiteral("#8a5b22");
    const QString negHex = isDark ? QStringLiteral("#ce7a78") : QStringLiteral("#a44444");

    const QString css = QStringLiteral(
        "<style id=\"current-color-scheme\" type=\"text/css\">"
        ".ColorScheme-Text { color:%1; }"
        ".ColorScheme-Background { color:%2; }"
        ".ColorScheme-Highlight { color:%3; }"
        ".ColorScheme-ButtonText { color:%4; }"
        ".ColorScheme-PositiveText { color:%5; }"
        ".ColorScheme-NeutralText { color:%6; }"
        ".ColorScheme-NegativeText { color:%7; }"
        "</style>")
        .arg(textColor.name(), bgColor.name(), highlightColor.name(), btnText.name(), posHex, neuHex, negHex);

    QString xml = QString::fromUtf8(svgBytes);
    static const QRegularExpression existingStyleRe(
        QStringLiteral(R"(<style[^>]*id\s*=\s*["']current-color-scheme["'][^>]*>.*?</style>)"),
        QRegularExpression::DotMatchesEverythingOption | QRegularExpression::CaseInsensitiveOption
    );

    if (xml.contains(existingStyleRe)) {
        xml.replace(existingStyleRe, css);
    } else {
        const int idx = xml.indexOf(QLatin1Char('>'), xml.indexOf(QStringLiteral("<svg")));
        if (idx > 0) {
            xml.insert(idx + 1, css);
        }
    }
    return xml.toUtf8();
}

QPixmap SvgColorIconEngine::scaledPixmap(const QSize &size, QIcon::Mode mode, QIcon::State state, qreal scale)
{
    if (size.isEmpty()) {
        return {};
    }

#ifdef KUTE_HAS_SVG
    const QString svgPath = resolveSvgPath(size);
    if (!svgPath.isEmpty()) {
        const QPalette pal = QGuiApplication::palette();
        const QString cacheKey = QStringLiteral("kute_icon_%1_%2x%3_%4_%5_%6_%7_%8_%9")
                                     .arg(svgPath)
                                     .arg(size.width())
                                     .arg(size.height())
                                     .arg(int(mode))
                                     .arg(int(state))
                                     .arg(qRound(scale * 100))
                                     .arg(pal.color(QPalette::Active, QPalette::Window).rgb(), 0, 16)
                                     .arg(pal.color(QPalette::Active, QPalette::WindowText).rgb(), 0, 16)
                                     .arg(pal.color(QPalette::Active, QPalette::Highlight).rgb(), 0, 16);

        QPixmap cached;
        if (QPixmapCache::find(cacheKey, &cached)) {
            return cached;
        }

        QSvgRenderer renderer;
        const QByteArray rawSvg = readSvgBytes(svgPath);
        if (!rawSvg.isEmpty()) {
            renderer.load(injectColorSchemeCss(rawSvg, mode));
        } else {
            renderer.load(svgPath);
        }

        if (renderer.isValid()) {
            const QSize physSize(qMax(1, qRound(size.width() * scale)),
                                 qMax(1, qRound(size.height() * scale)));
            QPixmap pm(physSize);
            pm.setDevicePixelRatio(scale);
            pm.fill(Qt::transparent);
            QPainter p(&pm);
            p.setRenderHint(QPainter::Antialiasing, true);
            p.setRenderHint(QPainter::SmoothPixmapTransform, true);
            renderer.render(&p, QRectF(QPointF(0, 0), QSizeF(size)));
            p.end();
            QPixmapCache::insert(cacheKey, pm);
            return pm;
        }
    }
#else
    Q_UNUSED(scale)
#endif

    // Fallback to standard Qt theme icon lookup
    return QIcon::fromTheme(m_iconName).pixmap(size, mode, state);
}

QPixmap SvgColorIconEngine::pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state)
{
    const qreal dpr = qGuiApp ? qGuiApp->devicePixelRatio() : 1.0;
    return scaledPixmap(size, mode, state, dpr);
}

void SvgColorIconEngine::paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State state)
{
    if (!painter || rect.isEmpty()) {
        return;
    }
    const qreal dpr = painter->device() ? painter->device()->devicePixelRatioF() : 1.0;
    const QPixmap pm = scaledPixmap(rect.size(), mode, state, dpr);
    if (!pm.isNull()) {
        painter->drawPixmap(rect, pm);
    }
}

} // namespace Kute
