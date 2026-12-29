#include "kutestyle.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QDial>
#include <QDockWidget>
#include <QEvent>
#include <QHoverEvent>
#include <QMouseEvent>
#include <QFrame>
#include <QGroupBox>
#include <QLineEdit>
#include <QLinearGradient>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QPainterPath>
#include <QPixmapCache>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollBar>
#include <QSlider>
#include <QSpinBox>
#include <QStyleFactory>
#include <QStyleOption>
#include <QTabBar>
#include <QToolBar>
#include <QToolButton>
#include <QTreeView>
#include <QWidget>
#include <QWindow>
#include <cmath>

namespace Kute {

namespace {

inline QFont swissTypoFont(const QFont &base, qreal scale, QFont::Weight weight, qreal letterSpacingPct = 100.0)
{
    QFont f = base;
    if (f.pointSizeF() > 0.0) {
        f.setPointSizeF(qBound(9.5, f.pointSizeF() * scale, 26.0));
    } else if (f.pixelSize() > 0) {
        f.setPixelSize(qBound(12, qRound(f.pixelSize() * scale), 34));
    } else {
        f.setPointSizeF(qBound(10.0, 10.5 * scale, 26.0));
    }
    f.setWeight(weight);
    if (!qFuzzyCompare(letterSpacingPct, 100.0)) {
        f.setLetterSpacing(QFont::PercentageSpacing, letterSpacingPct);
    }
    return f;
}

inline QColor mix(const QColor &a, const QColor &b, qreal t)
{
    const qreal c = qBound(0.0, t, 1.0);
    return QColor::fromRgbF(
        a.redF() * (1.0 - c) + b.redF() * c,
        a.greenF() * (1.0 - c) + b.greenF() * c,
        a.blueF() * (1.0 - c) + b.blueF() * c,
        a.alphaF() * (1.0 - c) + b.alphaF() * c
    );
}

inline qreal scaledRadius(qreal radius, qreal delta)
{
    if (radius <= 0.0) {
        return 0.0;
    }
    return qMax(0.0, radius - delta);
}

// HIG v1.2 concentric corner math: radius.inner = max(2 px, radius.outer - padding)
inline qreal concentricRadius(qreal outerRadius, qreal padding)
{
    if (outerRadius <= 0.0) {
        return 0.0;
    }
    return qMax(2.0, outerRadius - padding);
}

inline QPainterPath roundedRectPath(const QRectF &r, qreal radius)
{
    QPainterPath path;
    const qreal clamped = (radius <= 0.0) ? 0.0 : qMin(radius, qMin(r.width(), r.height()) * 0.5);
    if (clamped <= 0.0) {
        path.addRect(r);
    } else {
        path.addRoundedRect(r, clamped, clamped);
    }
    return path;
}

inline bool hasCustomStyleSheet(const QWidget *widget)
{
    for (const QWidget *w = widget; w; w = w->parentWidget()) {
        if (!w->styleSheet().isEmpty()) {
            return true;
        }
        if (w->isWindow()) {
            break;
        }
    }
    return false;
}

} // namespace

KuteStyle::KuteStyle()
    : QProxyStyle(QStyleFactory::create(QStringLiteral("Fusion")))
{
    setObjectName(QStringLiteral("Kute"));
    Config::registerStyleInstance(this);
    reloadSettings();
}

KuteStyle::~KuteStyle()
{
    Config::unregisterStyleInstance(this);
}

void KuteStyle::reloadSettings()
{
    const QString appName = QCoreApplication::instance() ? QCoreApplication::applicationName() : QString();
    const ThemeSettings s = Config::loadForApplication(appName);
    m_texture.setSettings(s.texture);
    m_texture.setHighContrast(s.highContrast);

    if (s.customPalette && !s.colorSchemePath.isEmpty()) {
        KdeColorScheme::loadPalette(s.colorSchemePath, &m_decorations);
    } else {
        KdeColorScheme::loadFromKdeGlobals(&m_decorations);
    }

    m_singleClick = KdeColorScheme::kdeSingleClick();
    m_reducedMotion = s.reducedMotion || qFuzzyIsNull(m_decorations.animationDurationFactor);
    m_preventUnfocusedWheelScroll = s.preventUnfocusedWheelScroll;
    m_displayDensity = s.displayDensity;
    m_tabBarStyle = s.tabBarStyle;

    const bool allowAnim = s.texture.enableAnimations && !m_reducedMotion;
    m_animator.setEnabled(allowAnim);
    m_animator.setDurationMs(qRound(s.texture.animationDurationMs * m_decorations.animationDurationFactor));
    TextureEngine::clearCache();
    QPixmapCache::clear();
}

void KuteStyle::setTextureSettings(const TextureSettings &settings)
{
    m_texture.setSettings(settings);
    m_animator.setEnabled(settings.enableAnimations && !m_reducedMotion);
    m_animator.setDurationMs(settings.animationDurationMs);
}

void KuteStyle::setDisplayDensity(DisplayDensity density)
{
    m_displayDensity = density;
}

void KuteStyle::setTabBarStyle(TabBarStyle style)
{
    m_tabBarStyle = style;
}

void KuteStyle::setPreventUnfocusedWheelScroll(bool enabled)
{
    m_preventUnfocusedWheelScroll = enabled;
}

QColor KuteStyle::accentColor(const QPalette &pal) const
{
    if (m_decorations.focus.isValid()) {
        return m_decorations.focus;
    }
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    const QColor acc = pal.color(QPalette::Accent);
    if (acc.isValid()) {
        return acc;
    }
#endif
    return pal.color(QPalette::Highlight);
}

QColor KuteStyle::borderColor(const QPalette &pal, qreal focusAmt, qreal hoverAmt, bool enabled) const
{
    if (!enabled) {
        return mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), 0.13);
    }
    const bool dark = pal.color(QPalette::Window).lightnessF() < 0.5;
    const qreal baseContrast = qBound(0.08, m_decorations.frameContrast * m_texture.settings().borderContrast, 0.45);
    QColor base = mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), dark ? baseContrast * 0.85 : baseContrast * 0.95);

    if (hoverAmt > 0.001) {
        const QColor hovCol = m_decorations.hover.isValid() ? m_decorations.hover : accentColor(pal).lighter(112);
        base = mix(base, hovCol, hoverAmt * 0.72);
    }
    if (focusAmt > 0.001) {
        base = mix(base, accentColor(pal), focusAmt);
    }
    return base;
}

QColor KuteStyle::tintedSurfaceColor(const QColor &base, const QPalette &pal, qreal scale) const
{
    const qreal strength = qBound(0.0, m_texture.settings().surfaceTintStrength * scale, 0.12);
    if (m_texture.highContrast() || strength <= 0.001) {
        return base;
    }
    return mix(base, accentColor(pal), strength);
}

void KuteStyle::paintWellInnerShadow(QPainter *painter,
                                     const QRectF &rect,
                                     const QPainterPath &clip,
                                     bool isDark,
                                     qreal depthScale) const
{
    if (!painter || m_texture.highContrast() || !m_texture.settings().wellInnerShadows
        || rect.height() < 6.0 || rect.width() < 8.0) {
        return;
    }
    painter->save();
    if (!clip.isEmpty()) {
        painter->setClipPath(clip, Qt::IntersectClip);
    } else {
        painter->setClipRect(rect, Qt::IntersectClip);
    }
    const qreal shadowH = qMin(4.0, rect.height() * 0.45);
    QLinearGradient topSh(rect.topLeft(), QPointF(rect.left(), rect.top() + shadowH));
    const qreal topAlpha = qBound(0.0, (isDark ? 0.22 : 0.075) * depthScale, 0.35);
    topSh.setColorAt(0.0, QColor(0, 0, 0, qRound(255.0 * topAlpha)));
    topSh.setColorAt(1.0, Qt::transparent);
    painter->fillRect(QRectF(rect.left(), rect.top(), rect.width(), shadowH), topSh);

    // Subtle bottom catchlight separating the sunken well edge from the surrounding base canvas
    const qreal catchAlpha = qBound(0.0, (isDark ? 0.06 : 0.50) * depthScale, 0.65);
    painter->setPen(QPen(QColor(255, 255, 255, qRound(255.0 * catchAlpha)),
                         TextureEngine::snappedHairlineWidth(painter, 1.0)));
    painter->drawLine(QPointF(rect.left() + 3.0, rect.bottom() - 0.5),
                      QPointF(rect.right() - 3.0, rect.bottom() - 0.5));
    painter->restore();
}

void KuteStyle::paintPointerGlow(QPainter *painter,
                                 const QRectF &rect,
                                 const QPainterPath &clip,
                                 const QWidget *widget,
                                 const QPalette &pal,
                                 qreal hoverAmt,
                                 bool isDark) const
{
    if (!painter || m_texture.highContrast() || m_reducedMotion
        || !m_texture.settings().pointerGlow || hoverAmt <= 0.02
        || rect.width() < 12.0 || rect.height() < 12.0) {
        return;
    }
    const auto pOpt = m_animator.pointerPos(widget);
    const QPointF center = pOpt.has_value()
                               ? QPointF(qBound(rect.left(), pOpt->x(), rect.right()),
                                         qBound(rect.top(), pOpt->y(), rect.bottom()))
                               : QPointF(rect.center().x(), rect.top() + rect.height() * 0.35);
    const qreal rad = qBound(24.0, qMax(rect.width(), rect.height()) * 0.62, 160.0);

    QColor glowCol = isDark ? mix(QColor(255, 255, 255), accentColor(pal), 0.32)
                            : mix(accentColor(pal), QColor(255, 255, 255), 0.35);
    const qreal peakAlpha = (isDark ? 0.19 : 0.22) * qBound(0.0, hoverAmt, 1.0);
    QRadialGradient rg(center, rad);
    rg.setColorAt(0.0, QColor(glowCol.red(), glowCol.green(), glowCol.blue(), qRound(255.0 * peakAlpha)));
    rg.setColorAt(0.55, QColor(glowCol.red(), glowCol.green(), glowCol.blue(), qRound(255.0 * peakAlpha * 0.30)));
    rg.setColorAt(1.0, Qt::transparent);

    painter->save();
    if (!clip.isEmpty()) {
        painter->setClipPath(clip, Qt::IntersectClip);
    } else {
        painter->setClipRect(rect, Qt::IntersectClip);
    }
    painter->fillRect(rect, rg);
    painter->restore();
}

void KuteStyle::paintPointerBorderGlow(QPainter *painter,
                                       const QRectF &rect,
                                       const QPainterPath &path,
                                       const QWidget *widget,
                                       const QPalette &pal,
                                       qreal hoverAmt,
                                       bool isDark,
                                       qreal strokeW) const
{
    if (!painter || m_texture.highContrast() || m_reducedMotion
        || !m_texture.settings().pointerGlow || hoverAmt <= 0.02
        || rect.width() < 12.0 || rect.height() < 12.0) {
        return;
    }
    const auto pOpt = m_animator.pointerPos(widget);
    if (!pOpt.has_value()) {
        return;
    }
    const QPointF center(qBound(rect.left() - 24.0, pOpt->x(), rect.right() + 24.0),
                         qBound(rect.top() - 24.0, pOpt->y(), rect.bottom() + 24.0));
    const qreal rad = qBound(38.0, qMax(rect.width(), rect.height()) * 0.68, 175.0);
    const QColor edgeCol = isDark ? mix(QColor(255, 255, 255), accentColor(pal), 0.42)
                                  : accentColor(pal);
    const qreal peak = (isDark ? 0.90 : 0.85) * qBound(0.0, hoverAmt, 1.0);

    QRadialGradient rg(center, rad);
    rg.setColorAt(0.0, QColor(edgeCol.red(), edgeCol.green(), edgeCol.blue(), qRound(255.0 * peak)));
    rg.setColorAt(0.45, QColor(edgeCol.red(), edgeCol.green(), edgeCol.blue(), qRound(255.0 * peak * 0.42)));
    rg.setColorAt(1.0, Qt::transparent);

    painter->save();
    painter->setPen(QPen(QBrush(rg), strokeW));
    painter->setBrush(Qt::NoBrush);
    if (!path.isEmpty()) {
        painter->drawPath(path);
    } else {
        painter->drawRect(rect);
    }
    painter->restore();
}

void KuteStyle::paintAreaAwarePressShade(QPainter *painter,
                                         const QRectF &rect,
                                         const QPainterPath &clip,
                                         const QPointF &normAnchor,
                                         qreal pressAmt,
                                         bool isDark) const
{
    if (!painter || m_reducedMotion || pressAmt <= 0.02 || rect.width() < 12.0 || rect.height() < 12.0) {
        return;
    }
    const qreal p = qBound(0.0, pressAmt, 1.0);
    const qreal nx = qBound(-1.0, normAnchor.x(), 1.0);
    const qreal ny = qBound(-1.0, normAnchor.y(), 1.0);
    const qreal radial = std::hypot(nx, ny);

    painter->save();
    if (!clip.isEmpty()) {
        painter->setClipPath(clip, Qt::IntersectClip);
    } else {
        painter->setClipRect(rect, Qt::IntersectClip);
    }
    if (radial < 0.35) {
        // Center press: subtle uniform inward depth vignette
        QRadialGradient rg(rect.center(), qMax(rect.width(), rect.height()) * 0.72);
        rg.setColorAt(0.0, QColor(0, 0, 0, qRound(255.0 * (isDark ? 0.16 : 0.12) * p)));
        rg.setColorAt(1.0, Qt::transparent);
        painter->fillRect(rect, rg);
    } else {
        // Edge/corner press: darker on the pressed side, faint catch-light on the raised opposite edge
        const QPointF c = rect.center();
        const QPointF pressedPt(c.x() + nx * rect.width() * 0.5, c.y() + ny * rect.height() * 0.5);
        const QPointF raisedPt(c.x() - nx * rect.width() * 0.5, c.y() - ny * rect.height() * 0.5);
        QLinearGradient lg(pressedPt, raisedPt);
        lg.setColorAt(0.0, QColor(0, 0, 0, qRound(255.0 * (isDark ? 0.24 : 0.18) * p)));
        lg.setColorAt(0.55, Qt::transparent);
        lg.setColorAt(1.0, QColor(255, 255, 255, qRound(255.0 * (isDark ? 0.14 : 0.18) * p)));
        painter->fillRect(rect, lg);
    }
    painter->restore();
}

void KuteStyle::paintSpecularSheen(QPainter *painter, const QRectF &rect, const QPainterPath &clip, bool sunken) const
{
    // HIG single-light-pass rule: avoid double-stacking a second linear sheen on top of an
    // active gradient fill (which doubles the luminance ramp and creates glossy bevel artifacts).
    if (m_texture.isGradientActive()) {
        return;
    }
    const qreal sheen = m_texture.settings().sheenStrength;
    if (sheen <= 0.001 || rect.height() < 4.0) {
        return;
    }
    painter->save();
    painter->setClipPath(clip, Qt::IntersectClip);
    QLinearGradient g(rect.topLeft(), rect.bottomLeft());
    if (sunken) {
        g.setColorAt(0.0, QColor(0, 0, 0, qRound(sheen * 255.0 * 1.25)));
        g.setColorAt(0.45, QColor(0, 0, 0, 0));
        g.setColorAt(1.0, QColor(255, 255, 255, qRound(sheen * 255.0 * 0.35)));
    } else {
        g.setColorAt(0.0, QColor(255, 255, 255, qRound(sheen * 255.0 * 1.1)));
        g.setColorAt(0.5, QColor(255, 255, 255, 0));
        g.setColorAt(1.0, QColor(0, 0, 0, qRound(sheen * 255.0 * 0.70)));
    }
    painter->fillRect(rect, g);
    painter->restore();
}

void KuteStyle::paintTopInnerHighlight(QPainter *painter, const QRectF &rect, const QPainterPath &clip, bool isDark) const
{
    // Kute HIG sculpted control recipe: gentle 1px inner top-edge highlight
    if (!isDark || rect.height() < 12.0 || rect.width() < 12.0) {
        return;
    }
    painter->save();
    painter->setClipPath(clip, Qt::IntersectClip);
    const qreal y = rect.top() + 1.0;
    painter->setPen(QPen(QColor(255, 255, 255, 22), TextureEngine::snappedHairlineWidth(painter, 1.0)));
    painter->drawLine(QPointF(rect.left() + 2.0, y), QPointF(rect.right() - 2.0, y));
    painter->restore();
}

void KuteStyle::paintFocusHalo(QPainter *painter, const QPainterPath &path, const QPalette &pal, qreal focusAmt, qreal penW) const
{
    if (focusAmt <= 0.15) {
        return;
    }
    QColor halo = accentColor(pal);
    halo.setAlpha(qRound(64.0 * focusAmt));
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(QPen(halo, penW * 3.0));
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(path);
    painter->restore();
}

