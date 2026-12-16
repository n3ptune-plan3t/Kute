#include "svgcoloriconengine.h"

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

namespace Kute {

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
    if (QFileInfo::exists(m_iconName) && m_iconName.endsWith(QStringLiteral(".svg"), Qt::CaseInsensitive)) {
        return m_iconName;
    }

    QStringList themes;
    if (!QIcon::themeName().isEmpty()) {
        themes << QIcon::themeName();
    }
    if (!QIcon::fallbackThemeName().isEmpty()) {
        themes << QIcon::fallbackThemeName();
    }
    themes << QStringLiteral("breeze-dark") << QStringLiteral("breeze") << QStringLiteral("hicolor");
    themes.removeDuplicates();

    const int desired = qMax(targetSize.width(), targetSize.height());
    const QStringList subdirs = {
        desired <= 16 ? QStringLiteral("actions/16") : QStringLiteral("actions/22"),
        QStringLiteral("actions/24"),
        QStringLiteral("actions/symbolic"),
        QStringLiteral("status/22"),
        QStringLiteral("places/22"),
        QStringLiteral("devices/22"),
        QStringLiteral("categories/22"),
        QStringLiteral("apps/scalable"),
        QStringLiteral("scalable/actions"),
        QStringLiteral("scalable/apps")
    };

    for (const QString &searchPath : Config::iconThemeSearchPaths()) {
        for (const QString &theme : themes) {
            for (const QString &sub : subdirs) {
                const QString candidate = QStringLiteral("%1/%2/%3/%4.svg")
                                              .arg(searchPath, theme, sub, m_iconName);
                if (QFileInfo::exists(candidate)) {
                    return candidate;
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
    const QPalette::ColorGroup group = (mode == QIcon::Disabled) ? QPalette::Disabled : QPalette::Active;
    const QColor textColor = (mode == QIcon::Selected)
                                 ? pal.color(group, QPalette::HighlightedText)
                                 : pal.color(group, QPalette::WindowText);
    const QColor bgColor = pal.color(group, QPalette::Window);
    const QColor highlightColor = pal.color(group, QPalette::Highlight);
    const QColor btnText = pal.color(group, QPalette::ButtonText);

    const QString css = QStringLiteral(
        "<style id=\"current-color-scheme\" type=\"text/css\">"
        ".ColorScheme-Text { color:%1; }"
        ".ColorScheme-Background { color:%2; }"
        ".ColorScheme-Highlight { color:%3; }"
        ".ColorScheme-ButtonText { color:%4; }"
        ".ColorScheme-PositiveText { color:#27ae60; }"
        ".ColorScheme-NeutralText { color:#f67400; }"
        ".ColorScheme-NegativeText { color:#da4453; }"
        "</style>")
        .arg(textColor.name(), bgColor.name(), highlightColor.name(), btnText.name());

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
        const QString cacheKey = QStringLiteral("tqt_icon_%1_%2x%3_%4_%5_%6_%7")
                                     .arg(svgPath)
                                     .arg(size.width())
                                     .arg(size.height())
                                     .arg(int(mode))
                                     .arg(qRound(scale * 100))
                                     .arg(pal.color(QPalette::Active, QPalette::WindowText).rgb(), 0, 16)
                                     .arg(pal.color(QPalette::Active, QPalette::Highlight).rgb(), 0, 16);

        QPixmap cached;
        if (QPixmapCache::find(cacheKey, &cached)) {
            return cached;
        }

        QFile f(svgPath);
        if (f.open(QIODevice::ReadOnly)) {
            const QByteArray patched = injectColorSchemeCss(f.readAll(), mode);
            QSvgRenderer renderer(patched);
            if (renderer.isValid()) {
                QPixmap pm(qRound(size.width() * scale), qRound(size.height() * scale));
                pm.setDevicePixelRatio(scale);
                pm.fill(Qt::transparent);
                QPainter p(&pm);
                p.setRenderHint(QPainter::Antialiasing, true);
                renderer.render(&p, QRectF(QPointF(0, 0), QSizeF(size)));
                p.end();
                QPixmapCache::insert(cacheKey, pm);
                return pm;
            }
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
