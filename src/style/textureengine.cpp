#include "textureengine.h"

#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QLinearGradient>
#include <QPixmapCache>
#include <QRadialGradient>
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

inline qreal hashSigned(uint32_t x, uint32_t y, uint32_t seed)
{
    // Centered in [-1.0, +1.0] for luminance-neutral SoftLight/Overlay blending
    return (static_cast<qreal>(hash2D(x, y, seed) & 0xFFFFu) / 32767.5) - 1.0;
}

inline qreal smoothstep(qreal t)
{
    return t * t * (3.0 - 2.0 * t);
}

// Toroidal (seamlessly wrapped) bilinear value noise over [0, periodX) x [0, periodY)
inline qreal toroidalValueNoise(qreal u, qreal v, uint32_t periodX, uint32_t periodY, uint32_t seed)
{
    const qreal fx = u * static_cast<qreal>(periodX);
    const qreal fy = v * static_cast<qreal>(periodY);
    const uint32_t x0 = static_cast<uint32_t>(std::floor(fx)) % periodX;
    const uint32_t y0 = static_cast<uint32_t>(std::floor(fy)) % periodY;
    const uint32_t x1 = (x0 + 1u) % periodX;
    const uint32_t y1 = (y0 + 1u) % periodY;
    const qreal tx = smoothstep(fx - std::floor(fx));
    const qreal ty = smoothstep(fy - std::floor(fy));

    const qreal n00 = hashSigned(x0, y0, seed);
    const qreal n10 = hashSigned(x1, y0, seed);
    const qreal n01 = hashSigned(x0, y1, seed);
    const qreal n11 = hashSigned(x1, y1, seed);

    const qreal nx0 = n00 + (n10 - n00) * tx;
    const qreal nx1 = n01 + (n11 - n01) * tx;
    return nx0 + (nx1 - nx0) * ty;
}

// Wrap a centered noise sample [-1, +1] around neutral mid-gray (128) with calibrated amplitude
inline int neutralGray(qreal centeredSample, qreal amplitude)
{
    return qBound(0, qRound(128.0 + centeredSample * amplitude), 255);
}

} // namespace

void TextureEngine::setSettings(const TextureSettings &settings)
{
    m_settings = settings;
    m_tileCache.clear();
    m_frostCache.clear();
}

void TextureEngine::setHighContrast(bool enabled)
{
    m_highContrast = enabled;
    m_frostCache.clear();
}

void TextureEngine::clearCache()
{
    QPixmapCache::clear();
}

bool TextureEngine::isSurfaceTextured(TextureSurfaceFlag surfaceFlag) const
{
    if (m_highContrast || (m_settings.surfaceMask & surfaceFlag) == 0) {
        return false;
    }
    const TextureProfile profile = m_settings.profileForSurface(surfaceFlag);
    return profile.type != TextureType::None
           && profile.opacity * surfaceDeferenceFactor(surfaceFlag) > 0.001;
}

bool TextureEngine::isGradientActive() const
{
    return !m_highContrast
           && m_settings.gradientMode != GradientFillMode::None
           && m_settings.gradientStrength > 0.001;
}