void KuteStyle::drawArrowGlyph(QPainter *painter, const QRectF &rect, PrimitiveElement dir, const QColor &color) const
{
    const qreal s = qMin(rect.width(), rect.height()) * 0.34;
    const QPointF c = rect.center();
    QPolygonF poly;
    switch (dir) {
    case PE_IndicatorArrowUp:
    case PE_IndicatorSpinUp:
        poly << QPointF(c.x(), c.y() - s * 0.65)
             << QPointF(c.x() + s, c.y() + s * 0.55)
             << QPointF(c.x() - s, c.y() + s * 0.55);
        break;
    case PE_IndicatorArrowDown:
    case PE_IndicatorSpinDown:
        poly << QPointF(c.x() - s, c.y() - s * 0.55)
             << QPointF(c.x() + s, c.y() - s * 0.55)
             << QPointF(c.x(), c.y() + s * 0.65);
        break;
    case PE_IndicatorArrowLeft:
        poly << QPointF(c.x() - s * 0.65, c.y())
             << QPointF(c.x() + s * 0.55, c.y() - s)
             << QPointF(c.x() + s * 0.55, c.y() + s);
        break;
    case PE_IndicatorArrowRight:
        poly << QPointF(c.x() + s * 0.65, c.y())
             << QPointF(c.x() - s * 0.55, c.y() - s)
             << QPointF(c.x() - s * 0.55, c.y() + s);
        break;
    default:
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->setBrush(color);
    painter->drawPolygon(poly);
    painter->restore();
}

void KuteStyle::polish(QWidget *widget)
{
    QProxyStyle::polish(widget);
    if (!widget) {
        return;
    }
    if (qobject_cast<QAbstractButton *>(widget)
        || qobject_cast<QComboBox *>(widget)
        || qobject_cast<QLineEdit *>(widget)
        || qobject_cast<QAbstractSpinBox *>(widget)
        || qobject_cast<QSlider *>(widget)
        || qobject_cast<QTabBar *>(widget)
        || qobject_cast<QScrollBar *>(widget)
        || qobject_cast<QDial *>(widget)) {
        widget->setAttribute(Qt::WA_Hover, true);
    }

    bool needFilter = false;
    if (m_preventUnfocusedWheelScroll
        && (qobject_cast<QComboBox *>(widget)
            || qobject_cast<QAbstractSpinBox *>(widget)
            || qobject_cast<QSlider *>(widget))) {
        needFilter = true;
    }
    if (!m_reducedMotion && !m_texture.highContrast()
        && (qobject_cast<QAbstractButton *>(widget)
            || qobject_cast<QComboBox *>(widget)
            || qobject_cast<QTabBar *>(widget))) {
        needFilter = true;
    }
    if (auto *view = qobject_cast<QAbstractItemView *>(widget)) {
        if (m_texture.settings().pointerGlow && !m_reducedMotion && !m_texture.highContrast()) {
            if (QWidget *vp = view->viewport()) {
                vp->setAttribute(Qt::WA_Hover, true);
                vp->installEventFilter(this);
            }
        }
    }
    if (needFilter) {
        widget->installEventFilter(this);
    }

    // Opt menus/tooltips/windows into translucent backdrop + Wayland ext-background-effect-v1 blur,
    // while safely skipping widgets that carry custom QStyleSheetStyle overrides
    if (hasCustomStyleSheet(widget)) {
        return;
    }

    bool wantBlur = false;
    int blurRadius = m_texture.settings().cornerRadius;
    if (m_texture.settings().blurBehindMenus && m_texture.settings().menuOpacity < 0.995) {
        if (qobject_cast<QMenu *>(widget) || widget->inherits("QTipLabel") || widget->inherits("QComboBoxPrivateContainer")) {
            widget->setAttribute(Qt::WA_TranslucentBackground, true);
            wantBlur = true;
        }
    } else if (m_texture.settings().blurBehindWindows && widget->isWindow()
               && !qobject_cast<QMenu *>(widget) && m_texture.settings().windowOpacity < 0.995) {
        wantBlur = true;
    }

    if (wantBlur) {
        widget->setProperty("ENABLE_BLUR_BEHIND_HINT", true);
        widget->setProperty("KUTE_BLUR_CORNER_RADIUS", blurRadius);
        widget->installEventFilter(this);
        syncWindowBlurHints(widget);
    }
}

void KuteStyle::unpolish(QWidget *widget)
{
    if (widget) {
        widget->removeEventFilter(this);
        if (auto *view = qobject_cast<QAbstractItemView *>(widget)) {
            if (QWidget *vp = view->viewport()) {
                vp->removeEventFilter(this);
            }
        }
        if (widget->property("ENABLE_BLUR_BEHIND_HINT").isValid()) {
            widget->setProperty("ENABLE_BLUR_BEHIND_HINT", false);
            if (QWindow *win = widget->windowHandle()) {
                win->setProperty("ENABLE_BLUR_BEHIND_HINT", false);
            }
        }
    }
    QProxyStyle::unpolish(widget);
}

void KuteStyle::syncWindowBlurHints(QWidget *widget) const
{
    if (!widget || !widget->isWindow()) {
        return;
    }
    if (QWindow *win = widget->windowHandle()) {
        const QVariant hint = widget->property("ENABLE_BLUR_BEHIND_HINT");
        if (hint.isValid()) {
            win->setProperty("ENABLE_BLUR_BEHIND_HINT", hint);
            win->setProperty("KUTE_BLUR_CORNER_RADIUS", widget->property("KUTE_BLUR_CORNER_RADIUS"));
        }
    }
}

bool KuteStyle::eventFilter(QObject *obj, QEvent *event)
{
    if (!event) {
        return false;
    }
    const QEvent::Type t = event->type();
    if (t == QEvent::HoverMove && m_texture.settings().pointerGlow && !m_reducedMotion && !m_texture.highContrast()) {
        if (auto *widget = qobject_cast<QWidget *>(obj)) {
            const auto *he = static_cast<QHoverEvent *>(event);
            QWidget *target = widget;
            if (auto *parentView = qobject_cast<QAbstractItemView *>(widget->parentWidget())) {
                if (parentView->viewport() == widget) {
                    target = parentView;
                }
            }
            if (m_animator.updatePointerPos(target, he->position())) {
                widget->update();
            }
        }
    } else if (t == QEvent::MouseButtonPress && !m_reducedMotion && !m_texture.highContrast()) {
        if (auto *widget = qobject_cast<QWidget *>(obj)) {
            if (qobject_cast<QAbstractButton *>(widget)
                || qobject_cast<QComboBox *>(widget)
                || qobject_cast<QTabBar *>(widget)) {
                const auto *me = static_cast<QMouseEvent *>(event);
                m_animator.recordPress(widget, me->position(), QSizeF(widget->size()));
                widget->update();
            }
        }
    } else if (t == QEvent::MouseButtonRelease && !m_reducedMotion && !m_texture.highContrast()) {
        if (auto *widget = qobject_cast<QWidget *>(obj)) {
            m_animator.recordRelease(widget);
            widget->update();
        }
    } else if (t == QEvent::HoverLeave) {
        if (auto *widget = qobject_cast<QWidget *>(obj)) {
            QWidget *target = widget;
            if (auto *parentView = qobject_cast<QAbstractItemView *>(widget->parentWidget())) {
                if (parentView->viewport() == widget) {
                    target = parentView;
                }
            }
            m_animator.clearPointerPos(target);
            m_animator.recordRelease(target);
        }
    } else if (t == QEvent::Wheel && m_preventUnfocusedWheelScroll) {
        if (auto *widget = qobject_cast<QWidget *>(obj)) {
            const bool isGuarded = qobject_cast<QComboBox *>(widget)
                                   || qobject_cast<QAbstractSpinBox *>(widget)
                                   || qobject_cast<QSlider *>(widget);
            if (isGuarded && !widget->hasFocus()) {
                event->ignore();
                return true;
            }
        }
    } else if (t == QEvent::Show || t == QEvent::WinIdChange || t == QEvent::Resize) {
        if (auto *widget = qobject_cast<QWidget *>(obj)) {
            syncWindowBlurHints(widget);
        }
    } else if (t == QEvent::Hide) {
        if (auto *widget = qobject_cast<QWidget *>(obj)) {
            if (qobject_cast<QMenu *>(widget) || widget->inherits("QTipLabel")) {
                if (QWindow *win = widget->windowHandle()) {
                    win->setProperty("ENABLE_BLUR_BEHIND_HINT", false);
                }
            }
        }
    }
    return QProxyStyle::eventFilter(obj, event);
}

void KuteStyle::polish(QPalette &palette)
{
    QProxyStyle::polish(palette);
}

void KuteStyle::drawPrimitive(PrimitiveElement element,
                              const QStyleOption *option,
                              QPainter *painter,
                              const QWidget *widget) const
{
    if (!option || !painter) {
        return;
    }

    const QPalette &pal = option->palette;
    const bool enabled = option->state & State_Enabled;
    const bool hovered = enabled && (option->state & State_MouseOver);
    const bool focused = enabled && (option->state & State_HasFocus);
    const bool sunken = option->state & (State_Sunken | State_On);
    const bool isDark = pal.color(QPalette::Window).lightnessF() < 0.5;
    const qreal radius = m_texture.settings().cornerRadius;
    const qreal penW = TextureEngine::snappedHairlineWidth(painter, 1.0);
    const bool isSwissFlat = (radius <= 0.5 && m_texture.settings().sheenStrength <= 0.001 && !m_texture.settings().wellInnerShadows);

    switch (element) {
    case PE_Widget: {
        if (widget && (widget->autoFillBackground() || widget->isWindow())) {
            const QRectF r(option->rect);
            const QPalette::ColorRole bgRole = widget->autoFillBackground() ? widget->backgroundRole() : QPalette::Window;
            QColor bg = pal.color(bgRole);
            if (bgRole == QPalette::Window) {
                bg = tintedSurfaceColor(bg, pal, 1.0);
            }
            if (widget->isWindow() && m_texture.settings().blurBehindWindows && widget->testAttribute(Qt::WA_TranslucentBackground)) {
                bg.setAlphaF(m_texture.settings().windowOpacity);
            }
            painter->fillRect(r, m_texture.makeGradientBrush(r, bg, false, 0.25));
            m_texture.paintSurfaceTexture(painter, r, SurfaceWindow, bg, QPainterPath(), 1.0, widget, &pal);
            if (widget->isWindow()) {
                m_texture.paintWinterFrostOverlay(painter, r, QPainterPath(), isDark, false, false, true);
            }
            return;
        }
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    }

    case PE_PanelButtonCommand: {
        const auto *btnOpt = qstyleoption_cast<const QStyleOptionButton *>(option);
        const bool isFlat = btnOpt && (btnOpt->features & QStyleOptionButton::Flat);
        const bool isDefault = btnOpt && (btnOpt->features & QStyleOptionButton::DefaultButton);
        const qreal hoverAmt = m_animator.hoverProgress(widget, hovered);
        const qreal focusAmt = m_animator.focusProgress(widget, focused);
        if (isFlat && hoverAmt < 0.01 && !sunken) {
            return;
        }

        const QRectF r = TextureEngine::snappedRect(QRectF(option->rect).adjusted(1.0, 1.0, -1.0, -1.0), painter);
        const qreal clampedR = (radius <= 0.0) ? 0.0 : qMin(radius, qMin(r.width(), r.height()) * 0.5);
        const bool textured = m_texture.isSurfaceTextured(SurfaceControls);

        // Kute HIG: prominent primary CTA in active windows, calm muted surface in inactive windows
        const bool isActiveWin = (option->state & State_Active);
        const bool primaryProminent = isDefault && enabled && isActiveWin;
        const bool isPressed = (option->state & State_Sunken);
        const bool isChecked = (option->state & State_On);
        QColor fill = primaryProminent
                          ? pal.color(QPalette::Highlight)
                          : (isDefault && enabled
                                 ? mix(pal.color(QPalette::Button), pal.color(QPalette::Highlight), 0.14)
                                 : pal.color(QPalette::Button));
        if (isPressed) {
            fill = primaryProminent ? mix(fill, Qt::black, 0.18)
                                    : (isSwissFlat ? accentColor(pal) : mix(fill, accentColor(pal), 0.26));
        } else if (isChecked && !primaryProminent) {
            // Distinct checked/toggleable state tint (clearly separated from momentary press/hover)
            fill = mix(fill, accentColor(pal), isDark ? 0.28 : 0.18);
            if (hoverAmt > 0.001) {
                fill = mix(fill, isDark ? Qt::white : accentColor(pal), 0.08 * hoverAmt);
            }
        } else if (hoverAmt > 0.001) {
            fill = primaryProminent
                       ? mix(fill, isDark ? Qt::white : Qt::black, 0.08 * hoverAmt)
                       : mix(fill, pal.color(QPalette::ButtonText), 0.06 * hoverAmt);
        } else if (!enabled) {
            fill = mix(pal.color(QPalette::Button), pal.color(QPalette::Window), 0.45);
        }

        QColor border = primaryProminent
                            ? mix(fill, isDark ? Qt::white : Qt::black, 0.14)
                            : borderColor(pal, focusAmt, hoverAmt, enabled);
        if (isChecked && !primaryProminent && enabled) {
            border = mix(border, accentColor(pal), 0.62);
        }
        const qreal pressAmt = enabled ? m_animator.pressProgress(widget, isPressed) : 0.0;
        const QPointF anchor = m_animator.pressAnchor(widget);

        painter->save();
        if (pressAmt > 0.005 && !m_reducedMotion) {
            painter->setTransform(KuteAnimator::areaAwareTiltTransform(r, anchor, pressAmt), true);
            painter->setRenderHint(QPainter::Antialiasing, true);
        } else {
            painter->setRenderHint(QPainter::Antialiasing, clampedR > 0.0);
        }
        const QBrush fillBrush = enabled ? m_texture.makeGradientBrush(r, fill, isPressed, 1.0) : QBrush(fill);
        const bool wantGlow = enabled && hoverAmt > 0.02 && m_texture.settings().pointerGlow && !m_reducedMotion && !m_texture.highContrast();
        const qreal strokeW = isSwissFlat ? (penW * 2.0) : (focusAmt > 0.2 ? penW * 1.4 : penW);
        const QColor strokeCol = (isSwissFlat && (isPressed || primaryProminent))
                                     ? accentColor(pal)
                                     : (isSwissFlat && focusAmt > 0.2
                                            ? accentColor(pal)
                                            : (isSwissFlat && hoverAmt > 0.2 ? mix(border, accentColor(pal), 0.45) : border));
        const QPainterPath path = roundedRectPath(r, clampedR);
        if (!isSwissFlat && focusAmt > 0.15) {
            paintFocusHalo(painter, path, pal, focusAmt, penW);
        }
        painter->fillPath(path, fillBrush);
        if (textured) {
            m_texture.paintSurfaceTexture(painter, r, SurfaceControls, fill, path, primaryProminent ? 0.95 : 1.1, widget, &pal);
        }
        if (wantGlow) {
            paintPointerGlow(painter, r, path, widget, pal, hoverAmt, isDark);
        }
        if (pressAmt > 0.02) {
            paintAreaAwarePressShade(painter, r, path, anchor, pressAmt, isDark);
        }
        paintSpecularSheen(painter, r, path, isPressed);
        if (!isSwissFlat && !isPressed && enabled) {
            paintTopInnerHighlight(painter, r, path, isDark);
        }
        painter->setPen(QPen(strokeCol, strokeW));
        painter->setBrush(Qt::NoBrush);
        if (clampedR > 0.0) {
            painter->drawPath(path);
        } else {
            painter->drawRect(r.adjusted(0.5, 0.5, -0.5, -0.5));
        }
        if (wantGlow) {
            paintPointerBorderGlow(painter, r.adjusted(0.5, 0.5, -0.5, -0.5),
                                   clampedR > 0.0 ? path : QPainterPath(),
                                   widget, pal, hoverAmt, isDark, strokeW);
        }
        if (enabled) {
            m_texture.paintWinterFrostOverlay(painter, r, path, isDark, primaryProminent, true, false, true);
        }
        painter->restore();
        return;
    }

    case PE_PanelButtonTool: {
        const qreal hoverAmt = m_animator.hoverProgress(widget, hovered);
        if (hoverAmt < 0.01 && !sunken && !(option->state & State_Raised)) {
            return;
        }
        const QRectF r = TextureEngine::snappedRect(QRectF(option->rect).adjusted(1.0, 1.0, -1.0, -1.0), painter);
        const QPainterPath path = roundedRectPath(r, scaledRadius(radius, 1.0));
        const bool isAutoRaise = (option->state & State_AutoRaise);
        QColor fill = isAutoRaise ? pal.color(QPalette::Window) : pal.color(QPalette::Button);
        if (sunken) {
            fill = mix(fill, accentColor(pal), isDark ? 0.24 : 0.16);
        } else if (hoverAmt > 0.001) {
            const qreal tint = isAutoRaise ? (isDark ? 0.11 : 0.06) : (isDark ? 0.08 : 0.05);
            fill = mix(fill, pal.color(QPalette::WindowText), tint * hoverAmt);
            fill = mix(fill, accentColor(pal), 0.04 * hoverAmt);
        }

        const qreal pressAmt = enabled ? m_animator.pressProgress(widget, (option->state & State_Sunken) != 0) : 0.0;
        const QPointF anchor = m_animator.pressAnchor(widget);
        const qreal tStrokeW = isSwissFlat ? (penW * 2.0) : penW;
        painter->save();
        if (pressAmt > 0.005 && !m_reducedMotion) {
            painter->setTransform(KuteAnimator::areaAwareTiltTransform(r, anchor, pressAmt), true);
        }
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->fillPath(path, enabled ? m_texture.makeGradientBrush(r, fill, sunken, 1.0) : QBrush(fill));
        m_texture.paintSurfaceTexture(painter, r, SurfaceControls, fill, path, 1.0, widget, &pal);
        if (enabled) {
            m_texture.paintWinterFrostOverlay(painter, r, path, isDark, false, true, false, true);
        }
        if (enabled && hoverAmt > 0.02) {
            paintPointerGlow(painter, r, path, widget, pal, hoverAmt, isDark);
        }
        if (pressAmt > 0.02) {
            paintAreaAwarePressShade(painter, r, path, anchor, pressAmt, isDark);
        }
        paintSpecularSheen(painter, r, path, sunken);
        if (!isSwissFlat && !sunken && enabled) {
            paintTopInnerHighlight(painter, r, path, isDark);
        }
        painter->setPen(QPen(borderColor(pal, focused ? 1.0 : 0.0, hoverAmt, enabled), tStrokeW));
        painter->drawPath(path);
        if (enabled && hoverAmt > 0.02) {
            paintPointerBorderGlow(painter, r, path, widget, pal, hoverAmt, isDark, tStrokeW);
        }
        painter->restore();
        return;
    }

    case PE_PanelLineEdit: {
        const auto *fopt = qstyleoption_cast<const QStyleOptionFrame *>(option);
        const bool hasFrame = !fopt || fopt->lineWidth > 0;
        const QColor fill = enabled ? pal.color(QPalette::Base)
                                    : mix(pal.color(QPalette::Base), pal.color(QPalette::Window), 0.45);
        if (!hasFrame) {
            // Frameless inline editor (e.g. Dolphin file rename / table cell editor)
            painter->fillRect(option->rect, fill);
            return;
        }

        const qreal hoverAmt = m_animator.hoverProgress(widget, hovered);
        const qreal focusAmt = m_animator.focusProgress(widget, focused);
        const QRectF r = TextureEngine::snappedRect(QRectF(option->rect).adjusted(1.0, 1.0, -1.0, -1.0), painter);
        const QPainterPath path = roundedRectPath(r, scaledRadius(radius, 1.0));

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, radius > 0.5);
        if (!isSwissFlat) {
            paintFocusHalo(painter, path, pal, focusAmt, penW);
        }
        painter->fillPath(path, fill);
        m_texture.paintSurfaceTexture(painter, r, SurfaceInputs, fill, path, 0.65, widget, &pal);
        paintWellInnerShadow(painter, r, path, isDark, 1.0);
        const qreal editPenW = isSwissFlat ? (penW * 2.0) : (focusAmt > 0.2 ? penW * 1.4 : penW);
        const QColor editBorder = (isSwissFlat && focusAmt > 0.2)
                                      ? accentColor(pal)
                                      : borderColor(pal, focusAmt, hoverAmt, enabled);
        painter->setPen(QPen(editBorder, editPenW));
        painter->drawPath(path);
        m_texture.paintWinterFrostOverlay(painter, r, path, isDark, true, true, false, true);
        painter->restore();
        return;
    }

    case PE_FrameLineEdit:
    case PE_FrameStatusBarItem:
        return;

    case PE_Frame:
    case PE_FrameTabWidget:
    case PE_FrameGroupBox: {
        const QRectF r = TextureEngine::snappedRect(QRectF(option->rect), painter);
        const QPainterPath path = roundedRectPath(r, radius);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        if (element == PE_FrameTabWidget) {
            const QColor bg = tintedSurfaceColor(pal.color(QPalette::Window), pal, 0.85);
            painter->fillPath(path, bg);
            m_texture.paintSurfaceTexture(painter, r, SurfaceWindow, bg, path, 1.0, widget, &pal);
            paintWellInnerShadow(painter, r, path, isDark, 0.55);
        } else if (element == PE_FrameGroupBox) {
            if (isSwissFlat) {
                QColor rule = borderColor(pal, 0.0, 0.0, enabled);
                rule.setAlphaF(isDark ? 0.28 : 0.20);
                painter->setPen(QPen(rule, penW));
                painter->drawLine(QPointF(r.left(), r.top()), QPointF(r.right(), r.top()));
                painter->restore();
                return;
            }
            const QColor baseWin = tintedSurfaceColor(pal.color(QPalette::Window), pal, 1.0);
            const QColor wellBg = mix(baseWin, Qt::black, isDark ? 0.13 : 0.025);
            painter->fillPath(path, wellBg);
            paintWellInnerShadow(painter, r, path, isDark, 0.72);
        }
        painter->setPen(QPen(borderColor(pal, 0.0, 0.0, enabled), penW));
        painter->setBrush(Qt::NoBrush);
        painter->drawPath(path);
        if (element == PE_FrameTabWidget || element == PE_FrameGroupBox) {
            m_texture.paintWinterFrostOverlay(painter, r, path, isDark, true, false, false, false);
        }
        painter->restore();
        return;
    }

    case PE_PanelMenu:
    case PE_PanelTipLabel: {
        const QRectF r = TextureEngine::snappedRect(QRectF(option->rect), painter);
        const QPainterPath path = roundedRectPath(r, radius);
        QColor bg = (element == PE_PanelTipLabel) ? pal.color(QPalette::ToolTipBase) : tintedSurfaceColor(pal.color(QPalette::Window), pal, 0.85);
        if (m_texture.settings().blurBehindMenus && widget && widget->testAttribute(Qt::WA_TranslucentBackground)) {
            bg.setAlphaF(m_texture.settings().menuOpacity);
        }

        painter->save();
        if (widget && widget->testAttribute(Qt::WA_TranslucentBackground)) {
            painter->setCompositionMode(QPainter::CompositionMode_Clear);
            painter->fillRect(option->rect, Qt::transparent);
            painter->setCompositionMode(QPainter::CompositionMode_SourceOver);
        }
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->fillPath(path, m_texture.makeGradientBrush(r, bg, false, 0.35));
        m_texture.paintSurfaceTexture(painter, r, SurfaceMenus, bg, path, 1.1, widget, &pal);
        if (!isSwissFlat) {
            paintTopInnerHighlight(painter, r, path, isDark);
        }
        painter->setPen(QPen(isSwissFlat ? mix(borderColor(pal, 0.0, 0.0, true), accentColor(pal), 0.35)
                                         : borderColor(pal, 0.0, 0.0, true),
                             isSwissFlat ? (penW * 2.0) : penW));
        painter->drawPath(path);
        m_texture.paintWinterFrostOverlay(painter, r, path, isDark, true, true, false, true);
        painter->restore();
        return;
    }

    case PE_PanelMenuBar: {
        const QRectF r(option->rect);
        const QColor bg = tintedSurfaceColor(pal.color(QPalette::Window), pal, 1.15);
        painter->save();
        painter->fillRect(r, m_texture.makeGradientBrush(r, bg, false, 0.30));
        m_texture.paintSurfaceTexture(painter, r, SurfaceToolbars, bg, QPainterPath(), 1.0, widget, &pal);
        QColor sep = borderColor(pal, 0.0, 0.0, enabled);
        sep.setAlphaF(0.72);
        painter->setPen(QPen(sep, penW));
        painter->drawLine(QPointF(r.left(), r.bottom() - 0.5), QPointF(r.right(), r.bottom() - 0.5));
        painter->restore();
        return;
    }

    case PE_PanelToolBar: {
        const QRectF r(option->rect);
        const QColor bg = tintedSurfaceColor(pal.color(QPalette::Window), pal, 1.15);
        painter->save();
        painter->fillRect(r, m_texture.makeGradientBrush(r, bg, false, 0.30));
        m_texture.paintSurfaceTexture(painter, r, SurfaceToolbars, bg, QPainterPath(), 1.0, widget, &pal);
        if (!m_texture.settings().flatToolbars) {
            painter->setPen(QPen(borderColor(pal, 0.0, 0.0, true), penW));
            painter->drawLine(r.bottomLeft(), r.bottomRight());
        }
        painter->restore();
        return;
    }

    case PE_PanelStatusBar: {
        const QRectF r(option->rect);
        const QColor bg = pal.color(QPalette::Window);
        painter->save();
        painter->fillRect(r, m_texture.makeGradientBrush(r, bg, false, 0.30));
        m_texture.paintSurfaceTexture(painter, r, SurfaceToolbars, bg, QPainterPath(), 0.9, widget, &pal);
        m_texture.paintWinterFrostOverlay(painter, r, QPainterPath(), isDark, false, true, false, true);
        painter->setPen(QPen(borderColor(pal, 0.0, 0.0, true), penW));
        painter->drawLine(r.topLeft(), r.topRight());
        painter->restore();
        return;
    }

    case PE_IndicatorToolBarSeparator: {
        const QRectF r(option->rect);
        painter->save();
        QColor sep = borderColor(pal, 0.0, 0.0, enabled);
        sep.setAlphaF(0.65);
        painter->setPen(QPen(sep, penW));
        if (option->state & State_Horizontal) {
            const qreal cx = std::round(r.center().x()) + 0.5;
            painter->drawLine(QPointF(cx, r.top() + 5.0), QPointF(cx, r.bottom() - 5.0));
        } else {
            const qreal cy = std::round(r.center().y()) + 0.5;
            painter->drawLine(QPointF(r.left() + 5.0, cy), QPointF(r.right() - 5.0, cy));
        }
        painter->restore();
        return;
    }

    case PE_IndicatorToolBarHandle: {
        const QRectF r(option->rect);
        const bool horiz = option->state & State_Horizontal;
        const QColor dot = mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), 0.30);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setPen(Qt::NoPen);
        painter->setBrush(dot);
        const QPointF c = r.center();
        for (int i = -1; i <= 1; ++i) {
            for (int j = -1; j <= 1; j += 2) {
                const QPointF pt = horiz
                                       ? QPointF(c.x() + j * 1.8, c.y() + i * 4.2)
                                       : QPointF(c.x() + i * 4.2, c.y() + j * 1.8);
                painter->drawEllipse(pt, 1.0, 1.0);
            }
        }
        painter->restore();
        return;
    }

    case PE_IndicatorHeaderArrow: {
        const auto *hdr = qstyleoption_cast<const QStyleOptionHeader *>(option);
        if (!hdr || hdr->sortIndicator == QStyleOptionHeader::None) {
            return;
        }
        const PrimitiveElement dir = (hdr->sortIndicator == QStyleOptionHeader::SortUp)
                                         ? PE_IndicatorArrowUp
                                         : PE_IndicatorArrowDown;
        drawArrowGlyph(painter, QRectF(hdr->rect), dir, pal.color(QPalette::WindowText));
        return;
    }

    case PE_PanelItemViewRow: {
        const auto *vopt = qstyleoption_cast<const QStyleOptionViewItem *>(option);
        if (!vopt) {
            break;
        }
        // QTreeView::drawRow invokes PE_PanelItemViewRow per visible column/branch rect;
        // paint strictly within vopt->rect so later columns never overwrite earlier columns.
        const QRect rowRect = vopt->rect;
        const bool selected = vopt->state & State_Selected;
        const bool alt = vopt->features & QStyleOptionViewItem::Alternate;
        if (selected) {
            const qreal selAlpha = qBound(0.25, m_texture.settings().selectionOpacity, 1.0);
            const QColor baseHl = pal.color(QPalette::Highlight).isValid()
                                      ? pal.color(QPalette::Highlight)
                                      : accentColor(pal);
            const bool activeSel = (vopt->state & State_Active);
            QColor fill = activeSel ? baseHl : mix(baseHl, pal.color(QPalette::Window), 0.38);
            fill.setAlphaF(activeSel ? selAlpha : (selAlpha * 0.78));
            const QRectF rr(rowRect);
            painter->save();
            painter->setCompositionMode(QPainter::CompositionMode_SourceOver);
            painter->fillRect(rowRect, m_texture.makeGradientBrush(rr, fill, false, 0.30));
            if (selAlpha < 0.99) {
                QColor edge = baseHl;
                edge.setAlphaF(qMin(1.0, selAlpha + 0.16) * (activeSel ? 0.65 : 0.40));
                painter->setPen(QPen(edge, penW));
                painter->drawLine(rr.topLeft(), rr.topRight());
                painter->drawLine(rr.bottomLeft(), rr.bottomRight());
            }
            m_texture.paintWinterFrostOverlay(painter, rr, QPainterPath(), isDark, true, true, false, true);
            painter->restore();
        } else if (alt) {
            painter->fillRect(rowRect, pal.color(QPalette::AlternateBase));
        }
        return;
    }

    case PE_PanelItemViewItem: {
        const auto *vopt = qstyleoption_cast<const QStyleOptionViewItem *>(option);
        const bool selected = option->state & State_Selected;
        if (!selected && !hovered) {
            return;
        }
        // Only QTreeView calls PE_PanelItemViewRow once per row behind cell content.
        // Never skip selected painting for QTableView, QListView, Dolphin KItemListWidget,
        // or delegates where PE_PanelItemViewRow was not called — otherwise the selection
        // disappears (showing raw dark/black Base in dark mode or white Base in light mode).
        const auto *view = qobject_cast<const QAbstractItemView *>(widget);
        const bool isRowSelect = view && view->selectionBehavior() == QAbstractItemView::SelectRows;
        const bool isMultiColRow = vopt && (vopt->viewItemPosition == QStyleOptionViewItem::Beginning
                                            || vopt->viewItemPosition == QStyleOptionViewItem::Middle
                                            || vopt->viewItemPosition == QStyleOptionViewItem::End);
        if (isRowSelect || isMultiColRow) {
            if (!selected) {
                const QColor hFill = mix(mix(pal.color(QPalette::Base), pal.color(QPalette::Text), 0.05),
                                         accentColor(pal), 0.06);
                painter->fillRect(option->rect, hFill);
                return;
            }
            // Non-QTreeView multi-column / SelectRows: paint flush seamless selection fill
            const qreal selAlpha = qBound(0.25, m_texture.settings().selectionOpacity, 1.0);
            const QColor baseHl = pal.color(QPalette::Highlight).isValid()
                                      ? pal.color(QPalette::Highlight)
                                      : accentColor(pal);
            const bool activeSel = (option->state & State_Active);
            QColor fill = activeSel ? baseHl : mix(baseHl, pal.color(QPalette::Window), 0.38);
            fill.setAlphaF(activeSel ? selAlpha : (selAlpha * 0.78));
            const QRectF rr(option->rect);
            painter->save();
            painter->setCompositionMode(QPainter::CompositionMode_SourceOver);
            painter->fillRect(option->rect, m_texture.makeGradientBrush(rr, fill, false, 0.30));
            if (selAlpha < 0.99) {
                QColor edge = baseHl;
                edge.setAlphaF(qMin(1.0, selAlpha + 0.16) * (activeSel ? 0.65 : 0.40));
                painter->setPen(QPen(edge, penW));
                painter->drawLine(rr.topLeft(), rr.topRight());
                painter->drawLine(rr.bottomLeft(), rr.bottomRight());
            }
            m_texture.paintWinterFrostOverlay(painter, rr, QPainterPath(), isDark, true, true, false, true);
            painter->restore();
            return;
        }

        const QRectF r = QRectF(option->rect).adjusted(2.0, 1.0, -2.0, -1.0);
        const qreal itemR = qMin(scaledRadius(radius, 2.0), qMin(r.width(), r.height()) * 0.5);
        const bool activeSel = (option->state & State_Active);
        const qreal selAlpha = qBound(0.25, m_texture.settings().selectionOpacity, 1.0);
        const QColor baseHl = pal.color(QPalette::Highlight).isValid()
                                  ? pal.color(QPalette::Highlight)
                                  : accentColor(pal);
        QColor fill = selected
                          ? baseHl
                          : mix(mix(pal.color(QPalette::Base), pal.color(QPalette::Text), 0.05),
                                accentColor(pal), 0.06);
        if (selected) {
            if (!activeSel) {
                fill = mix(fill, pal.color(QPalette::Window), 0.38);
            }
            fill.setAlphaF(activeSel ? selAlpha : (selAlpha * 0.78));
        }
        const QPainterPath path = roundedRectPath(r, itemR);
        painter->save();
        painter->setCompositionMode(QPainter::CompositionMode_SourceOver);
        painter->setRenderHint(QPainter::Antialiasing, itemR > 0.0);
        if (selected && m_texture.isSurfaceTextured(SurfaceControls)) {
            painter->fillPath(path, m_texture.makeGradientBrush(r, fill, false, 0.35));
            m_texture.paintSurfaceTexture(painter, r, SurfaceControls, fill, path, 0.8, widget, &pal);
        } else {
            painter->setPen(Qt::NoPen);
            painter->setBrush(fill);
            painter->drawPath(path);
        }
        if (selected && selAlpha < 0.99) {
            QColor edge = baseHl;
            edge.setAlphaF(qMin(1.0, selAlpha + 0.16) * (activeSel ? 0.85 : 0.55));
            painter->setBrush(Qt::NoBrush);
            painter->setPen(QPen(edge, penW));
            painter->drawPath(path);
        }
        if (hovered && enabled) {
            paintPointerGlow(painter, r, path, widget, pal, 0.90, isDark);
            paintPointerBorderGlow(painter, r, path, widget, pal, 0.85, isDark, isSwissFlat ? penW * 2.0 : penW);
        }
        if (selected && r.height() >= 20.0 && r.width() >= 48.0) {
            // HIG v1.2 active sidebar/list leading 3 px accent bar
            const QRectF barRect(r.left() + 1.0, r.top() + 4.0, 3.0, qMax(8.0, r.height() - 8.0));
            painter->setPen(Qt::NoPen);
            painter->setBrush(accentColor(pal));
            painter->drawRoundedRect(barRect, itemR > 0.0 ? 1.5 : 0.0, itemR > 0.0 ? 1.5 : 0.0);
        }
        if (selected) {
            m_texture.paintWinterFrostOverlay(painter, r, path, isDark, true, true, false, true);
        }
        painter->restore();
        return;
    }

    case PE_IndicatorBranch: {
        if (!(option->state & State_Children)) {
            return;
        }
        const bool open = option->state & State_Open;
        const bool rtl = option->direction == Qt::RightToLeft;
        const bool selected = (option->state & State_Selected) && (option->state & State_Active);
        const PrimitiveElement dir = open ? PE_IndicatorArrowDown
                                          : (rtl ? PE_IndicatorArrowLeft : PE_IndicatorArrowRight);
        const QColor arrowCol = selected ? pal.color(QPalette::HighlightedText)
                                         : (enabled ? pal.color(QPalette::WindowText)
                                                    : pal.color(QPalette::Disabled, QPalette::WindowText));
        drawArrowGlyph(painter, QRectF(option->rect), dir, arrowCol);
        return;
    }

    case PE_IndicatorTabClose: {
        const QRectF r = QRectF(option->rect).adjusted(2.0, 2.0, -2.0, -2.0);
        const bool isHot = enabled && (option->state & State_MouseOver);
        const bool isDown = enabled && (option->state & State_Sunken);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        if (isHot || isDown) {
            QColor pill = mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText),
                              isDown ? 0.22 : 0.12);
            painter->setPen(Qt::NoPen);
            painter->setBrush(pill);
            painter->drawRoundedRect(r, 4.0, 4.0);
        }
        QColor xCol = enabled ? pal.color(QPalette::WindowText)
                              : pal.color(QPalette::Disabled, QPalette::WindowText);
        if (!isHot && !isDown) {
            xCol.setAlphaF(0.68);
        }
        const qreal half = qMin(r.width(), r.height()) * 0.24;
        const QPointF c = r.center();
        painter->setPen(QPen(xCol, 1.4, Qt::SolidLine, Qt::RoundCap));
        painter->drawLine(QPointF(c.x() - half, c.y() - half), QPointF(c.x() + half, c.y() + half));
        painter->drawLine(QPointF(c.x() + half, c.y() - half), QPointF(c.x() - half, c.y() + half));
        painter->restore();
        return;
    }

    case PE_IndicatorCheckBox: {
        const QRectF r = TextureEngine::snappedRect(QRectF(option->rect).adjusted(1.0, 1.0, -1.0, -1.0), painter);
        const QPainterPath path = roundedRectPath(r, radius <= 0.0 ? 0.0 : qMin(4.0, radius));
        const bool checked = option->state & State_On;
        const bool partial = option->state & State_NoChange;
        const qreal hoverAmt = m_animator.hoverProgress(widget, hovered);
        const QColor acc = pal.color(QPalette::Highlight);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        paintFocusHalo(painter, path, pal, focused ? 1.0 : 0.0, penW);
        const QColor fill = (checked || partial) ? (enabled ? acc : mix(acc, pal.color(QPalette::Window), 0.5))
                                                 : pal.color(QPalette::Base);
        painter->fillPath(path, fill);
        m_texture.paintSurfaceTexture(painter, r, SurfaceControls, fill, path, 0.7, widget, &pal);
        m_texture.paintWinterFrostOverlay(painter, r, path, (checked || partial) ? (fill.lightnessF() < 0.5) : isDark, true, true, false, true);
        painter->setPen(QPen((checked || partial) ? acc : borderColor(pal, focused ? 1.0 : 0.0, hoverAmt, enabled),
                             isSwissFlat ? (penW * 2.0) : (focused ? penW * 1.4 : penW * 1.1)));
        painter->drawPath(path);

        if (checked) {
            QPen tickPen(pal.color(QPalette::HighlightedText), 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            painter->setPen(tickPen);
            QPainterPath tick;
            tick.moveTo(r.left() + r.width() * 0.22, r.top() + r.height() * 0.52);
            tick.lineTo(r.left() + r.width() * 0.43, r.top() + r.height() * 0.74);
            tick.lineTo(r.left() + r.width() * 0.78, r.top() + r.height() * 0.28);
            painter->drawPath(tick);
        } else if (partial) {
            painter->setPen(QPen(pal.color(QPalette::HighlightedText), 2.0, Qt::SolidLine, Qt::RoundCap));
            painter->drawLine(QPointF(r.left() + r.width() * 0.25, r.center().y()),
                              QPointF(r.right() - r.width() * 0.25, r.center().y()));
        }
        painter->restore();
        return;
    }

    case PE_IndicatorRadioButton: {
        const QRectF r = TextureEngine::snappedRect(QRectF(option->rect).adjusted(1.0, 1.0, -1.0, -1.0), painter);
        const bool checked = option->state & State_On;
        const qreal hoverAmt = m_animator.hoverProgress(widget, hovered);
        const QColor acc = pal.color(QPalette::Highlight);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        if (focused) {
            QPainterPath ep;
            ep.addEllipse(r);
            paintFocusHalo(painter, ep, pal, 1.0, penW);
        }
        const QColor radFill = checked ? acc : pal.color(QPalette::Base);
        QPainterPath radPath;
        radPath.addEllipse(r);
        painter->setBrush(radFill);
        painter->setPen(Qt::NoPen);
        painter->drawPath(radPath);
        m_texture.paintWinterFrostOverlay(painter, r, radPath, checked ? (radFill.lightnessF() < 0.5) : isDark, true, true, false, true);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(checked ? acc : borderColor(pal, focused ? 1.0 : 0.0, hoverAmt, enabled),
                             isSwissFlat ? (penW * 2.0) : (focused ? penW * 1.4 : penW * 1.1)));
        painter->drawPath(radPath);
        if (checked) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(pal.color(QPalette::HighlightedText));
            const qreal inset = r.width() * 0.28;
            painter->drawEllipse(r.adjusted(inset, inset, -inset, -inset));
        }
        painter->restore();
        return;
    }

    case PE_IndicatorArrowUp:
    case PE_IndicatorArrowDown:
    case PE_IndicatorArrowLeft:
    case PE_IndicatorArrowRight:
    case PE_IndicatorSpinUp:
    case PE_IndicatorSpinDown: {
        const QColor col = enabled ? pal.color(QPalette::WindowText) : pal.color(QPalette::Disabled, QPalette::WindowText);
        drawArrowGlyph(painter, QRectF(option->rect), element, col);
        return;
    }

    case PE_FrameTabBarBase: {
        const auto *tbb = qstyleoption_cast<const QStyleOptionTabBarBase *>(option);
        if (!tbb) {
            return;
        }
        const QRectF r(tbb->rect);
        painter->save();
        QColor sep = borderColor(pal, 0.0, 0.0, enabled);
        sep.setAlphaF(0.68);
        painter->setPen(QPen(sep, penW));
        switch (tbb->shape) {
        case QTabBar::RoundedSouth:
        case QTabBar::TriangularSouth:
            painter->drawLine(QPointF(r.left(), r.top() + 0.5), QPointF(r.right(), r.top() + 0.5));
            break;
        case QTabBar::RoundedWest:
        case QTabBar::TriangularWest:
            painter->drawLine(QPointF(r.right() - 0.5, r.top()), QPointF(r.right() - 0.5, r.bottom()));
            break;
        case QTabBar::RoundedEast:
        case QTabBar::TriangularEast:
            painter->drawLine(QPointF(r.left() + 0.5, r.top()), QPointF(r.left() + 0.5, r.bottom()));
            break;
        default:
            painter->drawLine(QPointF(r.left(), r.bottom() - 0.5), QPointF(r.right(), r.bottom() - 0.5));
            break;
        }
        painter->restore();
        return;
    }

    case PE_FrameFocusRect: {
        // Suppress distracting single-cell focus border over full-row selected items
        if ((option->state & State_Selected)
            && (qobject_cast<const QAbstractItemView *>(widget)
                || (widget && qobject_cast<const QAbstractItemView *>(widget->parentWidget())))) {
            return;
        }
        const QRectF r = TextureEngine::snappedRect(QRectF(option->rect).adjusted(1.0, 1.0, -1.0, -1.0), painter);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        QColor ring = accentColor(pal);
        ring.setAlpha(175);
        painter->setPen(QPen(ring, penW * 1.25, Qt::SolidLine));
        painter->setBrush(Qt::NoBrush);
        const qreal focusR = scaledRadius(radius, 2.0);
        painter->drawRoundedRect(r, focusR, focusR);
        painter->restore();
        return;
    }

    default:
        break;
    }

    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

