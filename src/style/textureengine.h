#pragma once

#include "kuteconfig.h"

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

    // Paints per-surface configured texture inside clipPath (or rect) with optional
    // window-anchored seamless tiling and palette-aware SVG colorization.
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
    static QPixmap generatePaperGrain(int sizePx, qreal dpr, bool darkSurface);
    static QPixmap generateBrushedMetal(int sizePx, qreal dpr, bool darkSurface);
    static QPixmap generateLinenWeave(int sizePx, qreal dpr, bool darkSurface);
    static QPixmap generateMicroDot(int sizePx, qreal dpr, bool darkSurface);
    static QPixmap generateFrostedGlass(int sizePx, qreal dpr, bool darkSurface);
    static QByteArray injectSvgPaletteCss(const QByteArray &svgBytes, const QPalette &pal);
    static QPixmap loadCustomTexture(const TextureProfile &profile, qreal dpr, const QPalette *palette);

    TextureSettings m_settings;
};

} // namespace Kute