QBrush TextureEngine::makeGradientBrush(const QRectF &rect,
                                        const QColor &baseColor,
                                        bool sunken,
                                        qreal strengthScale) const
{
    const qreal effectiveStrength = qBound(0.0, m_settings.gradientStrength * strengthScale, 0.30);
    if (!isGradientActive()
        || effectiveStrength <= 0.001
        || rect.width() < 2.0
        || rect.height() < 2.0) {
        return QBrush(baseColor);
    }

    // Shift lightness symmetrically in HSL space so tinted controls (e.g. Primary CTA)
    // keep their hue/saturation instead of desaturating toward gray/white as in naive sRGB mixing.
    // 3-stop anchoring at baseColor (0.50) guarantees exact palette parity & WCAG contrast preservation.
    const bool dark = baseColor.lightnessF() < 0.5;
    const qreal delta = dark ? (effectiveStrength * 0.58) : (effectiveStrength * 0.45);
    const qreal h = baseColor.hslHueF();
    const qreal s = baseColor.hslSaturationF();
    const qreal l = baseColor.lightnessF();
    const qreal a = baseColor.alphaF();

    const QColor hi = QColor::fromHslF(h, qBound(0.0, s * (dark ? 0.98 : 1.02), 1.0),
                                      qBound(0.0, l + delta, 1.0), a);
    const QColor lo = QColor::fromHslF(h, qBound(0.0, s * (dark ? 1.03 : 1.02), 1.0),
                                      qBound(0.0, l - delta, 1.0), a);
    const QColor cStart = sunken ? lo : hi;
    const QColor cEnd = sunken ? hi : lo;

    if (m_settings.gradientMode == GradientFillMode::Radial) {
        const QPointF center(rect.center().x(), rect.top() + rect.height() * 0.25);
        const qreal rad = qMax(rect.width(), rect.height()) * 0.85;
        QRadialGradient rg(center, rad);
        rg.setColorAt(0.0, cStart);
        rg.setColorAt(0.50, baseColor);
        rg.setColorAt(1.0, cEnd);
        return QBrush(rg);
    }

    QLinearGradient lg;
    switch (m_settings.gradientMode) {
    case GradientFillMode::Horizontal:
        lg = QLinearGradient(rect.topLeft(), rect.topRight());
        break;
    case GradientFillMode::Diagonal:
        lg = QLinearGradient(rect.topLeft(), rect.bottomRight());
        break;
    case GradientFillMode::Vertical:
    default:
        lg = QLinearGradient(rect.topLeft(), rect.bottomLeft());
        break;
    }
    lg.setColorAt(0.0, cStart);
    lg.setColorAt(0.50, baseColor);
    lg.setColorAt(1.0, cEnd);
    return QBrush(lg);
}