void KuteStyle::drawControl(ControlElement element,
                            const QStyleOption *option,
                            QPainter *painter,
                            const QWidget *widget) const
{
    if (!option || !painter) {
        return;
    }

    const QPalette &pal = option->palette;
    const qreal radius = m_texture.settings().cornerRadius;
    const qreal penW = TextureEngine::snappedHairlineWidth(painter, 1.0);

    switch (element) {
    case CE_PushButtonLabel: {
        const auto *btn = qstyleoption_cast<const QStyleOptionButton *>(option);
        const bool isSwissFlat = (radius <= 0.5
                                  && m_texture.settings().sheenStrength <= 0.001
                                  && !m_texture.settings().wellInnerShadows);
        const bool enabledBtn = btn && (btn->state & State_Enabled);
        const bool isPressedBtn = btn && (btn->state & State_Sunken);
        const qreal pressAmt = enabledBtn ? m_animator.pressProgress(widget, isPressedBtn) : 0.0;
        const bool applyTilt = (pressAmt > 0.005 && !m_reducedMotion);

        const bool primaryCta = enabledBtn && (btn->features & QStyleOptionButton::DefaultButton)
                                && !(btn->features & QStyleOptionButton::Flat)
                                && (btn->state & State_Active);
        const bool swissPressed = enabledBtn && isSwissFlat
                                  && !(btn->features & QStyleOptionButton::Flat)
                                  && isPressedBtn;
        if (applyTilt) {
            painter->save();
            const QRectF r = TextureEngine::snappedRect(QRectF(option->rect).adjusted(1.0, 1.0, -1.0, -1.0), painter);
            painter->setTransform(KuteAnimator::areaAwareTiltTransform(r, m_animator.pressAnchor(widget), pressAmt), true);
            painter->setRenderHint(QPainter::Antialiasing, true);
        }
        const bool boostBtnFont = isSwissFlat && (m_displayDensity == DisplayDensity::Comfortable);
        if (boostBtnFont && !applyTilt) {
            painter->save();
        }
        if (boostBtnFont) {
            painter->setFont(swissTypoFont(painter->font(), 1.08, QFont::Medium));
        }
        if (primaryCta || swissPressed) {
            // Crisp accent.text_on + contrast-adapted icon on active primary CTA or Swiss Flat pressed inversion
            QStyleOptionButton copy(*btn);
            copy.palette.setColor(QPalette::ButtonText, pal.color(QPalette::HighlightedText));
            if (!copy.icon.isNull()) {
                const QSize icSz = copy.iconSize.isValid() ? copy.iconSize : QSize(16, 16);
                const qreal dpr = painter->device() ? painter->device()->devicePixelRatioF() : 1.0;
                const QPixmap srcPm = copy.icon.pixmap(icSz, dpr, QIcon::Selected, QIcon::Off);
                copy.icon = QIcon(generatedIconPixmap(QIcon::Selected, srcPm, &copy));
            }
            QProxyStyle::drawControl(element, &copy, painter, widget);
        } else {
            QProxyStyle::drawControl(element, option, painter, widget);
        }
        if (applyTilt || boostBtnFont) {
            painter->restore();
        }
        return;
    }

    case CE_ShapedFrame: {
        const auto *fopt = qstyleoption_cast<const QStyleOptionFrame *>(option);
        if (!fopt) {
            break;
        }
        if (fopt->frameShape == QFrame::HLine || fopt->frameShape == QFrame::VLine) {
            const QRectF r(fopt->rect);
            painter->save();
            QColor lineCol = borderColor(pal, 0.0, 0.0, fopt->state & State_Enabled);
            lineCol.setAlphaF(0.70);
            painter->setPen(QPen(lineCol, penW));
            if (fopt->frameShape == QFrame::HLine) {
                const qreal cy = std::round(r.center().y()) + 0.5;
                painter->drawLine(QPointF(r.left() + 4.0, cy), QPointF(r.right() - 4.0, cy));
            } else {
                const qreal cx = std::round(r.center().x()) + 0.5;
                painter->drawLine(QPointF(cx, r.top() + 4.0), QPointF(cx, r.bottom() - 4.0));
            }
            painter->restore();
            return;
        }
        break;
    }

    case CE_ItemViewItem: {
        const auto *vopt = qstyleoption_cast<const QStyleOptionViewItem *>(option);
        if (vopt && (vopt->state & State_Selected) && !(vopt->state & State_Active)) {
            const QColor baseHl = pal.color(QPalette::Highlight).isValid()
                                      ? pal.color(QPalette::Highlight)
                                      : accentColor(pal);
            const QColor inactiveBg = mix(baseHl, pal.color(QPalette::Window), 0.38);
            auto relLum = [](const QColor &c) {
                auto lin = [](qreal ch) {
                    return (ch <= 0.03928) ? (ch / 12.92) : std::pow((ch + 0.055) / 1.055, 2.4);
                };
                return 0.2126 * lin(c.redF()) + 0.7152 * lin(c.greenF()) + 0.0722 * lin(c.blueF());
            };
            auto cr = [&](const QColor &a, const QColor &b) {
                const qreal la = relLum(a), lb = relLum(b);
                return (qMax(la, lb) + 0.05) / (qMin(la, lb) + 0.05);
            };
            const QColor curFg = pal.color(QPalette::HighlightedText);
            if (cr(curFg, inactiveBg) < 4.5) {
                QStyleOptionViewItem copy(*vopt);
                const QColor bestFg = (cr(QColor(255, 255, 255), inactiveBg) >= cr(QColor(15, 20, 29), inactiveBg))
                                          ? QColor(255, 255, 255)
                                          : QColor(15, 20, 29);
                copy.palette.setColor(QPalette::HighlightedText, bestFg);
                copy.palette.setColor(QPalette::Text, bestFg);
                QProxyStyle::drawControl(element, &copy, painter, widget);
                return;
            }
        }
        break;
    }

    case CE_TabBarTabShape: {
        const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option);
        if (!tab) break;
        const bool selected = tab->state & State_Selected;
        const bool hovered = tab->state & State_MouseOver;
        // Match drawn vertical height to PushButton/LineEdit controls controlled by display density
        const QRectF r = TextureEngine::snappedRect(QRectF(tab->rect).adjusted(1.0, 0.0, -1.0, 0.0), painter);
        const qreal tabRadius = scaledRadius(radius, 1.0);
        const QPainterPath path = roundedRectPath(r, tabRadius);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);

        if (m_tabBarStyle == TabBarStyle::Underline) {
            const bool isDarkTab = pal.color(QPalette::Window).lightnessF() < 0.5;
            // HIG v1.2 Pivot baseline: subtle 1 px bottom hairline (promoted in high contrast)
            QColor baseRule = borderColor(pal, 0.0, 0.0, true);
            if (!m_texture.highContrast()) {
                baseRule.setAlphaF(isDarkTab ? 0.42 : 0.36);
            }
            painter->setPen(QPen(baseRule, penW));
            if (tab->shape == QTabBar::RoundedSouth || tab->shape == QTabBar::TriangularSouth) {
                painter->drawLine(QPointF(r.left(), r.top()), QPointF(r.right(), r.top()));
            } else if (tab->shape != QTabBar::RoundedWest && tab->shape != QTabBar::TriangularWest
                       && tab->shape != QTabBar::RoundedEast && tab->shape != QTabBar::TriangularEast) {
                painter->drawLine(QPointF(r.left(), r.bottom()), QPointF(r.right(), r.bottom()));
            }
            if (hovered && !selected) {
                QColor hFill = mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), 0.05);
                painter->fillPath(path, hFill);
                paintPointerGlow(painter, r, path, widget, pal, 0.85, isDarkTab);
                paintPointerBorderGlow(painter, r, path, widget, pal, 0.65, isDarkTab,
                                       radius <= 0.5 ? penW * 2.0 : penW);
            }
            if (selected) {
                painter->setPen(Qt::NoPen);
                painter->setBrush(accentColor(pal));
                QRectF bar;
                switch (tab->shape) {
                case QTabBar::RoundedSouth:
                case QTabBar::TriangularSouth:
                    bar = QRectF(r.left() + 4.0, r.top() + 0.5, qMax(0.0, r.width() - 8.0), 3.0);
                    break;
                case QTabBar::RoundedWest:
                case QTabBar::TriangularWest:
                    bar = QRectF(r.right() - 3.5, r.top() + 4.0, 3.0, qMax(0.0, r.height() - 8.0));
                    break;
                case QTabBar::RoundedEast:
                case QTabBar::TriangularEast:
                    bar = QRectF(r.left() + 0.5, r.top() + 4.0, 3.0, qMax(0.0, r.height() - 8.0));
                    break;
                default: // North
                    bar = QRectF(r.left() + 4.0, r.bottom() - 3.0, qMax(0.0, r.width() - 8.0), 3.0);
                    break;
                }
                painter->drawRoundedRect(bar, tabRadius <= 0.0 ? 0.0 : 1.5, tabRadius <= 0.0 ? 0.0 : 1.5);
            }
            painter->restore();
            return;
        }

        if (m_tabBarStyle == TabBarStyle::Pill) {
            const qreal pillRadius = (radius <= 0.0) ? 0.0 : (r.height() * 0.5);
            const QPainterPath pillPath = roundedRectPath(r, pillRadius);
            if (selected) {
                const QColor fill = accentColor(pal);
                painter->fillPath(pillPath, m_texture.makeGradientBrush(r, fill, false, 0.90));
                m_texture.paintSurfaceTexture(painter, r, SurfaceControls, fill, pillPath, 0.70, widget, &pal);
                m_texture.paintWinterFrostOverlay(painter, r, pillPath, fill.lightnessF() < 0.5, true, true, false, true);
                painter->setPen(QPen(borderColor(pal, 0.0, 0.35, true), penW));
                painter->drawPath(pillPath);
            } else if (hovered) {
                const QColor hFill = mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), 0.07);
                painter->fillPath(pillPath, hFill);
                painter->setPen(QPen(borderColor(pal, 0.0, 0.5, true), penW));
                painter->drawPath(pillPath);
            }
            painter->restore();
            return;
        }

        if (m_tabBarStyle == TabBarStyle::Segmented) {
            const bool isFirst = (tab->position == QStyleOptionTab::Beginning || tab->position == QStyleOptionTab::OnlyOneTab);
            const bool isLast = (tab->position == QStyleOptionTab::End || tab->position == QStyleOptionTab::OnlyOneTab);
            const QRectF segTrack = TextureEngine::snappedRect(QRectF(tab->rect).adjusted(isFirst ? 1.0 : 0.0, 0.0, isLast ? -1.0 : 0.0, 0.0), painter);
            const QColor trackFill = mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), 0.06);
            QPainterPath trackPath;
            trackPath.addRect(segTrack);
            if (isFirst || isLast) {
                const qreal sr = scaledRadius(radius, 1.0);
                trackPath = roundedRectPath(segTrack, sr);
            }
            painter->fillPath(trackPath, trackFill);
            if (selected) {
                const QRectF inner = segTrack.adjusted(2.0, 2.0, -2.0, -2.0);
                const qreal innerR = concentricRadius(radius, 2.0);
                const QPainterPath innerPath = roundedRectPath(inner, innerR);
                const QColor fill = pal.color(QPalette::Base);
                painter->fillPath(innerPath, m_texture.makeGradientBrush(inner, fill, false, 0.70));
                m_texture.paintSurfaceTexture(painter, inner, SurfaceControls, fill, innerPath, 0.85, widget, &pal);
                m_texture.paintWinterFrostOverlay(painter, inner, innerPath, pal.color(QPalette::Window).lightnessF() < 0.5, true, true, false, true);
                painter->setPen(QPen(borderColor(pal, 0.0, 0.25, true), penW));
                painter->drawPath(innerPath);
            } else if (hovered) {
                const QColor hFill = mix(trackFill, pal.color(QPalette::WindowText), 0.05);
                painter->fillRect(segTrack.adjusted(2.0, 2.0, -2.0, -2.0), hFill);
            }
            painter->restore();
            return;
        }

        QColor fill = selected ? pal.color(QPalette::Base)
                               : (hovered ? mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), 0.05)
                                          : mix(pal.color(QPalette::Window), pal.color(QPalette::Button), 0.35));

        painter->fillPath(path, m_texture.makeGradientBrush(r, fill, false, selected ? 0.85 : 0.35));
        m_texture.paintSurfaceTexture(painter, r, SurfaceControls, fill, path, 0.9, widget, &pal);
        if (hovered) {
            paintPointerGlow(painter, r, path, widget, pal, 0.85, pal.color(QPalette::Window).lightnessF() < 0.5);
        }
        if (selected) {
            m_texture.paintWinterFrostOverlay(painter, r, path, pal.color(QPalette::Window).lightnessF() < 0.5, false, true, false, true);
        }
        painter->setPen(QPen(borderColor(pal, 0.0, hovered ? 0.9 : 0.0, true), penW));
        painter->drawPath(path);

        if (selected) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(accentColor(pal));
            QRectF bar;
            switch (tab->shape) {
            case QTabBar::RoundedSouth:
            case QTabBar::TriangularSouth:
                bar = QRectF(r.left() + 5.0, r.bottom() - 3.5, qMax(0.0, r.width() - 10.0), 2.5);
                break;
            case QTabBar::RoundedWest:
            case QTabBar::TriangularWest:
                bar = QRectF(r.left() + 1.0, r.top() + 5.0, 2.5, qMax(0.0, r.height() - 10.0));
                break;
            case QTabBar::RoundedEast:
            case QTabBar::TriangularEast:
                bar = QRectF(r.right() - 3.5, r.top() + 5.0, 2.5, qMax(0.0, r.height() - 10.0));
                break;
            default: // North
                bar = QRectF(r.left() + 5.0, r.top() + 1.0, qMax(0.0, r.width() - 10.0), 2.5);
                break;
            }
            painter->drawRoundedRect(bar, tabRadius <= 0.0 ? 0.0 : 1.25, tabRadius <= 0.0 ? 0.0 : 1.25);
        }
        painter->restore();
        return;
    }

    case CE_TabBarTabLabel: {
        const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option);
        if (tab && m_tabBarStyle == TabBarStyle::Pill && (tab->state & State_Selected)) {
            QStyleOptionTab modTab(*tab);
            const QColor fg = pal.color(QPalette::HighlightedText);
            modTab.palette.setColor(QPalette::WindowText, fg);
            modTab.palette.setColor(QPalette::ButtonText, fg);
            modTab.palette.setColor(QPalette::Text, fg);
            QProxyStyle::drawControl(element, &modTab, painter, widget);
            return;
        }
        if (tab && m_tabBarStyle == TabBarStyle::Underline) {
            // HIG v1.2 Pivot header: SemiBold (600) active text.primary; Medium (500) inactive text.secondary
            const bool selected = tab->state & State_Selected;
            const bool hovered = tab->state & State_MouseOver;
            QStyleOptionTab modTab(*tab);
            if (!selected && !hovered) {
                QColor fg = pal.color(QPalette::WindowText);
                fg.setAlphaF(m_texture.highContrast() ? 0.85 : 0.68);
                modTab.palette.setColor(QPalette::WindowText, fg);
                modTab.palette.setColor(QPalette::ButtonText, fg);
                modTab.palette.setColor(QPalette::Text, fg);
            }
            const qreal pivotScale = (m_displayDensity == DisplayDensity::Compact)
                                         ? 1.04
                                         : (m_displayDensity == DisplayDensity::Comfortable ? 1.24 : 1.10);
            const QFont pf = swissTypoFont(painter->font(), pivotScale,
                                           selected ? QFont::DemiBold : QFont::Medium, 99.0);
            painter->save();
            painter->setFont(pf);
            modTab.fontMetrics = QFontMetrics(pf);
            QProxyStyle::drawControl(element, &modTab, painter, widget);
            painter->restore();
            return;
        }
        break;
    }

    case CE_ProgressBarGroove: {
        const bool isSlim = (option->rect.height() <= 10);
        // Reserve top breathing room when embedded tightly under item text (e.g. Dolphin Places bar)
        QRectF raw(option->rect);
        if (isSlim && raw.height() >= 6.0) {
            raw.adjust(0.0, 2.0, 0.0, 0.0);
        }
        const QRectF r = TextureEngine::snappedRect(raw, painter);
        const qreal pbR = qMin(radius, r.height() * 0.5);
        const QPainterPath path = roundedRectPath(r, pbR);
        const QColor bg = mix(pal.color(QPalette::Base), pal.color(QPalette::Window), 0.35);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->fillPath(path, bg);
        m_texture.paintSurfaceTexture(painter, r, SurfaceInputs, bg, path, 0.75, widget, &pal);
        paintWellInnerShadow(painter, r, path, pal.color(QPalette::Window).lightnessF() < 0.5, isSlim ? 0.65 : 0.90);
        m_texture.paintWinterFrostOverlay(painter, r, path, pal.color(QPalette::Window).lightnessF() < 0.5, !isSlim, true, false, true);
        painter->setPen(QPen(borderColor(pal, 0.0, 0.0, true), penW));
        painter->drawPath(path);
        painter->restore();
        return;
    }

    case CE_ProgressBarContents: {
        const auto *pb = qstyleoption_cast<const QStyleOptionProgressBar *>(option);
        if (!pb) break;
        const int range = pb->maximum - pb->minimum;
        const qreal frac = (range > 0) ? qBound(0.0, qreal(pb->progress - pb->minimum) / range, 1.0) : 0.35;
        if (frac <= 0.001) return;

        const bool isSlim = (pb->rect.height() <= 10);
        QRect adjustedRect = pb->rect;
        if (isSlim && adjustedRect.height() >= 6) {
            adjustedRect.adjust(0, 2, 0, 0);
        }
        const int inset = isSlim ? 1 : 2;
        QRect inner = adjustedRect.adjusted(inset, inset, -inset, -inset);
        if (inner.height() < 2) {
            inner = adjustedRect;
        }
        QRect filled(inner.left(), inner.top(), qMax(isSlim ? 3 : 4, qRound(inner.width() * frac)), inner.height());
        filled.setRight(qMin(filled.right(), inner.right()));
        filled = visualRect(pb->direction, inner, filled); // RTL aware
        const QRectF r(filled);
        const qreal fillR = qMin(scaledRadius(radius, 1.0), r.height() * 0.5);
        const QPainterPath path = roundedRectPath(r, fillR);
        const QColor fill = pal.color(QPalette::Highlight);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->fillPath(path, m_texture.makeGradientBrush(r, fill));
        m_texture.paintSurfaceTexture(painter, r, SurfaceControls, fill, path, 1.0, widget, &pal);
        paintSpecularSheen(painter, r, path, false);
        m_texture.paintWinterFrostOverlay(painter, r, path, fill.lightnessF() < 0.5, true, true, false, true);
        painter->restore();
        return;
    }

    case CE_ProgressBarLabel: {
        const auto *pb = qstyleoption_cast<const QStyleOptionProgressBar *>(option);
        if (!pb || pb->text.isEmpty()) return;

        const int range = pb->maximum - pb->minimum;
        const qreal frac = (range > 0) ? qBound(0.0, qreal(pb->progress - pb->minimum) / range, 1.0) : 0.0;
        const QRect inner = pb->rect.adjusted(2, 2, -2, -2);
        QRect filled(inner.left(), inner.top(), qRound(inner.width() * frac), inner.height());
        filled = visualRect(pb->direction, inner, filled);
        const int align = Qt::AlignCenter | Qt::TextSingleLine;

        // Split-clip text: HighlightedText over filled bar, WindowText over unfilled groove
        painter->save();
        painter->setClipRect(filled);
        drawItemText(painter, pb->rect, align, pal, pb->state & State_Enabled, pb->text, QPalette::HighlightedText);
        painter->restore();

        painter->save();
        QRegion unfilled(pb->rect);
        unfilled -= filled;
        painter->setClipRegion(unfilled);
        drawItemText(painter, pb->rect, align, pal, pb->state & State_Enabled, pb->text, QPalette::WindowText);
        painter->restore();
        return;
    }

    case CE_HeaderSection:
    case CE_HeaderEmptyArea: {
        const QRectF r(option->rect);
        const bool isHovered = (element == CE_HeaderSection)
                               && (option->state & State_Enabled)
                               && (option->state & State_MouseOver);
        const bool isSunken = (element == CE_HeaderSection) && (option->state & State_Sunken);
        QColor bg = mix(pal.color(QPalette::Window), pal.color(QPalette::Button), 0.50);
        if (isSunken) {
            bg = mix(bg, accentColor(pal), 0.16);
        } else if (isHovered) {
            bg = mix(bg, pal.color(QPalette::WindowText), 0.05);
        }
        painter->save();
        painter->fillRect(r, m_texture.makeGradientBrush(r, bg, isSunken, 0.45));
        m_texture.paintSurfaceTexture(painter, r, SurfaceToolbars, bg, QPainterPath(), 0.85, widget, &pal);
        m_texture.paintWinterFrostOverlay(painter, r, QPainterPath(), pal.color(QPalette::Window).lightnessF() < 0.5, false, true, false, true);
        painter->setPen(QPen(borderColor(pal, 0.0, isHovered ? 0.45 : 0.0, true), penW));
        painter->drawLine(r.bottomLeft(), r.bottomRight());
        if (element == CE_HeaderSection) {
            const qreal edgeX = (option->direction == Qt::RightToLeft) ? r.left() : r.right();
            painter->drawLine(QPointF(edgeX, r.top() + 4.0), QPointF(edgeX, r.bottom() - 4.0));
        }
        painter->restore();
        return;
    }

    case CE_RubberBand: {
        const QRectF r = TextureEngine::snappedRect(QRectF(option->rect), painter);
        QColor stroke = accentColor(pal);
        QColor fill = stroke;
        fill.setAlpha(46);
        stroke.setAlpha(185);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->fillRect(r, fill);
        painter->setPen(QPen(stroke, penW));
        painter->setBrush(Qt::NoBrush);
        painter->drawRect(r);
        painter->restore();
        return;
    }

    case CE_MenuBarEmptyArea: {
        // PE_PanelMenuBar already paints the uniform background, texture, and optical sheen
        // across the full menu bar; avoid re-painting a second pass over empty area to prevent
        // visible rectangular seams behind individual menu items.
        const QRectF r(option->rect);
        painter->save();
        QColor sep = borderColor(pal, 0.0, 0.0, option->state & State_Enabled);
        sep.setAlphaF(0.72);
        painter->setPen(QPen(sep, penW));
        painter->drawLine(QPointF(r.left(), r.bottom() - 0.5), QPointF(r.right(), r.bottom() - 0.5));
        painter->restore();
        return;
    }

    case CE_MenuBarItem: {
        const auto *mi = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
        if (!mi) break;
        const bool active = (mi->state & State_Selected) && (mi->state & State_Enabled);
        const bool sunken = active && (mi->state & State_Sunken);
        if (active) {
            const QRectF r = QRectF(mi->rect).adjusted(2.0, 2.0, -2.0, -2.0);
            const qreal itemR = qMin(scaledRadius(radius, 2.0), qMin(r.width(), r.height()) * 0.5);
            const QColor fill = sunken ? pal.color(QPalette::Highlight)
                                       : mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), 0.10);
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, itemR > 0.0);
            if (m_texture.isSurfaceTextured(SurfaceMenus)) {
                const QPainterPath path = roundedRectPath(r, itemR);
                painter->fillPath(path, fill);
                m_texture.paintSurfaceTexture(painter, r, SurfaceMenus, fill, path, 0.8, widget, &pal);
            } else {
                painter->setPen(Qt::NoPen);
                painter->setBrush(fill);
                painter->drawRoundedRect(r, itemR, itemR);
            }
            painter->restore();
        }
        const int align = Qt::AlignCenter | Qt::TextShowMnemonic | Qt::TextSingleLine;
        const QPalette::ColorRole role = sunken ? QPalette::HighlightedText : QPalette::WindowText;
        drawItemText(painter, mi->rect, align, pal, mi->state & State_Enabled, mi->text, role);
        return;
    }

    case CE_MenuItem: {
        const auto *mi = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
        if (!mi) break;
        const bool enabled = mi->state & State_Enabled;
        const bool selected = (mi->state & State_Selected) && enabled;

        if (mi->menuItemType == QStyleOptionMenuItem::Separator) {
            painter->save();
            if (!mi->text.isEmpty()) {
                QFont f = mi->font;
                f.setBold(true);
                if (f.pointSize() > 8) {
                    f.setPointSize(f.pointSize() - 1);
                }
                painter->setFont(f);
                QColor capCol = pal.color(QPalette::WindowText);
                capCol.setAlphaF(0.62);
                painter->setPen(capCol);
                painter->drawText(mi->rect.adjusted(12, 0, -12, 0),
                                  visualAlignment(mi->direction, Qt::AlignLeft | Qt::AlignVCenter),
                                  mi->text);
            } else {
                const qreal y = mi->rect.center().y() + 0.5;
                painter->setPen(QPen(borderColor(pal, 0.0, 0.0, true), penW));
                painter->drawLine(QPointF(mi->rect.left() + 10.0, y), QPointF(mi->rect.right() - 10.0, y));
            }
            painter->restore();
            return;
        }
        if (mi->menuItemType == QStyleOptionMenuItem::EmptyArea) {
            return;
        }

        if (selected) {
            const QRectF r = QRectF(mi->rect).adjusted(3.0, 1.0, -3.0, -1.0);
            const qreal itemR = qMin(scaledRadius(radius, 2.0), qMin(r.width(), r.height()) * 0.5);
            const qreal selAlpha = m_texture.settings().selectionOpacity;
            QColor hl = pal.color(QPalette::Highlight);
            hl.setAlphaF(selAlpha);
            const QPainterPath path = roundedRectPath(r, itemR);
            painter->save();
            painter->setCompositionMode(QPainter::CompositionMode_SourceOver);
            painter->setRenderHint(QPainter::Antialiasing, itemR > 0.0);
            if (m_texture.isSurfaceTextured(SurfaceMenus)) {
                painter->fillPath(path, hl);
                m_texture.paintSurfaceTexture(painter, r, SurfaceMenus, hl, path, 0.85, widget, &pal);
            } else {
                painter->setPen(Qt::NoPen);
                painter->setBrush(hl);
                painter->drawPath(path);
            }
            if (selAlpha < 0.99) {
                QColor edge = pal.color(QPalette::Highlight);
                edge.setAlphaF(qMin(1.0, selAlpha + 0.16) * 0.82);
                painter->setBrush(Qt::NoBrush);
                painter->setPen(QPen(edge, penW));
                painter->drawPath(path);
            }
            m_texture.paintWinterFrostOverlay(painter, r, path, hl.lightnessF() < 0.5, true, true, false, true);
            painter->restore();
        }

        const QPalette::ColorRole textRole = selected ? QPalette::HighlightedText : QPalette::WindowText;
        const QColor fgColor = enabled ? pal.color(textRole)
                                       : pal.color(QPalette::Disabled, QPalette::WindowText);

        const int hPad = 12;
        const int iconExtent = qMax(16, mi->maxIconWidth);
        const bool hasIconCol = (mi->maxIconWidth > 0) || mi->menuHasCheckableItems;
        const int checkColW = hasIconCol ? (iconExtent + 8) : 0;

        const QRect iconSlot = visualRect(mi->direction, mi->rect,
                                          QRect(mi->rect.left() + hPad, mi->rect.top(),
                                                iconExtent, mi->rect.height()));

        if (!mi->icon.isNull()) {
            const QIcon::Mode icMode = !enabled ? QIcon::Disabled
                                                : (selected ? QIcon::Selected : QIcon::Normal);
            const QIcon::State icState = mi->checked ? QIcon::On : QIcon::Off;
            const int pmSz = qMin(16, iconExtent);
            const qreal dpr = painter->device() ? painter->device()->devicePixelRatioF() : 1.0;
            QPixmap pm = mi->icon.pixmap(QSize(pmSz, pmSz), dpr, icMode, icState);
            pm = generatedIconPixmap(icMode, pm, mi);
            const QSize logicalSz = pm.size() / pm.devicePixelRatio();
            const QRect target(iconSlot.center().x() - logicalSz.width() / 2,
                               iconSlot.center().y() - logicalSz.height() / 2,
                               logicalSz.width(), logicalSz.height());
            painter->drawPixmap(target, pm);
        } else if (mi->checkType != QStyleOptionMenuItem::NotCheckable && mi->checked) {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            const QPointF c = QRectF(iconSlot).center();
            if (mi->checkType == QStyleOptionMenuItem::Exclusive) {
                painter->setPen(Qt::NoPen);
                painter->setBrush(fgColor);
                painter->drawEllipse(c, 3.5, 3.5);
            } else {
                painter->setPen(QPen(fgColor, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                QPainterPath tick;
                tick.moveTo(c.x() - 4.5, c.y() + 0.2);
                tick.lineTo(c.x() - 1.2, c.y() + 3.5);
                tick.lineTo(c.x() + 4.8, c.y() - 3.5);
                painter->drawPath(tick);
            }
            painter->restore();
        }

        const bool hasSubMenu = (mi->menuItemType == QStyleOptionMenuItem::SubMenu);
        const int rightReserve = hasSubMenu ? 22 : hPad;
        const int tabIdx = mi->text.indexOf(QLatin1Char('	'));
        const QString label = (tabIdx >= 0) ? mi->text.left(tabIdx) : mi->text;
        const QString shortcut = (tabIdx >= 0) ? mi->text.mid(tabIdx + 1) : QString();

        const QRect textRect = visualRect(
            mi->direction, mi->rect,
            QRect(mi->rect.left() + hPad + checkColW, mi->rect.top(),
                  qMax(0, mi->rect.width() - hPad - checkColW - rightReserve),
                  mi->rect.height())
        );

        painter->save();
        painter->setFont(mi->font);
        const int textFlags = visualAlignment(mi->direction, Qt::AlignLeft | Qt::AlignVCenter)
                              | Qt::TextShowMnemonic | Qt::TextSingleLine;
        drawItemText(painter, textRect, textFlags, pal, enabled, label, textRole);

        if (!shortcut.isEmpty()) {
            QColor scCol = fgColor;
            scCol.setAlphaF(selected ? 0.85 : 0.62);
            painter->setPen(scCol);
            const int scFlags = visualAlignment(mi->direction, Qt::AlignRight | Qt::AlignVCenter)
                                | Qt::TextSingleLine;
            painter->drawText(textRect, scFlags, shortcut);
        }
        painter->restore();

        if (hasSubMenu) {
            const QRect arrowSlot = visualRect(
                mi->direction, mi->rect,
                QRect(mi->rect.right() - 18, mi->rect.top(), 12, mi->rect.height())
            );
            const PrimitiveElement dir = (mi->direction == Qt::RightToLeft)
                                             ? PE_IndicatorArrowLeft
                                             : PE_IndicatorArrowRight;
            drawArrowGlyph(painter, QRectF(arrowSlot), dir, fgColor);
        }
        return;
    }

    case CE_Splitter: {
        const QRectF r(option->rect);
        const bool horiz = option->state & State_Horizontal;
        const QColor dot = mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText),
                               (option->state & State_MouseOver) ? 0.48 : 0.25);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setPen(Qt::NoPen);
        painter->setBrush(dot);
        const QPointF c = r.center();
        for (int i = -1; i <= 1; ++i) {
            const QPointF pt = horiz ? QPointF(c.x(), c.y() + i * 5.0) : QPointF(c.x() + i * 5.0, c.y());
            painter->drawEllipse(pt, 1.2, 1.2);
        }
        painter->restore();
        return;
    }

    case CE_DockWidgetTitle: {
        const auto *dock = qstyleoption_cast<const QStyleOptionDockWidget *>(option);
        if (!dock) break;
        const QRectF r(dock->rect);
        const QColor bg = mix(pal.color(QPalette::Window), pal.color(QPalette::Button), 0.45);
        painter->save();
        painter->fillRect(r, bg);
        m_texture.paintSurfaceTexture(painter, r, SurfaceToolbars, bg, QPainterPath(), 1.0, widget, &pal);
        m_texture.paintWinterFrostOverlay(painter, r, QPainterPath(), pal.color(QPalette::Window).lightnessF() < 0.5, true, true, false, true);
        painter->setPen(QPen(borderColor(pal, 0.0, 0.0, true), penW));
        painter->drawLine(r.bottomLeft(), r.bottomRight());
        QFont f = painter->font();
        f.setBold(true);
        painter->setFont(f);
        drawItemText(painter, dock->rect.adjusted(8, 0, -8, 0),
                     visualAlignment(dock->direction, Qt::AlignLeft | Qt::AlignVCenter),
                     pal, true, dock->title, QPalette::WindowText);
        painter->restore();
        return;
    }

    default:
        break;
    }

    QProxyStyle::drawControl(element, option, painter, widget);
}

