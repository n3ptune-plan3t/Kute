#pragma once

#include "kdecolorscheme.h"
#include "kuteanimator.h"
#include "kuteconfig.h"
#include "textureengine.h"

#include <QProxyStyle>

namespace Kute {

class KuteStyle : public QProxyStyle, public StyleInstance {
    Q_OBJECT

public:
    explicit KuteStyle();
    ~KuteStyle() override;

    void reloadSettings() override;
    void setTextureSettings(const TextureSettings &settings);
    const TextureSettings &textureSettings() const { return m_texture.settings(); }
    void setDisplayDensity(DisplayDensity density);
    DisplayDensity displayDensity() const { return m_displayDensity; }
    void setTabBarStyle(TabBarStyle style);
    TabBarStyle tabBarStyle() const { return m_tabBarStyle; }
    void setPreventUnfocusedWheelScroll(bool enabled);
    bool preventUnfocusedWheelScroll() const { return m_preventUnfocusedWheelScroll; }

    void polish(QWidget *widget) override;
    void unpolish(QWidget *widget) override;
    void polish(QPalette &palette) override;

    void drawPrimitive(PrimitiveElement element,
                       const QStyleOption *option,
                       QPainter *painter,
                       const QWidget *widget = nullptr) const override;

    void drawControl(ControlElement element,
                     const QStyleOption *option,
                     QPainter *painter,
                     const QWidget *widget = nullptr) const override;

    void drawComplexControl(ComplexControl control,
                            const QStyleOptionComplex *option,
                            QPainter *painter,
                            const QWidget *widget = nullptr) const override;

    int pixelMetric(PixelMetric metric,
                    const QStyleOption *option = nullptr,
                    const QWidget *widget = nullptr) const override;

    int layoutSpacing(QSizePolicy::ControlType control1,
                      QSizePolicy::ControlType control2,
                      Qt::Orientation orientation,
                      const QStyleOption *option = nullptr,
                      const QWidget *widget = nullptr) const override;

    int styleHint(StyleHint hint,
                  const QStyleOption *option = nullptr,
                  const QWidget *widget = nullptr,
                  QStyleHintReturn *returnData = nullptr) const override;

    QSize sizeFromContents(ContentsType type,
                           const QStyleOption *option,
                           const QSize &size,
                           const QWidget *widget = nullptr) const override;

    QRect subElementRect(SubElement element,
                         const QStyleOption *option,
                         const QWidget *widget = nullptr) const override;

    QPixmap generatedIconPixmap(QIcon::Mode iconMode,
                                const QPixmap &pixmap,
                                const QStyleOption *opt) const override;

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    QColor accentColor(const QPalette &pal) const;
    QColor borderColor(const QPalette &pal, qreal focusAmt, qreal hoverAmt, bool enabled) const;
    QColor tintedSurfaceColor(const QColor &base, const QPalette &pal, qreal scale = 1.0) const;
    void paintSpecularSheen(QPainter *painter, const QRectF &rect, const QPainterPath &clip, bool sunken) const;
    void paintTopInnerHighlight(QPainter *painter, const QRectF &rect, const QPainterPath &clip, bool isDark) const;
    void paintWellInnerShadow(QPainter *painter, const QRectF &rect, const QPainterPath &clip, bool isDark, qreal depthScale = 1.0) const;
    void paintPointerGlow(QPainter *painter, const QRectF &rect, const QPainterPath &clip, const QWidget *widget, const QPalette &pal, qreal hoverAmt, bool isDark) const;
    void paintPointerBorderGlow(QPainter *painter, const QRectF &rect, const QPainterPath &path, const QWidget *widget, const QPalette &pal, qreal hoverAmt, bool isDark, qreal strokeW) const;
    void paintAreaAwarePressShade(QPainter *painter, const QRectF &rect, const QPainterPath &clip, const QPointF &normAnchor, qreal pressAmt, bool isDark) const;
    void paintFocusHalo(QPainter *painter, const QPainterPath &path, const QPalette &pal, qreal focusAmt, qreal penW) const;
    void drawArrowGlyph(QPainter *painter, const QRectF &rect, PrimitiveElement dir, const QColor &color) const;
    void syncWindowBlurHints(QWidget *widget) const;

    TextureEngine m_texture;
    KdeDecorationColors m_decorations;
    mutable KuteAnimator m_animator;
    bool m_singleClick = false;
    bool m_reducedMotion = false;
    bool m_preventUnfocusedWheelScroll = true;
    DisplayDensity m_displayDensity = DisplayDensity::Comfortable;
    TabBarStyle m_tabBarStyle = TabBarStyle::Underline;
};

class KuteProxyStyle : public QProxyStyle, public StyleInstance {
    Q_OBJECT

public:
    explicit KuteProxyStyle();
    ~KuteProxyStyle() override;

    void reloadSettings() override;

private:
    QString m_activeStyleName;
};

} // namespace Kute