QPixmap TextureEngine::cachedFrostCorner(int heightBucket, qreal dpr, int intensityBucket, bool darkSurface, bool rightSide, bool subtle) const
{
    const qreal clampedDpr = qBound(1.0, dpr, 4.0);
    const int dprBucket = qRound(clampedDpr * 100.0);
    const int iBucket = qBound(2, intensityBucket, 12);
    const FrostCacheKey key{0, heightBucket, dprBucket, iBucket, darkSurface, rightSide, subtle};
    const auto it = m_frostCache.constFind(key);
    if (it != m_frostCache.constEnd()) {
        return it.value();
    }

    const qreal intensity = qreal(iBucket) / 10.0;
    const int logicalW = subtle ? 26 : 40;
    const int logicalH = qBound(16, heightBucket, 96);
    const int pxW = qMax(1, qRound(logicalW * clampedDpr));
    const int pxH = qMax(1, qRound(logicalH * clampedDpr));

    QPixmap pm(pxW, pxH);
    pm.setDevicePixelRatio(clampedDpr);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);

    // Light surfaces use a crisper cool glacier-ice blue so rosettes read delicately on pure white inputs
    const QColor frostRgb = darkSurface ? QColor(225, 238, 255) : QColor(82, 134, 188);
    const int baseGlow = subtle ? (darkSurface ? 24 : 20) : (darkSurface ? 52 : 40);
    const int baseStar = subtle ? (darkSurface ? 52 : 48) : (darkSurface ? 105 : 88);
    const int baseDust = subtle ? (darkSurface ? 58 : 48) : (darkSurface ? 115 : 92);

    const int glowAlpha = qBound(4, qRound(baseGlow * intensity), 140);
    const int starAlpha = qBound(10, qRound(baseStar * intensity), 180);
    const int dustAlpha = qBound(10, qRound(baseDust * intensity), 180);

    const qreal anchorX = rightSide ? qreal(logicalW) : 0.0;
    const qreal dir = rightSide ? -1.0 : 1.0;

    QLinearGradient glow(QPointF(anchorX, 0.0), QPointF(anchorX + dir * logicalW, 0.0));
    glow.setColorAt(0.0, QColor(frostRgb.red(), frostRgb.green(), frostRgb.blue(), glowAlpha));
    glow.setColorAt(1.0, Qt::transparent);
    p.fillRect(QRectF(0.0, 0.0, logicalW, logicalH), glow);

    // Compact 6-point crystal rosettes hugging strictly near the outer corner edge
    auto drawStar = [&](const QPointF &center, qreal rad, int alpha) {
        p.setPen(QPen(QColor(frostRgb.red(), frostRgb.green(), frostRgb.blue(), alpha),
                      subtle ? 0.72 : 0.85, Qt::SolidLine, Qt::RoundCap));
        for (int k = 0; k < 6; ++k) {
            const qreal ang = k * (M_PI / 3.0);
            const QPointF tip(center.x() + std::cos(ang) * rad, center.y() + std::sin(ang) * rad);
            p.drawLine(center, tip);
            if (!subtle && rad >= 5.0) {
                const QPointF mid(center.x() + std::cos(ang) * rad * 0.62,
                                  center.y() + std::sin(ang) * rad * 0.62);
                p.drawLine(mid, QPointF(mid.x() + std::cos(ang + 0.65) * rad * 0.28,
                                        mid.y() + std::sin(ang + 0.65) * rad * 0.28));
                p.drawLine(mid, QPointF(mid.x() + std::cos(ang - 0.65) * rad * 0.28,
                                        mid.y() + std::sin(ang - 0.65) * rad * 0.28));
            }
        }
    };

    const int stars = (logicalH >= 36) ? 2 : 1;
    for (int i = 0; i < stars; ++i) {
        const uint32_t h = hash2D(uint32_t(i + 5), rightSide ? 23u : 11u, 0x1CE0u);
        const qreal sx = anchorX + dir * (subtle ? (4.5 + qreal(h % 8u)) : (6.5 + qreal(h % 14u)));
        const qreal sy = (stars == 1)
                             ? (logicalH * 0.50)
                             : (i == 0 ? logicalH * 0.28 : logicalH * 0.74);
        const qreal rad = subtle ? (2.6 + qreal((h >> 7) % 2u)) : (3.6 + qreal((h >> 7) % 3u));
        drawStar(QPointF(sx, sy), rad, starAlpha);
    }

    p.setPen(Qt::NoPen);
    const int dustCount = subtle ? 6 : 12;
    for (int s = 0; s < dustCount; ++s) {
        const uint32_t hs = hash2D(uint32_t(s + 30), rightSide ? 9u : 5u, 0x5A0Fu);
        const qreal dist = 1.5 + qreal(hs % uint32_t(qMax(4, logicalW - 4)));
        const qreal sx = anchorX + dir * dist;
        const qreal sy = 2.0 + qreal((hs >> 8) % uint32_t(qMax(4, logicalH - 4)));
        const qreal fade = qMax(0.18, 1.0 - dist / qreal(logicalW));
        p.setBrush(QColor(frostRgb.red(), frostRgb.green(), frostRgb.blue(), qRound(dustAlpha * fade)));
        p.drawEllipse(QPointF(sx, sy), 0.75, 0.75);
    }

    p.end();
    if (m_frostCache.size() >= 48) {
        m_frostCache.clear();
    }
    m_frostCache.insert(key, pm);
    return pm;
}