void KuteStyle::drawComplexControl(ComplexControl control,
                                   const QStyleOptionComplex *option,
                                   QPainter *painter,
                                   const QWidget *widget) const
{
    if (!option || !painter) {
        return;
    }

    const QPalette &pal = option->palette;
    const bool enabled = option->state & State_Enabled;
    const bool isDark = pal.color(QPalette::Window).lightnessF() < 0.5;
    const qreal radius = m_texture.settings().cornerRadius;
    const qreal penW = TextureEngine::snappedHairlineWidth(painter, 1.0);

    switch (control) {
    case CC_ToolButton: {
        const auto *tb = qstyleoption_cast<const QStyleOptionToolButton *>(option);
        if (!tb) break;

        const bool hasSplitMenu = (tb->features & QStyleOptionToolButton::MenuButtonPopup);
        const bool hasPopupArrow = (tb->features & QStyleOptionToolButton::HasMenu)
                                   && !(tb->features & QStyleOptionToolButton::MenuButtonPopup)
                                   && (tb->features & QStyleOptionToolButton::PopupDelay);
        const bool autoRaise = tb->state & State_AutoRaise;
        const bool hovered = enabled && (tb->state & State_MouseOver);
        const bool sunken = tb->state & (State_Sunken | State_On);
        const qreal hoverAmt = m_animator.hoverProgress(widget, hovered);

        const QRect buttonRect = subControlRect(CC_ToolButton, tb, SC_ToolButton, widget);
        const QRect menuRect = subControlRect(CC_ToolButton, tb, SC_ToolButtonMenu, widget);

        if (!autoRaise || hoverAmt > 0.01 || sunken) {
            const QRectF r = TextureEngine::snappedRect(QRectF(tb->rect).adjusted(1.0, 1.0, -1.0, -1.0), painter);
            const QPainterPath path = roundedRectPath(r, scaledRadius(radius, 1.0));

            QColor fill = autoRaise ? pal.color(QPalette::Window) : pal.color(QPalette::Button);
            if (sunken) {
                fill = mix(fill, accentColor(pal), isDark ? 0.22 : 0.16);
            } else if (hoverAmt > 0.001) {
                const qreal tint = autoRaise ? (isDark ? 0.11 : 0.06) : (isDark ? 0.08 : 0.05);
                fill = mix(fill, pal.color(QPalette::WindowText), tint * hoverAmt);
                fill = mix(fill, accentColor(pal), 0.04 * hoverAmt);
            }

            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            painter->fillPath(path, enabled ? m_texture.makeGradientBrush(r, fill, sunken, 1.0) : QBrush(fill));
            m_texture.paintSurfaceTexture(painter, r, SurfaceControls, fill, path, 1.0, widget, &pal);
            paintSpecularSheen(painter, r, path, sunken);
            if (!sunken && enabled) {
                paintTopInnerHighlight(painter, r, path, isDark);
            }

            if (hasSplitMenu && menuRect.isValid()) {
                if (hovered && (tb->activeSubControls & SC_ToolButtonMenu)) {
                    painter->save();
                    painter->setClipPath(path);
                    painter->fillRect(menuRect, mix(fill, accentColor(pal), 0.16));
                    painter->restore();
                }
                const qreal divX = (tb->direction == Qt::RightToLeft) ? menuRect.right() + 0.5 : menuRect.left() + 0.5;
                QColor sep = borderColor(pal, 0.0, hoverAmt, enabled);
                sep.setAlphaF(0.65);
                painter->setPen(QPen(sep, penW));
                painter->drawLine(QPointF(divX, r.top() + 4.0), QPointF(divX, r.bottom() - 4.0));
            }

            painter->setPen(QPen(borderColor(pal, (tb->state & State_HasFocus) ? 1.0 : 0.0, hoverAmt, enabled), penW));
            painter->setBrush(Qt::NoBrush);
            painter->drawPath(path);
            painter->restore();
        }

        QStyleOptionToolButton labelOpt = *tb;
        labelOpt.rect = hasSplitMenu ? buttonRect : tb->rect;
        if (hasPopupArrow) {
            labelOpt.rect.adjust(0, 0, -10, 0);
        }
        drawControl(CE_ToolButtonLabel, &labelOpt, painter, widget);

        const QColor arrowCol = enabled ? pal.color(QPalette::ButtonText)
                                        : pal.color(QPalette::Disabled, QPalette::ButtonText);
        if (hasSplitMenu && menuRect.isValid()) {
            drawArrowGlyph(painter, QRectF(menuRect), PE_IndicatorArrowDown, arrowCol);
        } else if (hasPopupArrow) {
            const QRectF arrowRect(tb->rect.right() - 12.0, tb->rect.center().y() - 4.0, 9.0, 9.0);
            drawArrowGlyph(painter, arrowRect, PE_IndicatorArrowDown, arrowCol);
        }
        return;
    }

    case CC_Slider: {
        const auto *sl = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (!sl) break;

        const QRect grooveRect = subControlRect(CC_Slider, sl, SC_SliderGroove, widget);
        const QRect handleRect = subControlRect(CC_Slider, sl, SC_SliderHandle, widget);
        const bool horiz = (sl->orientation == Qt::Horizontal);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);

        QRectF track;
        if (horiz) {
            track = QRectF(grooveRect.left(), grooveRect.center().y() - 3.0, grooveRect.width(), 6.0);
        } else {
            track = QRectF(grooveRect.center().x() - 3.0, grooveRect.top(), 6.0, grooveRect.height());
        }
        const QColor trackBg = mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), 0.16);
        const QPainterPath trackPath = roundedRectPath(track, 3.0);
        painter->setPen(Qt::NoPen);
        painter->setBrush(trackBg);
        painter->drawPath(trackPath);
        paintWellInnerShadow(painter, track, trackPath, isDark, 0.85);

        QRectF filled = track;
        if (horiz) {
            if (sl->direction == Qt::RightToLeft) {
                filled.setLeft(handleRect.center().x());
            } else {
                filled.setRight(handleRect.center().x());
            }
        } else {
            filled.setTop(handleRect.center().y());
        }
        const QColor fillAcc = pal.color(QPalette::Highlight);
        painter->setBrush(enabled ? fillAcc : mix(fillAcc, pal.color(QPalette::Window), 0.5));
        painter->drawRoundedRect(filled, 3.0, 3.0);

        const QRectF h = QRectF(handleRect).adjusted(1.5, 1.5, -1.5, -1.5);
        QPainterPath hPath;
        hPath.addEllipse(h);
        const bool hHover = enabled && (sl->activeSubControls & SC_SliderHandle) && (sl->state & State_MouseOver);
        const qreal hoverAmt = m_animator.hoverProgress(widget, hHover);
        const qreal focusAmt = (sl->state & State_HasFocus) ? 1.0 : 0.0;
        paintFocusHalo(painter, hPath, pal, focusAmt, penW);
        const QColor hFill = isDark ? pal.color(QPalette::Button).lighter(115) : pal.color(QPalette::Base);
        painter->fillPath(hPath, hFill);
        m_texture.paintSurfaceTexture(painter, h, SurfaceControls, hFill, hPath, 0.9, widget, &pal);
        paintSpecularSheen(painter, h, hPath, false);
        painter->setPen(QPen(borderColor(pal, focusAmt, hoverAmt, enabled), penW * 1.25));
        painter->drawPath(hPath);

        painter->restore();
        return;
    }

    case CC_Dial: {
        const auto *sl = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (!sl) break;
        const qreal d = qMin(sl->rect.width(), sl->rect.height()) - 6.0;
        const QRectF circle(sl->rect.center().x() - d * 0.5, sl->rect.center().y() - d * 0.5, d, d);
        const qreal frac = (sl->maximum > sl->minimum)
                               ? qBound(0.0, qreal(sl->sliderPosition - sl->minimum) / (sl->maximum - sl->minimum), 1.0)
                               : 0.0;

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        QPainterPath path;
        path.addEllipse(circle);
        const QColor fill = pal.color(QPalette::Button);
        painter->fillPath(path, fill);
        m_texture.paintSurfaceTexture(painter, circle, SurfaceControls, fill, path, 1.05, widget, &pal);
        paintSpecularSheen(painter, circle, path, false);
        painter->setPen(QPen(borderColor(pal, (sl->state & State_HasFocus) ? 1.0 : 0.0, 0.0, enabled), penW));
        painter->drawPath(path);

        const QRectF arcRect = circle.adjusted(3.5, 3.5, -3.5, -3.5);
        painter->setPen(QPen(accentColor(pal), 2.5, Qt::SolidLine, Qt::RoundCap));
        painter->drawArc(arcRect, 225 * 16, -qRound(frac * 270.0 * 16.0));
        const qreal angleRad = (225.0 - frac * 270.0) * M_PI / 180.0;
        const QPointF c = circle.center();
        const QPointF tip(c.x() + std::cos(angleRad) * (d * 0.34),
                          c.y() - std::sin(angleRad) * (d * 0.34));
        painter->drawLine(c, tip);
        painter->restore();
        return;
    }

    case CC_ScrollBar: {
        const auto *sb = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (!sb) break;

        const bool slim = m_texture.settings().slimScrollBars;
        const bool horiz = (sb->orientation == Qt::Horizontal);
        const bool barHover = (sb->state & State_MouseOver);
        const bool sliderHover = (sb->activeSubControls & SC_ScrollBarSlider) && barHover;
        const bool sunken = (sb->state & State_Sunken) && (sb->activeSubControls & SC_ScrollBarSlider);
        const bool isDark = pal.color(QPalette::Window).lightnessF() < 0.5;

        const qreal hoverAmt = m_animator.hoverProgress(widget, enabled && (sliderHover || sunken || barHover));
        const QRect sliderRect = subControlRect(CC_ScrollBar, sb, SC_ScrollBarSlider, widget);
        if (sliderRect.isEmpty()) {
            return;
        }

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);

        // Seamless modern track: transparent when idle so scrollbars blend onto Base/Window/Table surfaces;
        // reveal a delicate capsule groove when hovering or dragging (or always faintly in non-slim mode).
        const qreal trackAlpha = slim ? (0.065 * hoverAmt) : (0.055 + 0.045 * hoverAmt);
        if (trackAlpha > 0.005) {
            QRectF groove(sb->rect);
            if (horiz) {
                groove.adjust(3.0, slim ? 2.5 : 2.0, -3.0, slim ? -2.5 : -2.0);
            } else {
                groove.adjust(slim ? 2.5 : 2.0, 3.0, slim ? -2.5 : -2.0, -3.0);
            }
            const qreal sbRad = m_texture.settings().scrollbarRadius;
            const qreal grooveR = (sbRad <= 0.0) ? 0.0 : qMin(sbRad, qMin(groove.width(), groove.height()) * 0.5);
            QColor trackCol = pal.color(QPalette::WindowText);
            trackCol.setAlphaF(trackAlpha);
            painter->setPen(Qt::NoPen);
            painter->setBrush(trackCol);
            if (grooveR > 0.0) {
                painter->drawRoundedRect(groove, grooveR, grooveR);
            } else {
                painter->drawRect(groove);
            }
        }

        // Floating capsule thumb that smoothly widens on hover/press
        QRectF thumb(sliderRect);
        const qreal idleInset = slim ? 3.5 : 3.0;
        const qreal activeInset = slim ? 2.0 : 2.0;
        const qreal inset = idleInset + (activeInset - idleInset) * qMax(hoverAmt, sunken ? 1.0 : 0.0);
        if (horiz) {
            thumb.adjust(2.0, inset, -2.0, -inset);
        } else {
            thumb.adjust(inset, 2.0, -inset, -2.0);
        }
        if (thumb.width() < 2.0 || thumb.height() < 2.0) {
            painter->restore();
            return;
        }

        // Translucent neutral ink thumb for clean contrast over any underlying view background
        QColor thumbCol = pal.color(QPalette::WindowText);
        const qreal idleAlpha = isDark ? 0.28 : 0.24;
        const qreal hoverAlpha = isDark ? 0.48 : 0.42;
        qreal alpha = idleAlpha + (hoverAlpha - idleAlpha) * hoverAmt;
        if (sunken) {
            thumbCol = mix(thumbCol, accentColor(pal), 0.85);
            alpha = 0.88;
        } else if (sliderHover) {
            thumbCol = mix(thumbCol, accentColor(pal), 0.18 * hoverAmt);
        }
        thumbCol.setAlphaF(qBound(0.0, alpha, 1.0));

        const qreal maxThumbR = qMin(thumb.width(), thumb.height()) * 0.5;
        const qreal r = qBound(0.0, qreal(m_texture.settings().scrollbarRadius), maxThumbR);
        painter->setPen(Qt::NoPen);
        painter->setBrush(thumbCol);
        painter->drawRoundedRect(thumb, r, r);

        // Whisper-thin specular edge on active/hovered thumb for crisp tactile depth
        if (hoverAmt > 0.05 || sunken) {
            QColor rim = isDark ? QColor(255, 255, 255) : QColor(0, 0, 0);
            rim.setAlphaF((isDark ? 0.16 : 0.08) * qMax(hoverAmt, sunken ? 1.0 : 0.0));
            painter->setPen(QPen(rim, penW));
            painter->setBrush(Qt::NoBrush);
            painter->drawRoundedRect(thumb.adjusted(0.5, 0.5, -0.5, -0.5), qMax(0.0, r - 0.5), qMax(0.0, r - 0.5));
        }
        painter->restore();
        return;
    }

    case CC_ComboBox: {
        const auto *cb = qstyleoption_cast<const QStyleOptionComboBox *>(option);
        if (!cb) break;
        const QRectF r = TextureEngine::snappedRect(QRectF(cb->rect).adjusted(1.0, 1.0, -1.0, -1.0), painter);
        const QPainterPath path = roundedRectPath(r, radius);
        const qreal hoverAmt = m_animator.hoverProgress(widget, enabled && (cb->state & State_MouseOver));
        const qreal focusAmt = m_animator.focusProgress(widget, enabled && (cb->state & State_HasFocus));

        QColor fill = cb->editable ? pal.color(QPalette::Base) : pal.color(QPalette::Button);
        if (hoverAmt > 0.001 && !cb->editable) {
            fill = mix(fill, pal.color(QPalette::ButtonText), 0.06 * hoverAmt);
        }

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        paintFocusHalo(painter, path, pal, focusAmt, penW);
        painter->fillPath(path, fill);
        m_texture.paintSurfaceTexture(painter, r, cb->editable ? SurfaceInputs : SurfaceControls, fill, path, 1.0, widget, &pal);
        if (cb->editable) {
            paintWellInnerShadow(painter, r, path, isDark, 1.0);
        } else {
            if (enabled && hoverAmt > 0.02) {
                paintPointerGlow(painter, r, path, widget, pal, hoverAmt, isDark);
            }
            paintSpecularSheen(painter, r, path, cb->state & State_Sunken);
            if (enabled) {
                paintTopInnerHighlight(painter, r, path, isDark);
            }
        }
        m_texture.paintWinterFrostOverlay(painter, r, path, isDark, true, true, false, true);
        painter->setPen(QPen(borderColor(pal, focusAmt, hoverAmt, enabled), focusAmt > 0.2 ? penW * 1.4 : penW));
        painter->drawPath(path);

        const QRect arrowRect = subControlRect(CC_ComboBox, cb, SC_ComboBoxArrow, widget);
        drawArrowGlyph(painter, QRectF(arrowRect), PE_IndicatorArrowDown,
                       enabled ? pal.color(QPalette::ButtonText) : pal.color(QPalette::Disabled, QPalette::ButtonText));
        painter->restore();
        return;
    }

    case CC_SpinBox: {
        const auto *sb = qstyleoption_cast<const QStyleOptionSpinBox *>(option);
        if (!sb) break;
        const QRectF r = TextureEngine::snappedRect(QRectF(sb->rect).adjusted(1.0, 1.0, -1.0, -1.0), painter);
        const QPainterPath path = roundedRectPath(r, radius);
        const qreal hoverAmt = m_animator.hoverProgress(widget, enabled && (sb->state & State_MouseOver));
        const qreal focusAmt = m_animator.focusProgress(widget, enabled && (sb->state & State_HasFocus));

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        paintFocusHalo(painter, path, pal, focusAmt, penW);
        const QColor baseFill = enabled ? pal.color(QPalette::Base) : mix(pal.color(QPalette::Base), pal.color(QPalette::Window), 0.45);
        painter->fillPath(path, baseFill);
        m_texture.paintSurfaceTexture(painter, r, SurfaceInputs, baseFill, path, 0.65, widget, &pal);

        const QRect upRect = subControlRect(CC_SpinBox, sb, SC_SpinBoxUp, widget);
        const QRect downRect = subControlRect(CC_SpinBox, sb, SC_SpinBoxDown, widget);
        const QColor arrowCol = enabled ? pal.color(QPalette::ButtonText) : pal.color(QPalette::Disabled, QPalette::ButtonText);

        painter->setClipPath(path);
        const QRect stepBand = upRect.united(downRect);
        painter->fillRect(stepBand, pal.color(QPalette::Button));
        m_texture.paintSurfaceTexture(painter, QRectF(stepBand), SurfaceControls, pal.color(QPalette::Button), path, 1.0, widget, &pal);
        painter->setClipping(false);

        m_texture.paintWinterFrostOverlay(painter, r, path, isDark, true, true, false, true);
        painter->setPen(QPen(borderColor(pal, focusAmt, hoverAmt, enabled), focusAmt > 0.2 ? penW * 1.4 : penW));
        painter->drawPath(path);

        drawArrowGlyph(painter, QRectF(upRect), PE_IndicatorSpinUp, arrowCol);
        drawArrowGlyph(painter, QRectF(downRect), PE_IndicatorSpinDown, arrowCol);
        painter->restore();
        return;
    }

    case CC_GroupBox: {
        const auto *gb = qstyleoption_cast<const QStyleOptionGroupBox *>(option);
        if (!gb) break;
        const QRect frameRect = subControlRect(CC_GroupBox, gb, SC_GroupBoxFrame, widget);
        const QRect labelRect = subControlRect(CC_GroupBox, gb, SC_GroupBoxLabel, widget);
        const bool hasCheck = (gb->subControls & SC_GroupBoxCheckBox);
        const QRect checkRect = hasCheck ? subControlRect(CC_GroupBox, gb, SC_GroupBoxCheckBox, widget) : QRect();

        // Kute HIG grouped panel: place frame cleanly below header title so borders never cut through text
        QRectF cardRect(frameRect);
        if (!gb->text.isEmpty() || hasCheck) {
            const int headerBottom = hasCheck ? qMax(labelRect.bottom(), checkRect.bottom()) : labelRect.bottom();
            cardRect.setTop(qMax(cardRect.top(), qreal(headerBottom) + 5.0));
        }
        const QRectF fr = TextureEngine::snappedRect(cardRect, painter);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        // HIG v1.2 Axiom 2 (One Plane for Content, No Box Inside Box):
        // Open single-plane grouping with a 1 px border.subtle hairline below the section header.
        QColor ruleCol = borderColor(pal, 0.0, 0.0, enabled);
        if (!m_texture.highContrast()) {
            ruleCol.setAlphaF(isDark ? 0.50 : 0.42);
        }
        painter->setPen(QPen(ruleCol, penW));
        painter->drawLine(QPointF(fr.left(), fr.top()), QPointF(fr.right(), fr.top()));

        if (hasCheck && checkRect.isValid()) {
            QStyleOptionButton chkOpt;
            chkOpt.QStyleOption::operator=(*gb);
            chkOpt.rect = checkRect;
            drawPrimitive(PE_IndicatorCheckBox, &chkOpt, painter, widget);
        }

        if (!gb->text.isEmpty()) {
            // HIG v1.2 type.title.section: 16 px / 1.14x SemiBold (600)
            const qreal gbScale = (m_displayDensity == DisplayDensity::Compact)
                                      ? 1.08
                                      : (m_displayDensity == DisplayDensity::Comfortable ? 1.24 : 1.14);
            const QFont f = swissTypoFont(painter->font(), gbScale, QFont::DemiBold, 99.5);
            painter->setFont(f);
            const QRect wideLabelRect = labelRect.adjusted(0, -3,
                                                           qMax(24, frameRect.right() - labelRect.right()),
                                                           2);
            drawItemText(painter, wideLabelRect,
                         visualAlignment(gb->direction, gb->textAlignment) | Qt::TextShowMnemonic,
                         pal, enabled, gb->text, QPalette::WindowText);
        }
        painter->restore();
        return;
    }

    default:
        break;
    }

    QProxyStyle::drawComplexControl(control, option, painter, widget);
}

