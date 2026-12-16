#include "textureengine.h"

#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QPixmapCache>
#include <QRegularExpression>
#ifdef QT_WIDGETS_LIB
#include <QWidget>
#endif
#include <cmath>
#include <cstdint>

#ifdef KUTE_HAS_SVG
#include <QSvgRenderer>
#endif

namespace Kute {

namespace {

inline uint32_t hash2D(uint32_t x, uint32_t y, uint32_t seed)
{
    uint32_t h = (x * 374761393u) ^ (y * 668265263u) ^ (seed * 2246822519u);
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

inline qreal hashFloat(uint32_t x, uint32_t y, uint32_t seed)
{
    return static_cast<qreal>(hash2D(x, y, seed) & 0xFFFFu) / 65535.0;
}

} // namespace

void TextureEngine::setSettings(const TextureSettings &settings)
{
    m_settings = settings;
}

void TextureEngine::clearCache()
{
    QPixmapCache::clear();
}

qreal TextureEngine::snappedHairlineWidth(const QPainter *painter, qreal logicalWidth)
{
    const qreal dpr = (painter && painter->device()) ? qMax(1.0, painter->device()->devicePixelRatioF()) : 1.0;
    const qreal devicePx = qMax(1.0, std::round(logicalWidth * dpr));
    return devicePx / dpr;
}

QRectF TextureEngine::snappedRect(const QRectF &rect, const QPainter *painter)
{
    const qreal dpr = (painter && painter->device()) ? qMax(1.0, painter->device()->devicePixelRatioF()) : 1.0;
    const qreal halfPx = 0.5 / dpr;
    auto snap = [dpr](qreal v) { return std::round(v * dpr) / dpr; };
    return QRectF(
        snap(rect.left()) + halfPx,
        snap(rect.top()) + halfPx,
        qMax(0.0, snap(rect.width()) - (1.0 / dpr)),
        qMax(0.0, snap(rect.height()) - (1.0 / dpr))
    );
}

QPainter::CompositionMode TextureEngine::toCompositionMode(TextureBlend blend)
{
    switch (blend) {
    case TextureBlend::SourceOver: return QPainter::CompositionMode_SourceOver;
    case TextureBlend::Overlay:    return QPainter::CompositionMode_Overlay;
    case TextureBlend::SoftLight:  return QPainter::CompositionMode_SoftLight;
    case TextureBlend::Multiply:   return QPainter::CompositionMode_Multiply;
    }
    return QPainter::CompositionMode_SoftLight;
}

QPixmap TextureEngine::generatePaperGrain(int sizePx, qreal dpr, bool darkSurface)
{
    QImage img(sizePx, sizePx, QImage::Format_ARGB32_Premultiplied);
    const uint32_t seed = darkSurface ? 0x5A17C3u : 0x3B91E7u;

    for (int y = 0; y < sizePx; ++y) {
        auto *scan = reinterpret_cast<QRgb *>(img.scanLine(y));
        for (int x = 0; x < sizePx; ++x) {
            const qreal fine = hashFloat(uint32_t(x), uint32_t(y), seed);
            const qreal coarse = hashFloat(uint32_t(x / 3), uint32_t(y / 3), seed ^ 0x9E3779B9u);
            const int v = qBound(0, qRound((fine * 0.72 + coarse * 0.28) * 255.0), 255);
            scan[x] = qRgba(v, v, v, 255);
        }
    }
    QPixmap pm = QPixmap::fromImage(img);
    pm.setDevicePixelRatio(dpr);
    return pm;
}

QPixmap TextureEngine::generateBrushedMetal(int sizePx, qreal dpr, bool darkSurface)
{
    QImage img(sizePx, sizePx, QImage::Format_ARGB32_Premultiplied);
    const uint32_t seed = darkSurface ? 0x71C2A9u : 0x18F4D2u;

    for (int y = 0; y < sizePx; ++y) {
        auto *scan = reinterpret_cast<QRgb *>(img.scanLine(y));
        const qreal rowBase = hashFloat(0u, uint32_t(y), seed);
        const qreal rowBand = 0.5 + 0.5 * std::sin((2.0 * M_PI * y) / qMax(8, sizePx / 4));
        for (int x = 0; x < sizePx; ++x) {
            const qreal streak = 0.65 * rowBase
                               + 0.20 * hashFloat(uint32_t(x / 8), uint32_t(y), seed + 17u)
                               + 0.15 * rowBand;
            const int v = qBound(0, qRound(streak * 255.0), 255);
            scan[x] = qRgba(v, v, v, 255);
        }
    }
    QPixmap pm = QPixmap::fromImage(img);
    pm.setDevicePixelRatio(dpr);
    return pm;
}

QPixmap TextureEngine::generateLinenWeave(int sizePx, qreal dpr, bool darkSurface)
{
    QImage img(sizePx, sizePx, QImage::Format_ARGB32_Premultiplied);
    const int pitch = qMax(4, qRound(6.0 * dpr));
    const uint32_t seed = darkSurface ? 0x44A1B2u : 0x82E3C4u;

    for (int y = 0; y < sizePx; ++y) {
        auto *scan = reinterpret_cast<QRgb *>(img.scanLine(y));
        const qreal wy = std::sin((2.0 * M_PI * y) / pitch);
        for (int x = 0; x < sizePx; ++x) {
            const qreal wx = std::sin((2.0 * M_PI * x) / pitch);
            const bool warpOver = (((x / pitch) + (y / pitch)) & 1) == 0;
            const qreal weave = warpOver ? (0.55 + 0.25 * wx + 0.10 * wy)
                                         : (0.45 + 0.25 * wy + 0.10 * wx);
            const qreal micro = (hashFloat(uint32_t(x), uint32_t(y), seed) - 0.5) * 0.12;
            const int v = qBound(0, qRound((weave + micro) * 255.0), 255);
            scan[x] = qRgba(v, v, v, 255);
        }
    }
    QPixmap pm = QPixmap::fromImage(img);
    pm.setDevicePixelRatio(dpr);
    return pm;
}

QPixmap TextureEngine::generateMicroDot(int sizePx, qreal dpr, bool darkSurface)
{
    QPixmap pm(sizePx, sizePx);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    const qreal logical = sizePx / dpr;
    const qreal step = 8.0;
    const QColor dotColor = darkSurface ? QColor(255, 255, 255, 190) : QColor(0, 0, 0, 175);
    p.setPen(Qt::NoPen);
    p.setBrush(dotColor);

    for (qreal y = step * 0.5; y < logical; y += step) {
        for (qreal x = step * 0.5; x < logical; x += step) {
            p.drawEllipse(QPointF(x, y), 1.0, 1.0);
        }
    }
    p.end();
    return pm;
}

QPixmap TextureEngine::generateFrostedGlass(int sizePx, qreal dpr, bool darkSurface)
{
    QImage img(sizePx, sizePx, QImage::Format_ARGB32_Premultiplied);
    const uint32_t seed = darkSurface ? 0xC0FFEEu : 0xBEEF42u;

    for (int y = 0; y < sizePx; ++y) {
        auto *scan = reinterpret_cast<QRgb *>(img.scanLine(y));
        const qreal verticalSheen = 1.0 - (static_cast<qreal>(y) / qMax(1, sizePx)) * 0.35;
        for (int x = 0; x < sizePx; ++x) {
            const qreal frost = 0.65 * hashFloat(uint32_t(x), uint32_t(y), seed)
                              + 0.35 * hashFloat(uint32_t(x / 2), uint32_t(y / 2), seed ^ 0x13579Bu);
            const qreal val = qBound(0.0, 0.35 + 0.45 * frost + 0.20 * verticalSheen, 1.0);
            const int v = qRound(val * 255.0);
            scan[x] = qRgba(v, v, v, 210);
        }
    }
    QPixmap pm = QPixmap::fromImage(img);
    pm.setDevicePixelRatio(dpr);
    return pm;
}

QByteArray TextureEngine::injectSvgPaletteCss(const QByteArray &svgBytes, const QPalette &pal)
{
    if (!svgBytes.contains("ColorScheme-")) {
        return svgBytes;
    }

    const QString css = QStringLiteral(
        "<style id=\"current-color-scheme\" type=\"text/css\">"
        ".ColorScheme-Window { color:%1; }"
        ".ColorScheme-Text { color:%2; }"
        ".ColorScheme-Highlight { color:%3; }"
        ".ColorScheme-Button { color:%4; }"
        "</style>")
        .arg(pal.color(QPalette::Active, QPalette::Window).name(),
             pal.color(QPalette::Active, QPalette::WindowText).name(),
             pal.color(QPalette::Active, QPalette::Highlight).name(),
             pal.color(QPalette::Active, QPalette::Button).name());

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

QPixmap TextureEngine::loadCustomTexture(const TextureProfile &profile, qreal dpr, const QPalette *palette)
{
    if (profile.customImagePath.isEmpty() || !QFileInfo::exists(profile.customImagePath)) {
        return {};
    }

    const QString path = profile.customImagePath;
#ifdef KUTE_HAS_SVG
    if (path.endsWith(QStringLiteral(".svg"), Qt::CaseInsensitive)) {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) {
            return {};
        }
        QByteArray bytes = f.readAll();
        if (palette) {
            bytes = injectSvgPaletteCss(bytes, *palette);
        }
        QSvgRenderer renderer(bytes);
        if (!renderer.isValid()) {
            return {};
        }
        QSize defSize = renderer.defaultSize();
        if (defSize.isEmpty()) {
            defSize = QSize(128, 128);
        }
        const int w = qBound(16, qRound(defSize.width() * profile.scale * dpr), 1024);
        const int h = qBound(16, qRound(defSize.height() * profile.scale * dpr), 1024);
        QPixmap pm(w, h);
        pm.setDevicePixelRatio(dpr);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing, true);
        renderer.render(&p, QRectF(0, 0, w / dpr, h / dpr));
        p.end();
        return pm;
    }
#else
    Q_UNUSED(palette)
#endif