QPixmap TextureEngine::cachedSnowCap(int widthBucket, qreal dpr, int intensityBucket, bool darkSurface, bool subtle) const
{
    const qreal clampedDpr = qBound(1.0, dpr, 4.0);
    const int dprBucket = qRound(clampedDpr * 100.0);
    const int iBucket = qBound(2, intensityBucket, 12);
    const FrostCacheKey key{1, widthBucket, dprBucket, iBucket, darkSurface, false, subtle};
    const auto it = m_frostCache.constFind(key);
    if (it != m_frostCache.constEnd()) {
        return it.value();
    }

    const qreal intensity = qreal(iBucket) / 10.0;
    const int logicalW = qBound(48, widthBucket, 640);
    const qreal baseH = subtle ? 3.0 : 4.4;
    const int logicalH = int(std::ceil(baseH)) + 2;
    const int pxW = qMax(1, qRound(logicalW * clampedDpr));
    const int pxH = qMax(1, qRound(logicalH * clampedDpr));

    QPixmap pm(pxW, pxH);
    pm.setDevicePixelRatio(clampedDpr);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);

    const qreal startX = 1.0;
    const qreal endX = logicalW - 1.0;
    const qreal span = qMax(12.0, endX - startX);
    QPainterPath waveEdge;
    QPainterPath snow;
    snow.moveTo(startX, 0.0);
    snow.lineTo(endX, 0.0);
    const int segs = qBound(6, int(span / 26.0), 22);
    for (int i = segs; i >= 0; --i) {
        const qreal t = qreal(i) / segs;
        const qreal x = startX + span * t;
        const qreal edgeFade = 0.32 + 0.68 * std::sin(t * M_PI);
        const qreal wave = 0.68 + 0.32 * std::sin(t * M_PI * qMax(2.0, span / 54.0));
        const qreal y = baseH * wave * edgeFade;
        if (i == segs) {
            snow.lineTo(x, y);
            waveEdge.moveTo(x, y);
        } else {
            const qreal nextX = startX + span * (qreal(i + 1) / segs);
            const qreal cx = (nextX + x) * 0.5;
            snow.quadTo(cx, y + 0.45, x, y - 0.30);
            waveEdge.quadTo(cx, y + 0.45, x, y - 0.30);
        }
    }
    snow.closeSubpath();

    auto scaleAlpha = [&](int a) { return qBound(12, qRound(a * intensity), 255); };
    QLinearGradient sg(QPointF(0.0, 0.0), QPointF(0.0, baseH + 0.8));
    if (darkSurface) {
        sg.setColorAt(0.0, QColor(240, 246, 255, scaleAlpha(subtle ? 215 : 245)));
        sg.setColorAt(0.65, QColor(200, 220, 242, scaleAlpha(subtle ? 175 : 220)));
        sg.setColorAt(1.0, QColor(168, 194, 226, scaleAlpha(subtle ? 110 : 165)));
    } else {
        // Distinct icy sky-tint belly so snow reads clearly on pure white (#FFFFFF) light surfaces
        sg.setColorAt(0.0, QColor(255, 255, 255, scaleAlpha(subtle ? 235 : 255)));
        sg.setColorAt(0.55, QColor(202, 224, 246, scaleAlpha(subtle ? 205 : 235)));
        sg.setColorAt(1.0, QColor(156, 194, 232, scaleAlpha(subtle ? 155 : 200)));
    }
    p.setPen(Qt::NoPen);
    p.setBrush(sg);
    p.drawPath(snow);

    // Subtle crisp edge contour: cool glacier rim in light mode, faint frost highlight in dark mode
    if (!darkSurface) {
        p.setPen(QPen(QColor(112, 158, 206, scaleAlpha(subtle ? 110 : 145)), 0.65, Qt::SolidLine, Qt::RoundCap));
        p.setBrush(Qt::NoBrush);
        p.drawPath(waveEdge);
    } else {
        p.setPen(QPen(QColor(245, 250, 255, scaleAlpha(subtle ? 75 : 110)), 0.55, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(startX + 2.0, 0.35), QPointF(endX - 2.0, 0.35));
    }
    p.end();

    if (m_frostCache.size() >= 48) {
        m_frostCache.clear();
    }
    m_frostCache.insert(key, pm);
    return pm;
}