int KuteStyle::pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const
{
    const bool compact = (m_displayDensity == DisplayDensity::Compact);
    const bool comfy = (m_displayDensity == DisplayDensity::Comfortable);

    // Kute Laptop HIG (docs/HIG.md): 4 px base grid, spacious default density
    switch (metric) {
    case PM_DefaultFrameWidth:
        return 1;
    case PM_FocusFrameHMargin:
    case PM_FocusFrameVMargin:
        return 2;
    case PM_ScrollBarExtent:
        return m_texture.settings().slimScrollBars ? 12 : 14;
    case PM_ScrollBarSliderMin:
        return 36;
    case PM_ScrollView_ScrollBarSpacing:
        return comfy ? 4 : 2;
    case PM_SliderThickness:
    case PM_SliderLength:
        return compact ? 16 : (comfy ? 22 : 20);
    case PM_ButtonMargin:
        return compact ? 4 : (comfy ? 12 : 8);
    case PM_ButtonShiftHorizontal:
        return 0;
    case PM_ButtonShiftVertical:
        return m_reducedMotion ? 0 : 1;
    case PM_LayoutHorizontalSpacing:
        return compact ? 8 : (comfy ? 16 : 12);
    case PM_LayoutVerticalSpacing:
        return compact ? 8 : (comfy ? 20 : 16);
    case PM_LayoutLeftMargin:
    case PM_LayoutTopMargin:
    case PM_LayoutRightMargin:
    case PM_LayoutBottomMargin:
        return compact ? 12 : (comfy ? 24 : 20);
    case PM_ButtonIconSize:
    case PM_SmallIconSize:
        return 16;
    case PM_ToolBarIconSize:
        return 22;
    case PM_ToolBarFrameWidth:
        return compact ? 2 : 4;
    case PM_ToolBarItemMargin:
        return compact ? 2 : (comfy ? 6 : 4);
    case PM_ToolBarItemSpacing:
        return compact ? 4 : (comfy ? 8 : 6);
    case PM_ToolBarSeparatorExtent:
        return compact ? 10 : (comfy ? 14 : 12);
    case PM_ToolBarHandleExtent:
        return compact ? 8 : (comfy ? 12 : 10);
    case PM_MenuHMargin:
        return comfy ? 6 : 4;
    case PM_MenuVMargin:
        return compact ? 4 : (comfy ? 8 : 6);
    case PM_MenuPanelWidth:
        return 4;
    case PM_MenuButtonIndicator:
        return 14;
    case PM_MenuScrollerHeight:
        return 14;
    case PM_MdiSubWindowFrameWidth:
        return 4;
    case PM_MenuBarHMargin:
        return compact ? 3 : (comfy ? 5 : 4);
    case PM_MenuBarVMargin:
        return compact ? 2 : (comfy ? 4 : 3);
    case PM_MenuBarItemSpacing:
        return compact ? 1 : (comfy ? 3 : 2);
    case PM_MenuBarPanelWidth:
        return 1;
    case PM_CheckBoxLabelSpacing:
    case PM_RadioButtonLabelSpacing:
        return compact ? 6 : (comfy ? 10 : 8);
    case PM_HeaderMargin:
        return compact ? 4 : (comfy ? 8 : 6);
    case PM_HeaderGripMargin:
        return comfy ? 6 : 4;
    case PM_TabBarTabVSpace:
        return compact ? 4 : (comfy ? 8 : 6);
    case PM_TabBarTabHSpace:
        return compact ? 10 : (comfy ? 16 : 12);
    case PM_TabBarBaseHeight:
        return compact ? 2 : (comfy ? 4 : 3);
    case PM_TabBarBaseOverlap:
        return 0;
    case PM_TabCloseIndicatorWidth:
    case PM_TabCloseIndicatorHeight:
        return compact ? 16 : 18;
    case PM_IndicatorWidth:
    case PM_IndicatorHeight:
    case PM_ExclusiveIndicatorWidth:
    case PM_ExclusiveIndicatorHeight:
        return compact ? 16 : (comfy ? 22 : 20);
    case PM_DialogButtonsSeparator:
        return compact ? 8 : (comfy ? 16 : 12);
    case PM_DialogButtonsButtonHeight:
        return compact ? 28 : (comfy ? 40 : 36);
    case PM_DialogButtonsButtonWidth:
        return compact ? 72 : (comfy ? 96 : 88);
    case PM_DockWidgetTitleMargin:
        return compact ? 4 : (comfy ? 8 : 6);
    case PM_DockWidgetFrameWidth:
        return 0;
    case PM_SpinBoxFrameWidth:
    case PM_ComboBoxFrameWidth:
        return 2;
    case PM_TitleBarHeight:
        return compact ? 28 : (comfy ? 36 : 32);
    case PM_ProgressBarChunkWidth:
        return 4;
    case PM_SplitterWidth:
        return compact ? 6 : 8;
    default:
        break;
    }
    return QProxyStyle::pixelMetric(metric, option, widget);
}

