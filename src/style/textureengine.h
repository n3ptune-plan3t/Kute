#pragma once

#include "kuteconfig.h"

#include <QBrush>
#include <QHash>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPixmap>
#include <QRectF>

class QWidget;

namespace Kute {

class TextureEngine {
public:
    TextureEngine() = default;

    void setSettings(const TextureSettings &settings);
    const TextureSettings &settings() const { return m_settings; }

    // Apple/Fluent HIG accessibility rule: flatten procedural textures when High Contrast is active.
    void setHighContrast(bool enabled);
    bool highContrast() const { return m_highContrast; }

    // Fast early-out check so callers can skip QPainterPath clipping and allocations
    // when a surface will paint flat without texture.
    bool isSurfaceTextured(TextureSurfaceFlag surfaceFlag) const;

    bool isGradientActive() const;

    // Lightweight HIG-calibrated gradient fill brush (3-stop anchored at baseColor midpoint,
    // zero pixmap overhead, preserves hue/contrast, attenuates chrome via strengthScale).
    QBrush makeGradientBrush(const QRectF &rect,
                             const QColor &baseColor,
                             bool sunken = false,
                             qreal strengthScale = 1.0) const;

    // Opt-in zero-idle-cost Winter Frost decorative overlay (snow-cap ridge + delicate edge ice crystals).
    // Automatically no-ops when seasonalEffect == None or highContrast == true.
    void paintWinterFrostOverlay(QPainter *painter,
                                 const QRectF &rect,
                                 const QPainterPath &clipPath,
                                 bool darkSurface,
                                 bool drawSnowCap = true,
                                 bool drawCornerFrost = true,
                                 bool drawSnowFlecks = false,
                                 bool subtleContent = true) const;

    // Paints per-surface configured texture inside clipPath (or rect) with optional
    // window-anchored seamless tiling, deference attenuation, and palette-aware SVG colorization.
    void paintSurfaceTexture(QPainter *painter,
                             const QRectF &rect,
                             TextureSurfaceFlag surfaceFlag,
                             const QColor &baseColor,
                             const QPainterPath &clipPath = QPainterPath(),
                             qreal opacityMultiplier = 1.0,
                             const QWidget *widget = nullptr,
                             const QPalette *palette = nullptr) const;

    // Generates or fetches cached texture tile for a specific profile
    QPixmap textureTileForProfile(const TextureProfile &profile,
                                  qreal dpr,
                                  bool darkSurface,
                                  const QPalette *palette = nullptr) const;

    // Convenience overload using the global profile
    QPixmap textureTile(qreal dpr, bool darkSurface) const;

    // Fractional-DPI snapped hairline width (stays crisp at 1.25x / 1.5x Wayland scaling)
    static qreal snappedHairlineWidth(const QPainter *painter, qreal logicalWidth = 1.0);
    static QRectF snappedRect(const QRectF &rect, const QPainter *painter);

    static void clearCache();

private:
    static QPainter::CompositionMode toCompositionMode(TextureBlend blend);
    static qreal surfaceDeferenceFactor(TextureSurfaceFlag surfaceFlag);
    static QPixmap generatePaperGrain(int sizePx, qreal dpr, bool darkSurface);
    static QPixmap generateBrushedMetal(int sizePx, qreal dpr, bool darkSurface);
    static QPixmap generateLinenWeave(int sizePx, qreal dpr, bool darkSurface);
    static QPixmap generateMicroDot(int sizePx, qreal dpr, bool darkSurface);
    static QPixmap generateFrostedGlass(int sizePx, qreal dpr, bool darkSurface);
    static QByteArray injectSvgPaletteCss(const QByteArray &svgBytes, const QPalette &pal);
    static QPixmap loadCustomTexture(const TextureProfile &profile, qreal dpr, const QPalette *palette);

    struct TileCacheKey {
        int type = 0;
        int scaleBucket = 100;
        int dprBucket = 100;
        bool darkSurface = false;
        uint32_t palHighlightRgb = 0;
        size_t customPathHash = 0;

        bool operator==(const TileCacheKey &o) const noexcept
        {
            return type == o.type
                   && scaleBucket == o.scaleBucket
                   && dprBucket == o.dprBucket
                   && darkSurface == o.darkSurface
                   && palHighlightRgb == o.palHighlightRgb
                   && customPathHash == o.customPathHash;
        }
    };

    friend inline size_t qHash(const TileCacheKey &k, size_t seed) noexcept
    {
        return ::qHashMulti(seed, k.type, k.scaleBucket, k.dprBucket,
                            k.darkSurface, k.palHighlightRgb, k.customPathHash);
    }

    struct FrostCacheKey {
        int kind = 0;            // 0 = corner sprite, 1 = snow cap strip
        int sizeBucket = 0;      // height bucket (corner) or width bucket (snow cap)
        int dprBucket = 100;
        int intensityBucket = 7; // 2..12 (0.2..1.2 in 0.1 steps)
        bool darkSurface = false;
        bool rightSide = false;
        bool subtle = true;

        bool operator==(const FrostCacheKey &o) const noexcept
        {
            return kind == o.kind
                   && sizeBucket == o.sizeBucket
                   && dprBucket == o.dprBucket
                   && intensityBucket == o.intensityBucket
                   && darkSurface == o.darkSurface
                   && rightSide == o.rightSide
                   && subtle == o.subtle;
        }
    };

    friend inline size_t qHash(const FrostCacheKey &k, size_t seed) noexcept
    {
        return ::qHashMulti(seed, k.kind, k.sizeBucket, k.dprBucket, k.intensityBucket,
                            k.darkSurface, k.rightSide, k.subtle);
    }

    QPixmap cachedFrostCorner(int heightBucket, qreal dpr, int intensityBucket, bool darkSurface, bool rightSide, bool subtle) const;
    QPixmap cachedSnowCap(int widthBucket, qreal dpr, int intensityBucket, bool darkSurface, bool subtle) const;

    TextureSettings m_settings;
    bool m_highContrast = false;
    mutable QHash<TileCacheKey, QPixmap> m_tileCache;
    mutable QHash<FrostCacheKey, QPixmap> m_frostCache;
};

} // namespace Kute