void TextureEngine::paintWinterFrostOverlay(QPainter *painter,
                                            const QRectF &rect,
                                            const QPainterPath &clipPath,
                                            bool darkSurface,
                                            bool drawSnowCap,
                                            bool drawCornerFrost,
                                            bool drawSnowFlecks,
                                            bool subtleContent) const
{
    if (!painter || m_highContrast || m_settings.seasonalEffect != SeasonalEffect::WinterFrost) {
        return;
    }
    if (rect.width() < 12.0 || rect.height() < 6.0) {
        return;
    }

    const bool wantSnow = drawSnowCap && m_settings.seasonalSnowCap;
    const bool wantCorners = drawCornerFrost && m_settings.seasonalCornerFrost;
    const int iBucket = qBound(2, qRound(m_settings.seasonalIntensity * 10.0), 12);
    const qreal intensity = qreal(iBucket) / 10.0;
    const qreal dpr = painter->device() ? painter->device()->devicePixelRatioF() : 1.0;

    // Compact micro-frost path for small controls (checkboxes, radio buttons, slim progress bars)
    if (rect.width() < 28.0 || rect.height() < 16.0) {
        if (!wantCorners && !wantSnow) {
            return;
        }
        painter->save();
        if (!clipPath.isEmpty()) {
            painter->setClipPath(clipPath, Qt::IntersectClip);
        } else {
            painter->setClipRect(rect, Qt::IntersectClip);
        }
        painter->setRenderHint(QPainter::Antialiasing, true);
        const qreal microScale = subtleContent ? 0.55 : 0.85;
        if (wantCorners) {
            const qreal rGlow = qMin(rect.width(), rect.height()) * 0.72;
            const QColor ice = darkSurface
                                   ? QColor(218, 236, 255, qBound(12, qRound(88 * intensity * microScale), 130))
                                   : QColor(126, 178, 230, qBound(12, qRound(76 * intensity * microScale), 115));
            const QPointF corners[2] = {rect.topLeft(), rect.topRight()};
            for (const QPointF &pt : corners) {
                QRadialGradient g(pt, rGlow);
                g.setColorAt(0.0, ice);
                g.setColorAt(1.0, QColor(ice.red(), ice.green(), ice.blue(), 0));
                painter->setPen(Qt::NoPen);
                painter->setBrush(g);
                painter->drawRect(rect);
            }
        }
        if (wantSnow) {
            const qreal capH = qBound(1.2, rect.height() * 0.16, 2.6);
            QLinearGradient snowGrad(rect.left(), rect.top(), rect.left(), rect.top() + capH);
            const QColor topCol = darkSurface
                                      ? QColor(244, 249, 255, qBound(24, qRound(155 * intensity * microScale), 210))
                                      : QColor(255, 255, 255, qBound(36, qRound(195 * intensity * microScale), 235));
            snowGrad.setColorAt(0.0, topCol);
            snowGrad.setColorAt(1.0, QColor(topCol.red(), topCol.green(), topCol.blue(), 0));
            painter->setPen(Qt::NoPen);
            painter->setBrush(snowGrad);
            painter->drawRect(QRectF(rect.left(), rect.top(), rect.width(), capH));
        }
        painter->restore();
        return;
    }

    // 1. Subtle deterministic snow flecks across large window backgrounds (zero idle timer overhead)
    if (drawSnowFlecks) {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setPen(Qt::NoPen);
        const QColor fleckCol = darkSurface
                                    ? QColor(235, 244, 255, qBound(18, qRound(125 * intensity), 190))
                                    : QColor(102, 150, 200, qBound(18, qRound(98 * intensity), 160));
        const int step = 104;
        const int cols = qMin(22, int(rect.width()) / step + 1);
        const int rows = qMin(14, int(rect.height()) / step + 1);
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < cols; ++col) {
                const uint32_t h1 = hash2D(uint32_t(col + 3), uint32_t(row + 7), 0xF1057u);
                const uint32_t h2 = hash2D(uint32_t(col + 11), uint32_t(row + 19), 0xC01Du);
                const qreal fx = rect.left() + (col * step) + qreal(h1 % step);
                const qreal fy = rect.top() + (row * step) + qreal(h2 % step);
                const qreal rad = (h1 & 3u) == 0u ? 1.55 : 0.95;
                QColor c = fleckCol;
                c.setAlpha(qRound(c.alpha() * (0.40 + 0.60 * qreal((h2 >> 8) & 0xFFu) / 255.0)));
                painter->setBrush(c);
                painter->drawEllipse(QPointF(fx, fy), rad, rad);
            }
        }
        painter->restore();
    }

    if (!wantCorners && !wantSnow) {
        return;
    }

    painter->save();
    if (!clipPath.isEmpty()) {
        painter->setClipPath(clipPath, Qt::IntersectClip);
    } else {
        painter->setClipRect(rect, Qt::IntersectClip);
    }

    // 2. Fast blit of cached DPR-aware corner frost sprites (zero per-paint sin/cos math)
    if (wantCorners) {
        const int hBucket = qBound(16, (qRound(rect.height()) + 7) & ~7, 64);
        const QPixmap leftPm = cachedFrostCorner(hBucket, dpr, iBucket, darkSurface, false, subtleContent);
        const QPixmap rightPm = cachedFrostCorner(hBucket, dpr, iBucket, darkSurface, true, subtleContent);
        const qreal spriteW = leftPm.width() / leftPm.devicePixelRatio();
        const qreal drawW = qMin(spriteW, rect.width() * 0.25);
        const QRectF leftDst(rect.left(), rect.top(), drawW, rect.height());
        const QRectF rightDst(rect.right() - drawW, rect.top(), drawW, rect.height());
        painter->drawPixmap(leftDst, leftPm, QRectF(0, 0, drawW * leftPm.devicePixelRatio(), leftPm.height()));
        painter->drawPixmap(rightDst, rightPm, QRectF((spriteW - drawW) * rightPm.devicePixelRatio(), 0,
                                                      drawW * rightPm.devicePixelRatio(), rightPm.height()));
    }

    // 3. Fast blit of cached wavy snow-cap rim inside the top edge
    if (wantSnow && rect.width() >= 48.0) {
        const int wBucket = qBound(64, (qRound(rect.width()) + 31) & ~31, 640);
        const QPixmap capPm = cachedSnowCap(wBucket, dpr, iBucket, darkSurface, subtleContent);
        const qreal capH = capPm.height() / capPm.devicePixelRatio();
        painter->drawPixmap(QRectF(rect.left(), rect.top(), rect.width(), capH),
                            capPm, QRectF(0, 0, capPm.width(), capPm.height()));
    }

    painter->restore();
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