int KuteStyle::layoutSpacing(QSizePolicy::ControlType control1,
                             QSizePolicy::ControlType control2,
                             Qt::Orientation orientation,
                             const QStyleOption *option,
                             const QWidget *widget) const
{
    Q_UNUSED(option);
    Q_UNUSED(widget);
    const bool compact = (m_displayDensity == DisplayDensity::Compact);
    const bool comfy = (m_displayDensity == DisplayDensity::Comfortable);
    const int tight = compact ? 4 : (comfy ? 8 : 6);
    const int normal = compact ? 6 : (comfy ? 12 : 8);
    const int wide = compact ? 12 : (comfy ? 20 : 16);

    // Proximity grouping (Kute Laptop HIG):
    // 1. Separate distinct GroupBoxes/TabWidgets generously
    const bool isContainer1 = (control1 == QSizePolicy::GroupBox || control1 == QSizePolicy::TabWidget);
    const bool isContainer2 = (control2 == QSizePolicy::GroupBox || control2 == QSizePolicy::TabWidget);
    if (isContainer1 || isContainer2) {
        return wide;
    }

    // 2. Pair labels tightly with their associated input control
    if (control1 == QSizePolicy::Label && control2 != QSizePolicy::Label) {
        return orientation == Qt::Horizontal ? normal : tight;
    }

    // 3. Companion LineEdit + PushButton (e.g. search bar / "..." browse button)
    if ((control1 == QSizePolicy::LineEdit && control2 == QSizePolicy::PushButton)
        || (control1 == QSizePolicy::PushButton && control2 == QSizePolicy::LineEdit)) {
        return tight;
    }

    // 4. Stacked checkboxes / radio buttons stay close vertically
    if (orientation == Qt::Vertical
        && (control1 == QSizePolicy::CheckBox || control1 == QSizePolicy::RadioButton)
        && control1 == control2) {
        return tight;
    }

    return normal;
}