    QImage img(path);
    if (img.isNull()) {
        return {};
    }
    if (!qFuzzyCompare(profile.scale, 1.0)) {
        const QSize scaled(
            qBound(16, qRound(img.width() * profile.scale), 1024),
            qBound(16, qRound(img.height() * profile.scale), 1024)
        );
        img = img.scaled(scaled, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    QPixmap pm = QPixmap::fromImage(img);
    pm.setDevicePixelRatio(dpr);
    return pm;
}

QPixmap TextureEngine::textureTileForProfile(const TextureProfile &profile,
                                             qreal dpr,
                                             bool darkSurface,
                                             const QPalette *palette) const
{
    if (profile.type == TextureType::None || profile.opacity <= 0.001) {
        return {};
    }

    const qreal clampedDpr = qBound(1.0, dpr, 4.0);
    const int scaleBucket = qRound(profile.scale * 100.0);
    const int dprBucket = qRound(clampedDpr * 100.0);
    const QString palHash = (profile.type == TextureType::CustomImage && palette)
                                ? QString::number(palette->color(QPalette::Active, QPalette::Highlight).rgb(), 16)
                                : QString();

    const QString key = QStringLiteral("tqt2_tex_%1_%2_%3_%4_%5_%6")
                            .arg(static_cast<int>(profile.type))
                            .arg(scaleBucket)
                            .arg(dprBucket)
                            .arg(darkSurface ? 1 : 0)
                            .arg(profile.type == TextureType::CustomImage ? profile.customImagePath : QString())
                            .arg(palHash);

    QPixmap cached;
    if (QPixmapCache::find(key, &cached)) {
        return cached;
    }

    const int tilePx = qBound(32, qRound(96.0 * profile.scale * clampedDpr), 512);
    QPixmap generated;
    switch (profile.type) {
    case TextureType::PaperGrain:
        generated = generatePaperGrain(tilePx, clampedDpr, darkSurface);
        break;
    case TextureType::BrushedMetal:
        generated = generateBrushedMetal(tilePx, clampedDpr, darkSurface);
        break;
    case TextureType::LinenWeave:
        generated = generateLinenWeave(tilePx, clampedDpr, darkSurface);
        break;
    case TextureType::MicroDot:
        generated = generateMicroDot(tilePx, clampedDpr, darkSurface);
        break;
    case TextureType::FrostedGlass:
        generated = generateFrostedGlass(tilePx, clampedDpr, darkSurface);
        break;
    case TextureType::CustomImage:
        generated = loadCustomTexture(profile, clampedDpr, palette);
        break;
    case TextureType::None:
        break;
    }

    if (!generated.isNull()) {
        QPixmapCache::insert(key, generated);
    }
    return generated;
}

QPixmap TextureEngine::textureTile(qreal dpr, bool darkSurface) const
{
    TextureProfile p;
    p.type = m_settings.type;
    p.customImagePath = m_settings.customImagePath;
    p.tiling = m_settings.tiling;
    p.blend = m_settings.blend;
    p.opacity = m_settings.opacity;
    p.scale = m_settings.scale;
    return textureTileForProfile(p, dpr, darkSurface, nullptr);
}

void TextureEngine::paintSurfaceTexture(QPainter *painter,
                                        const QRectF &rect,
                                        TextureSurfaceFlag surfaceFlag,
                                        const QColor &baseColor,
                                        const QPainterPath &clipPath,
                                        qreal opacityMultiplier,
                                        const QWidget *widget,
                                        const QPalette *palette) const
{
    if (!painter || rect.isEmpty()) {
        return;
    }
    if ((m_settings.surfaceMask & surfaceFlag) == 0) {
        return;
    }

    const TextureProfile profile = m_settings.profileForSurface(surfaceFlag);
    if (profile.type == TextureType::None || profile.opacity <= 0.001) {
        return;
    }

    const qreal dpr = painter->device() ? painter->device()->devicePixelRatioF() : 1.0;
    const bool darkSurface = baseColor.lightnessF() < 0.5;
    const QPixmap tile = textureTileForProfile(profile, dpr, darkSurface, palette);
    if (tile.isNull()) {
        return;
    }

    painter->save();
    if (!clipPath.isEmpty()) {
        painter->setClipPath(clipPath, Qt::IntersectClip);
    } else {
        painter->setClipRect(rect, Qt::IntersectClip);
    }

    const auto compMode = (profile.type == TextureType::MicroDot)
                              ? QPainter::CompositionMode_SourceOver
                              : toCompositionMode(profile.blend);

    painter->setCompositionMode(compMode);
    painter->setOpacity(qBound(0.0, profile.opacity * opacityMultiplier, 1.0));

    if (profile.tiling == TextureTiling::Stretch) {
        painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
        painter->drawPixmap(rect, tile, QRectF(0, 0, tile.width(), tile.height()));
    } else if (profile.tiling == TextureTiling::NineSlice && tile.width() >= 24 && tile.height() >= 24) {
        const qreal tw = tile.width() / tile.devicePixelRatio();
        const qreal th = tile.height() / tile.devicePixelRatio();
        const qreal border = qMin(tw, th) * 0.25;
        const qreal dstB = qMin(border, qMin(rect.width(), rect.height()) * 0.35);
        const qreal sx[4] = {0, border * tile.devicePixelRatio(), (tw - border) * tile.devicePixelRatio(), qreal(tile.width())};
        const qreal sy[4] = {0, border * tile.devicePixelRatio(), (th - border) * tile.devicePixelRatio(), qreal(tile.height())};
        const qreal dx[4] = {rect.left(), rect.left() + dstB, rect.right() - dstB, rect.right()};
        const qreal dy[4] = {rect.top(), rect.top() + dstB, rect.bottom() - dstB, rect.bottom()};
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                const QRectF dst(dx[c], dy[r], dx[c + 1] - dx[c], dy[r + 1] - dy[r]);
                const QRectF src(sx[c], sy[r], sx[c + 1] - sx[c], sy[r + 1] - sy[r]);
                if (!dst.isEmpty() && !src.isEmpty()) {
                    painter->drawPixmap(dst, tile, src);
                }
            }
        }
    } else {
        // Window-anchored seamless tiling prevents texture seams across child controls
        QPointF origin(0.0, 0.0);
#ifdef QT_WIDGETS_LIB
        if (m_settings.windowAnchoredTiling && widget && widget->window()) {
            origin = QPointF(widget->mapTo(widget->window(), QPoint(0, 0)));
        }
#else
        Q_UNUSED(widget)
#endif
        painter->drawTiledPixmap(rect, tile, origin);
    }

    painter->restore();
}

} // namespace Kute