qreal TextureEngine::surfaceDeferenceFactor(TextureSurfaceFlag surfaceFlag)
{
    // Kute Laptop HIG surface deference hierarchy:
    // Calm reading/typing fields receive the lightest grain; elevated controls keep full tactility.
    switch (surfaceFlag) {
    case SurfaceInputs:   return 0.45;
    case SurfaceWindow:   return 0.85;
    case SurfaceToolbars: return 0.90;
    case SurfaceMenus:    return 0.85;
    case SurfaceControls: return 1.00;
    case SurfaceNone:     return 0.00;
    case SurfaceAll:      return 1.00;
    }
    return 1.00;
}

QPixmap TextureEngine::generatePaperGrain(int sizePx, qreal dpr, bool darkSurface)
{
    // Calm matte Mica-inspired paper grain: toroidal dual-octave isotropic value noise
    // plus subtle anti-banding micro-dither, centered strictly around mid-gray (128).
    QImage img(sizePx, sizePx, QImage::Format_ARGB32_Premultiplied);
    const uint32_t seed = darkSurface ? 0x5A17C3u : 0x3B91E7u;
    const uint32_t coarsePeriod = static_cast<uint32_t>(qMax(6, sizePx / 6));
    const qreal amplitude = darkSurface ? 28.0 : 24.0;
    const qreal invSize = 1.0 / static_cast<qreal>(qMax(1, sizePx));

    for (int y = 0; y < sizePx; ++y) {
        auto *scan = reinterpret_cast<QRgb *>(img.scanLine(y));
        const qreal v = static_cast<qreal>(y) * invSize;
        for (int x = 0; x < sizePx; ++x) {
            const qreal u = static_cast<qreal>(x) * invSize;
            const qreal fine = hashSigned(static_cast<uint32_t>(x), static_cast<uint32_t>(y), seed);
            const qreal coarse = toroidalValueNoise(u, v, coarsePeriod, coarsePeriod, seed ^ 0x9E3779B9u);
            const qreal sample = fine * 0.58 + coarse * 0.42;
            const int g = neutralGray(sample, amplitude);
            scan[x] = qRgba(g, g, g, 255);
        }
    }
    QPixmap pm = QPixmap::fromImage(img);
    pm.setDevicePixelRatio(dpr);
    return pm;
}