int KuteStyle::styleHint(StyleHint hint,
                         const QStyleOption *option,
                         const QWidget *widget,
                         QStyleHintReturn *returnData) const
{
    switch (hint) {
    case SH_ScrollBar_Transient:
        return 0;
    case SH_ItemView_ActivateItemOnSingleClick:
        return m_singleClick ? 1 : 0;
    case SH_ItemView_ShowDecorationSelected:
        return 1;
    case SH_Slider_AbsoluteSetButtons:
        return int(Qt::LeftButton | Qt::MiddleButton);
    case SH_Slider_PageSetButtons:
        return int(Qt::RightButton);
    case SH_Menu_SloppySubMenus:
        return 1;
    case SH_MenuBar_MouseTracking:
        return 1;
    case SH_Menu_SubMenuPopupDelay:
        return 96;
    case SH_Menu_MouseTracking:
        return 1;
    case SH_ToolTip_WakeUpDelay:
        return 420;
    case SH_Widget_Animation_Duration:
        return m_reducedMotion ? 0 : m_texture.settings().animationDurationMs;
    case SH_FocusFrame_AboveWidget:
        return 1;
    case SH_EtchDisabledText:
        return 0;
    case SH_DialogButtonBox_ButtonsHaveIcons:
        return 1;
    default:
        break;
    }
    return QProxyStyle::styleHint(hint, option, widget, returnData);
}

QSize KuteStyle::sizeFromContents(ContentsType type,
                                  const QStyleOption *option,
                                  const QSize &size,
                                  const QWidget *widget) const
{
    const bool compact = (m_displayDensity == DisplayDensity::Compact);
    const bool comfy = (m_displayDensity == DisplayDensity::Comfortable);
    const int minCtrlH = compact ? 28 : (comfy ? 40 : 36);
    const int minBtnW = compact ? 72 : (comfy ? 96 : 88);
    const int minMenuH = compact ? 26 : (comfy ? 40 : 36);

    QSize sz = QProxyStyle::sizeFromContents(type, option, size, widget);
    if (type == CT_PushButton) {
        if (const auto *btn = qstyleoption_cast<const QStyleOptionButton *>(option)) {
            const QString cleanText = btn->text.trimmed();
            const bool isCompactSymbol = cleanText.isEmpty()
                                         || cleanText == QStringLiteral("...")
                                         || cleanText.size() <= 2;
            if (isCompactSymbol) {
                const int m = pixelMetric(PM_ButtonMargin, option, widget);
                int w = size.width() + m * 2;
                if (btn->features & QStyleOptionButton::HasMenu) {
                    w += pixelMetric(PM_MenuButtonIndicator, option, widget);
                }
                sz.setWidth(qMax(w, minCtrlH));
            } else {
                // Ensure consistent padding without double-adding on top of QProxyStyle's button margin
                const int bPad = compact ? 12 : (comfy ? 20 : 16);
                sz.setWidth(qMax(sz.width(), size.width() + bPad * 2));
                if (!(btn->features & QStyleOptionButton::Flat)) {
                    sz.setWidth(qMax(sz.width(), minBtnW));
                }
            }
        }
        sz.setHeight(qMax(sz.height(), minCtrlH));
    } else if (type == CT_ComboBox || type == CT_LineEdit || type == CT_SpinBox) {
        sz.setHeight(qMax(sz.height(), minCtrlH));
    } else if (type == CT_MenuItem) {
        if (const auto *mi = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
            if (mi->menuItemType != QStyleOptionMenuItem::Separator) {
                sz.setWidth(sz.width() + 8);
                sz.setHeight(qMax(sz.height(), minMenuH));
            }
        }
    } else if (type == CT_MenuBarItem) {
        // Compute from raw content size so we never double-add QProxyStyle's built-in padding
        const int hPad = compact ? 8 : (comfy ? 11 : 9);
        const int vPad = compact ? 3 : (comfy ? 5 : 4);
        sz.setWidth(size.width() + hPad * 2);
        sz.setHeight(qMax(size.height() + vPad * 2, compact ? 24 : (comfy ? 28 : 26)));
    } else if (type == CT_TabBarTab) {
        const int tabPad = compact ? 10 : (comfy ? 14 : 13);
        if (m_tabBarStyle == TabBarStyle::Underline) {
            const qreal pivotScale = compact ? 1.04 : (comfy ? 1.24 : 1.10);
            const QFont baseF = widget ? widget->font() : QApplication::font();
            const QFont pf = swissTypoFont(baseF, pivotScale, QFont::DemiBold, 99.0);
            const QFontMetrics pfm(pf);
            int textW = size.width();
            if (const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option)) {
                if (!tab->text.isEmpty()) {
                    textW = pfm.horizontalAdvance(tab->text);
                    if (!tab->icon.isNull()) {
                        textW += tab->iconSize.width() + 8;
                    }
                    if (tab->rightButtonSize.isValid() && tab->rightButtonSize.width() > 0) {
                        textW += tab->rightButtonSize.width() + 8;
                    }
                }
            }
            const int pivotMinH = compact ? 32 : (comfy ? 48 : 40);
            sz.setWidth(qMax(sz.width(), textW + tabPad * 2));
            sz.setHeight(qMax(qMax(sz.height(), pfm.height() + 14), pivotMinH));
        } else {
            sz.setWidth(qMax(sz.width(), size.width() + tabPad * 2));
            sz.setHeight(qMax(sz.height(), minCtrlH));
        }
    } else if (type == CT_HeaderSection) {
        sz.setHeight(qMax(sz.height(), minMenuH));
    } else if (type == CT_CheckBox || type == CT_RadioButton) {
        const int minTargetH = compact ? 24 : 32;
        sz.setHeight(qMax(sz.height(), minTargetH));
    } else if (type == CT_ItemViewItem) {
        const int minItemH = compact ? 26 : (comfy ? 40 : 36);
        sz.setHeight(qMax(sz.height(), minItemH));
    } else if (type == CT_ProgressBar) {
        if (const auto *pb = qstyleoption_cast<const QStyleOptionProgressBar *>(option)) {
            if (pb->state & State_Horizontal) {
                const int minBarH = pb->textVisible ? (compact ? 18 : (comfy ? 24 : 20))
                                                    : (compact ? 8 : (comfy ? 12 : 10));
                sz.setHeight(qMax(sz.height(), minBarH));
            }
        }
    }
    return sz;
}

QRect KuteStyle::subElementRect(SubElement element,
                                const QStyleOption *option,
                                const QWidget *widget) const
{
    QRect r = QProxyStyle::subElementRect(element, option, widget);
    if (!option || hasCustomStyleSheet(widget)) {
        return r;
    }
    const bool compact = (m_displayDensity == DisplayDensity::Compact);
    const bool comfy = (m_displayDensity == DisplayDensity::Comfortable);
    switch (element) {
    case SE_LineEditContents: {
        const auto *fopt = qstyleoption_cast<const QStyleOptionFrame *>(option);
        const bool isFramed = (!fopt || fopt->lineWidth > 0);
        const int extraPad = compact ? 2 : (comfy ? 5 : 4);
        // Inset relative to QProxyStyle's rect (never option->rect) so embedded
        // QLineEdit actions, spinbox steppers, and combo buttons are never overlapped.
        if (isFramed && r.width() > extraPad * 4) {
            r.adjust(extraPad, 0, -extraPad, 0);
        }
        return r;
    }
    case SE_TabWidgetTabContents: {
        // Inset relative to QProxyStyle's native rect (preserving 4-orientation tab bar clearance)
        // so content and scrollbars never press directly against the tab pane border.
        const int pad = compact ? 4 : (comfy ? 8 : 6);
        if (r.width() > pad * 2 + 8 && r.height() > pad * 2 + 8) {
            r.adjust(pad, pad, -pad, -pad);
        }
        return r;
    }
    case SE_ProgressBarGroove:
    case SE_ProgressBarContents: {
        if (const auto *pb = qstyleoption_cast<const QStyleOptionProgressBar *>(option)) {
            if ((pb->state & State_Horizontal) && pb->textVisible && !pb->text.isEmpty() && pb->rect.height() >= 14) {
                const int gap = compact ? 4 : 8;
                const QRect labelR = QProxyStyle::subElementRect(SE_ProgressBarLabel, option, widget);
                if (labelR.isValid() && !labelR.intersects(r) && r.width() > gap * 3) {
                    if (pb->direction == Qt::RightToLeft) {
                        r.adjust(gap, 0, 0, 0);
                    } else {
                        r.adjust(0, 0, -gap, 0);
                    }
                }
            }
        }
        return r;
    }
    case SE_CheckBoxContents:
    case SE_RadioButtonContents:
        if (r.width() < 0) {
            r.setWidth(0);
        }
        return r;
    default:
        // Delegate SE_PushButtonContents and all remaining elements to QProxyStyle so every
        // Qt app (narrow icon buttons, RTL, custom widgets) uses exact native Qt metrics.
        return r;
    }
}

QPixmap KuteStyle::generatedIconPixmap(QIcon::Mode iconMode,
                                       const QPixmap &pixmap,
                                       const QStyleOption *opt) const
{
    if (pixmap.isNull()) {
        return pixmap;
    }

    // Never wash out or brighten icons on hover (QIcon::Active); container pills convey hover state
    if (iconMode == QIcon::Normal || iconMode == QIcon::Active) {
        return pixmap;
    }

    QImage img = pixmap.toImage().convertToFormat(QImage::Format_ARGB32);
    if (iconMode == QIcon::Disabled) {
        for (int y = 0; y < img.height(); ++y) {
            auto *scan = reinterpret_cast<QRgb *>(img.scanLine(y));
            for (int x = 0; x < img.width(); ++x) {
                const int a = qAlpha(scan[x]);
                if (a == 0) continue;
                const int gray = qGray(scan[x]);
                scan[x] = qRgba(gray, gray, gray, qRound(a * 0.42));
            }
        }
        QPixmap out = QPixmap::fromImage(img);
        out.setDevicePixelRatio(pixmap.devicePixelRatio());
        return out;
    }

    if (iconMode == QIcon::Selected && opt) {
        // Detect if the icon is monochrome/symbolic; recolor only monochrome glyphs to HighlightedText
        // so multicolor app/folder icons stay vibrant while symbolic icons gain crisp contrast on accent fills.
        int maxChroma = 0;
        for (int y = 0; y < img.height(); ++y) {
            const auto *scan = reinterpret_cast<const QRgb *>(img.constScanLine(y));
            for (int x = 0; x < img.width(); ++x) {
                if (qAlpha(scan[x]) < 48) continue;
                const int r = qRed(scan[x]);
                const int g = qGreen(scan[x]);
                const int b = qBlue(scan[x]);
                const int chroma = qMax(r, qMax(g, b)) - qMin(r, qMin(g, b));
                if (chroma > maxChroma) {
                    maxChroma = chroma;
                }
            }
        }
        if (maxChroma <= 28) {
            const QColor target = opt->palette.color(QPalette::HighlightedText);
            const int tr = target.red();
            const int tg = target.green();
            const int tb = target.blue();
            for (int y = 0; y < img.height(); ++y) {
                auto *scan = reinterpret_cast<QRgb *>(img.scanLine(y));
                for (int x = 0; x < img.width(); ++x) {
                    const int a = qAlpha(scan[x]);
                    if (a == 0) continue;
                    scan[x] = qRgba(tr, tg, tb, a);
                }
            }
            QPixmap out = QPixmap::fromImage(img);
            out.setDevicePixelRatio(pixmap.devicePixelRatio());
            return out;
        }
        return pixmap;
    }

    return QProxyStyle::generatedIconPixmap(iconMode, pixmap, opt);
}

// --- KuteProxyStyle ---

KuteProxyStyle::KuteProxyStyle()
    : QProxyStyle()
{
    Config::registerStyleInstance(this);
    reloadSettings();
}

KuteProxyStyle::~KuteProxyStyle()
{
    Config::unregisterStyleInstance(this);
}

void KuteProxyStyle::reloadSettings()
{
    const ThemeSettings s = Config::load();
    const QString target = s.style.isEmpty() ? QStringLiteral("Kute") : s.style;

    if (target.compare(QStringLiteral("kute-proxy"), Qt::CaseInsensitive) == 0) {
        if (m_activeStyleName != QStringLiteral("Kute")) {
            setBaseStyle(new KuteStyle());
            m_activeStyleName = QStringLiteral("Kute");
        }
        return;
    }

    if (target != m_activeStyleName) {
        QStyle *created = nullptr;
        if (target.compare(QStringLiteral("Kute"), Qt::CaseInsensitive) == 0) {
            created = new KuteStyle();
        } else {
            created = QStyleFactory::create(target);
        }
        if (created) {
            setBaseStyle(created);
            m_activeStyleName = target;
        }
    }
}

} // namespace Kute