QPixmap TextureEngine::generateBrushedMetal(int sizePx, qreal dpr, bool darkSurface)
{
    // Seamless periodic horizontal anisotropic streaks: wrapped X modulation + smooth harmonic sheen.
    QImage img(sizePx, sizePx, QImage::Format_ARGB32_Premultiplied);
    const uint32_t seed = darkSurface ? 0x71C2A9u : 0x18F4D2u;
    const uint32_t streakPeriodX = static_cast<uint32_t>(qMax(4, sizePx / 16));
    const uint32_t bandCyclesY = static_cast<uint32_t>(qMax(2, sizePx / 32));
    const qreal amplitude = darkSurface ? 30.0 : 26.0;
    const qreal invSize = 1.0 / static_cast<qreal>(qMax(1, sizePx));

    for (int y = 0; y < sizePx; ++y) {
        auto *scan = reinterpret_cast<QRgb *>(img.scanLine(y));
        const qreal v = static_cast<qreal>(y) * invSize;
        const qreal rowBase = hashSigned(0u, static_cast<uint32_t>(y), seed);
        const qreal rowBand = std::sin(2.0 * M_PI * static_cast<qreal>(bandCyclesY) * v);
        for (int x = 0; x < sizePx; ++x) {
            const qreal u = static_cast<qreal>(x) * invSize;
            const qreal microStreak = toroidalValueNoise(u, v, streakPeriodX, static_cast<uint32_t>(qMax(8, sizePx)), seed + 17u);
            const qreal sample = 0.56 * rowBase + 0.30 * microStreak + 0.14 * rowBand;
            const int g = neutralGray(sample, amplitude);
            scan[x] = qRgba(g, g, g, 255);
        }
    }
    QPixmap pm = QPixmap::fromImage(img);
    pm.setDevicePixelRatio(dpr);
    return pm;
}

QPixmap TextureEngine::generateLinenWeave(int sizePx, qreal dpr, bool darkSurface)
{
    // Organic warp/weft with even integer cell count so sine cycles wrap with zero seam.
    QImage img(sizePx, sizePx, QImage::Format_ARGB32_Premultiplied);
    const qreal desiredPitch = qMax(4.0, 6.0 * dpr);
    int cells = qMax(4, qRound(static_cast<qreal>(sizePx) / desiredPitch));
    if ((cells & 1) != 0) {
        ++cells; // Ensure even number of alternating warp/weft crossings across tile seam
    }
    const qreal pitch = static_cast<qreal>(sizePx) / static_cast<qreal>(cells);
    const uint32_t seed = darkSurface ? 0x44A1B2u : 0x82E3C4u;
    const qreal amplitude = darkSurface ? 28.0 : 24.0;

    for (int y = 0; y < sizePx; ++y) {
        auto *scan = reinterpret_cast<QRgb *>(img.scanLine(y));
        const int cy = static_cast<int>(std::floor(static_cast<qreal>(y) / pitch)) % cells;
        const qreal wy = std::sin(2.0 * M_PI * static_cast<qreal>(y) / pitch);
        for (int x = 0; x < sizePx; ++x) {
            const int cx = static_cast<int>(std::floor(static_cast<qreal>(x) / pitch)) % cells;
            const qreal wx = std::sin(2.0 * M_PI * static_cast<qreal>(x) / pitch);
            const bool warpOver = (((cx + cy) & 1) == 0);
            const qreal weave = warpOver ? (0.14 + 0.50 * wx + 0.16 * wy)
                                         : (-0.14 + 0.50 * wy + 0.16 * wx);
            const qreal fiber = hashSigned(static_cast<uint32_t>(x), static_cast<uint32_t>(y), seed) * 0.22;
            const int g = neutralGray(weave + fiber, amplitude);
            scan[x] = qRgba(g, g, g, 255);
        }
    }
    QPixmap pm = QPixmap::fromImage(img);
    pm.setDevicePixelRatio(dpr);
    return pm;
}

QPixmap TextureEngine::generateMicroDot(int sizePx, qreal dpr, bool darkSurface)
{
    // Uniform integer-grid precision dot matrix with calm HIG-calibrated alpha.
    QPixmap pm(sizePx, sizePx);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    const qreal logical = static_cast<qreal>(sizePx) / dpr;
    const int count = qMax(4, qRound(logical / 8.0));
    const qreal step = logical / static_cast<qreal>(count);
    const QColor dotColor = darkSurface ? QColor(255, 255, 255, 115) : QColor(0, 0, 0, 90);
    p.setPen(Qt::NoPen);
    p.setBrush(dotColor);

    for (int row = 0; row < count; ++row) {
        const qreal y = (static_cast<qreal>(row) + 0.5) * step;
        for (int col = 0; col < count; ++col) {
            const qreal x = (static_cast<qreal>(col) + 0.5) * step;
            p.drawEllipse(QPointF(x, y), 0.85, 0.85);
        }
    }
    p.end();
    return pm;
}

QPixmap TextureEngine::generateFrostedGlass(int sizePx, qreal dpr, bool darkSurface)
{
    // Liquid Glass / Acrylic frosted micro-noise: NO vertical gradient baked into the tile
    // (the optical top-down sheen is painted once per widget surface in paintSurfaceTexture).
    QImage img(sizePx, sizePx, QImage::Format_ARGB32_Premultiplied);
    const uint32_t seed = darkSurface ? 0xC0FFEEu : 0xBEEF42u;
    const uint32_t midPeriod = static_cast<uint32_t>(qMax(8, sizePx / 4));
    const qreal amplitude = darkSurface ? 26.0 : 22.0;
    const qreal invSize = 1.0 / static_cast<qreal>(qMax(1, sizePx));

    for (int y = 0; y < sizePx; ++y) {
        auto *scan = reinterpret_cast<QRgb *>(img.scanLine(y));
        const qreal v = static_cast<qreal>(y) * invSize;
        for (int x = 0; x < sizePx; ++x) {
            const qreal u = static_cast<qreal>(x) * invSize;
            const qreal fine = hashSigned(static_cast<uint32_t>(x), static_cast<uint32_t>(y), seed);
            const qreal frost = toroidalValueNoise(u, v, midPeriod, midPeriod, seed ^ 0x13579Bu);
            const qreal sample = fine * 0.62 + frost * 0.38;
            const int g = neutralGray(sample, amplitude);
            scan[x] = qRgba(g, g, g, 255);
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
    const uint32_t palRgb = (profile.type == TextureType::CustomImage && palette)
                                ? static_cast<uint32_t>(palette->color(QPalette::Active, QPalette::Highlight).rgb())
                                : 0u;
    const size_t pathHash = (profile.type == TextureType::CustomImage)
                                ? qHash(profile.customImagePath)
                                : 0u;

    const TileCacheKey cacheKey{
        static_cast<int>(profile.type),
        scaleBucket,
        dprBucket,
        darkSurface,
        palRgb,
        pathHash
    };

    const auto fastIt = m_tileCache.constFind(cacheKey);
    if (fastIt != m_tileCache.constEnd()) {
        return fastIt.value();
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
        if (m_tileCache.size() >= 24) {
            m_tileCache.clear();
        }
        m_tileCache.insert(cacheKey, generated);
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
    if (!painter || rect.width() < 8.0 || rect.height() < 8.0 || m_highContrast) {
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

    // Calibrate effective opacity by surface deference and Light/Dark perceptual contrast.
    const qreal deference = surfaceDeferenceFactor(surfaceFlag);
    const qreal luminanceBalance = darkSurface ? 1.0 : 0.82;
    const qreal effectiveOpacity = qBound(0.0, profile.opacity * opacityMultiplier * deference * luminanceBalance, 1.0);
    if (effectiveOpacity <= 0.001) {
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
    painter->setOpacity(effectiveOpacity);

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

    // Single non-tiled optical light sheen for FrostedGlass on elevated transient surfaces
    // (Single-pass optical sheen — eliminates tiled horizontal stripe seams).
    if (profile.type == TextureType::FrostedGlass
        && (surfaceFlag == SurfaceMenus || surfaceFlag == SurfaceToolbars)
        && rect.height() >= 16.0) {
        painter->setCompositionMode(QPainter::CompositionMode_SourceOver);
        painter->setOpacity(1.0);
        QLinearGradient sheen(rect.topLeft(), rect.bottomLeft());
        const int topAlpha = darkSurface ? 18 : 26;
        sheen.setColorAt(0.0, QColor(255, 255, 255, topAlpha));
        sheen.setColorAt(0.42, QColor(255, 255, 255, 0));
        sheen.setColorAt(1.0, QColor(0, 0, 0, darkSurface ? 16 : 8));
        painter->fillRect(rect, sheen);
    }

    painter->restore();
}

} // namespace Kute
