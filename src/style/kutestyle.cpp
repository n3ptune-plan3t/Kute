#include "kutestyle.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QDial>
#include <QDockWidget>
#include <QEvent>
#include <QFrame>
#include <QGroupBox>
#include <QLineEdit>
#include <QLinearGradient>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QPainterPath>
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
#include <QWidget>
#include <QWindow>
#include <cmath>

namespace Kute {

namespace {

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

inline QPainterPath roundedRectPath(const QRectF &r, qreal radius)
{
    QPainterPath path;
    const qreal clamped = qMin(radius, qMin(r.width(), r.height()) * 0.5);
    path.addRoundedRect(r, clamped, clamped);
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

    if (s.customPalette && !s.colorSchemePath.isEmpty()) {
        KdeColorScheme::loadPalette(s.colorSchemePath, &m_decorations);
    } else {
        KdeColorScheme::loadFromKdeGlobals(&m_decorations);
    }

    m_singleClick = KdeColorScheme::kdeSingleClick();
    m_reducedMotion = s.reducedMotion || qFuzzyIsNull(m_decorations.animationDurationFactor);

    const bool allowAnim = s.texture.enableAnimations && !m_reducedMotion;
    m_animator.setEnabled(allowAnim);
    m_animator.setDurationMs(qRound(s.texture.animationDurationMs * m_decorations.animationDurationFactor));
    TextureEngine::clearCache();
}

void KuteStyle::setTextureSettings(const TextureSettings &settings)
{
    m_texture.setSettings(settings);
    m_animator.setEnabled(settings.enableAnimations && !m_reducedMotion);
    m_animator.setDurationMs(settings.animationDurationMs);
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
        return mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), 0.14);
    }
    const bool dark = pal.color(QPalette::Window).lightnessF() < 0.5;
    const qreal baseContrast = qBound(0.08, m_decorations.frameContrast * m_texture.settings().borderContrast, 0.48);
    QColor base = mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), dark ? baseContrast * 0.9 : baseContrast);

    if (hoverAmt > 0.001) {
        const QColor hovCol = m_decorations.hover.isValid() ? m_decorations.hover : accentColor(pal).lighter(115);
        base = mix(base, hovCol, hoverAmt * 0.85);
    }
    if (focusAmt > 0.001) {
        base = mix(base, accentColor(pal), focusAmt);
    }
    return base;
}

void KuteStyle::paintSpecularSheen(QPainter *painter, const QRectF &rect, const QPainterPath &clip, bool sunken) const
{
    const qreal sheen = m_texture.settings().sheenStrength;
    if (sheen <= 0.001 || rect.height() < 4.0) {
        return;
    }
    painter->save();
    painter->setClipPath(clip, Qt::IntersectClip);
    QLinearGradient g(rect.topLeft(), rect.bottomLeft());
    if (sunken) {
        g.setColorAt(0.0, QColor(0, 0, 0, qRound(sheen * 255.0 * 1.4)));
        g.setColorAt(0.45, QColor(0, 0, 0, 0));
        g.setColorAt(1.0, QColor(255, 255, 255, qRound(sheen * 255.0 * 0.4)));
    } else {
        g.setColorAt(0.0, QColor(255, 255, 255, qRound(sheen * 255.0 * 1.3)));
        g.setColorAt(0.5, QColor(255, 255, 255, 0));
        g.setColorAt(1.0, QColor(0, 0, 0, qRound(sheen * 255.0 * 0.85)));
    }
    painter->fillRect(rect, g);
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
        || qobject_cast<QSpinBox *>(widget)
        || qobject_cast<QSlider *>(widget)
        || qobject_cast<QTabBar *>(widget)
        || qobject_cast<QScrollBar *>(widget)
        || qobject_cast<QDial *>(widget)) {
        widget->setAttribute(Qt::WA_Hover, true);
    }

    // Opt menus/tooltips/windows into translucent backdrop + Wayland ext-background-effect-v1 blur,
    // while safely skipping widgets that carry custom QStyleSheetStyle overrides
    if (hasCustomStyleSheet(widget)) {
        return;
    }

    bool wantBlur = false;
    int blurRadius = m_texture.settings().cornerRadius;
    if (m_texture.settings().blurBehindMenus && m_texture.settings().menuOpacity < 0.995) {
        if (qobject_cast<QMenu *>(widget) || widget->inherits("QTipLabel")) {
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
    if (event->type() == QEvent::Show || event->type() == QEvent::WinIdChange) {
        if (auto *widget = qobject_cast<QWidget *>(obj)) {
            syncWindowBlurHints(widget);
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
    const qreal radius = m_texture.settings().cornerRadius;
    const qreal penW = TextureEngine::snappedHairlineWidth(painter, 1.0);

    switch (element) {
    case PE_Widget: {
        if (widget && (widget->autoFillBackground() || widget->isWindow())) {
            const QRectF r(option->rect);
            QColor bg = pal.color(widget->autoFillBackground() ? widget->backgroundRole() : QPalette::Window);
            if (widget->isWindow() && m_texture.settings().blurBehindWindows && widget->testAttribute(Qt::WA_TranslucentBackground)) {
                bg.setAlphaF(m_texture.settings().windowOpacity);
            }
            painter->fillRect(r, bg);
            m_texture.paintSurfaceTexture(painter, r, SurfaceWindow, bg, QPainterPath(), 1.0, widget, &pal);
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
        const QPainterPath path = roundedRectPath(r, radius);

        QColor fill = isDefault && enabled ? mix(pal.color(QPalette::Button), accentColor(pal), 0.28)
                                           : pal.color(QPalette::Button);
        if (sunken) {
            fill = mix(fill, accentColor(pal), 0.24);
        } else if (hoverAmt > 0.001) {
            fill = mix(fill, pal.color(QPalette::ButtonText), 0.07 * hoverAmt);
        } else if (!enabled) {
            fill = mix(fill, pal.color(QPalette::Window), 0.45);
        }

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->fillPath(path, fill);
        m_texture.paintSurfaceTexture(painter, r, SurfaceControls, fill, path, 1.15, widget, &pal);
        paintSpecularSheen(painter, r, path, sunken);

        const QColor border = isDefault && enabled ? accentColor(pal)
                                                   : borderColor(pal, focusAmt, hoverAmt, enabled);
        painter->setPen(QPen(border, focusAmt > 0.2 ? penW * 1.5 : penW));
        painter->setBrush(Qt::NoBrush);
        painter->drawPath(path);
        painter->restore();
        return;
    }

    case PE_PanelButtonTool: {
        const qreal hoverAmt = m_animator.hoverProgress(widget, hovered);
        if (hoverAmt < 0.01 && !sunken && !(option->state & State_Raised)) {
            return;
        }
        const QRectF r = TextureEngine::snappedRect(QRectF(option->rect).adjusted(1.0, 1.0, -1.0, -1.0), painter);
        const QPainterPath path = roundedRectPath(r, qMax(3.0, radius - 1.0));
        QColor fill = pal.color(QPalette::Button);
        if (sunken) {
            fill = mix(fill, accentColor(pal), 0.26);
        } else if (hoverAmt > 0.001) {
            fill = mix(fill, pal.color(QPalette::ButtonText), 0.08 * hoverAmt);
        }

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->fillPath(path, fill);
        m_texture.paintSurfaceTexture(painter, r, SurfaceControls, fill, path, 1.0, widget, &pal);
        paintSpecularSheen(painter, r, path, sunken);
        painter->setPen(QPen(borderColor(pal, focused ? 1.0 : 0.0, hoverAmt, enabled), penW));
        painter->drawPath(path);
        painter->restore();
        return;
    }

    case PE_PanelLineEdit: {
        const qreal hoverAmt = m_animator.hoverProgress(widget, hovered);
        const qreal focusAmt = m_animator.focusProgress(widget, focused);
        const QRectF r = TextureEngine::snappedRect(QRectF(option->rect), painter);
        const QPainterPath path = roundedRectPath(r, qMax(3.0, radius - 1.0));
        const QColor fill = enabled ? pal.color(QPalette::Base)
                                    : mix(pal.color(QPalette::Base), pal.color(QPalette::Window), 0.45);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->fillPath(path, fill);
        m_texture.paintSurfaceTexture(painter, r, SurfaceInputs, fill, path, 0.7, widget, &pal);
        painter->setPen(QPen(borderColor(pal, focusAmt, hoverAmt, enabled), focusAmt > 0.2 ? penW * 1.6 : penW));
        painter->drawPath(path);
        painter->restore();
        return;
    }

    case PE_FrameLineEdit:
    case PE_FrameStatusBarItem:
        // Frameless per KDE HIG (no dated sunken 3D status bar boxes)
        return;

    case PE_Frame:
    case PE_FrameTabWidget:
    case PE_FrameGroupBox: {
        const QRectF r = TextureEngine::snappedRect(QRectF(option->rect), painter);
        const QPainterPath path = roundedRectPath(r, radius);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        if (element == PE_FrameTabWidget) {
            const QColor bg = pal.color(QPalette::Window);
            painter->fillPath(path, bg);
            m_texture.paintSurfaceTexture(painter, r, SurfaceWindow, bg, path, 1.0, widget, &pal);
        }
        painter->setPen(QPen(borderColor(pal, 0.0, 0.0, enabled), penW));
        painter->setBrush(Qt::NoBrush);
        painter->drawPath(path);
        painter->restore();
        return;
    }

    case PE_PanelMenu:
    case PE_PanelTipLabel: {
        const QRectF r = TextureEngine::snappedRect(QRectF(option->rect), painter);
        const QPainterPath path = roundedRectPath(r, radius);
        QColor bg = (element == PE_PanelTipLabel) ? pal.color(QPalette::ToolTipBase) : pal.color(QPalette::Window);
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
        painter->fillPath(path, bg);
        m_texture.paintSurfaceTexture(painter, r, SurfaceMenus, bg, path, 1.15, widget, &pal);
        painter->setPen(QPen(borderColor(pal, 0.0, 0.0, true), penW));
        painter->drawPath(path);
        painter->restore();
        return;
    }

    case PE_PanelToolBar: {
        const QRectF r(option->rect);
        const QColor bg = pal.color(QPalette::Window);
        painter->save();
        painter->fillRect(r, bg);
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
        painter->fillRect(r, bg);
        m_texture.paintSurfaceTexture(painter, r, SurfaceToolbars, bg, QPainterPath(), 0.9, widget, &pal);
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
        QColor dot = mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), 0.32);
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

    case PE_PanelItemViewRow: {
        const auto *vopt = qstyleoption_cast<const QStyleOptionViewItem *>(option);
        if (!vopt) {
            break;
        }
        const bool selected = vopt->state & State_Selected;
        const bool alt = vopt->features & QStyleOptionViewItem::Alternate;
        if (selected) {
            QColor fill = accentColor(pal);
            if (!(vopt->state & State_Active)) {
                fill = mix(fill, pal.color(QPalette::Window), 0.35);
            }
            painter->fillRect(vopt->rect, fill);
        } else if (alt) {
            painter->fillRect(vopt->rect, pal.color(QPalette::AlternateBase));
        }
        return;
    }

    case PE_PanelItemViewItem: {
        const bool selected = option->state & State_Selected;
        if (!selected && !hovered) {
            return;
        }
        const QRectF r = QRectF(option->rect).adjusted(2.0, 1.0, -2.0, -1.0);
        const QPainterPath path = roundedRectPath(r, qMax(3.0, radius - 2.0));
        QColor fill = selected ? accentColor(pal) : mix(pal.color(QPalette::Base), pal.color(QPalette::Text), 0.09);
        if (selected && !(option->state & State_Active)) {
            fill = mix(fill, pal.color(QPalette::Window), 0.35);
        }
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->fillPath(path, fill);
        if (selected) {
            m_texture.paintSurfaceTexture(painter, r, SurfaceControls, fill, path, 0.85, widget, &pal);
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
        const PrimitiveElement dir = open ? PE_IndicatorArrowDown
                                          : (rtl ? PE_IndicatorArrowLeft : PE_IndicatorArrowRight);
        drawArrowGlyph(painter, QRectF(option->rect), dir, pal.color(QPalette::WindowText));
        return;
    }

    case PE_IndicatorCheckBox: {
        const QRectF r = TextureEngine::snappedRect(QRectF(option->rect).adjusted(1.0, 1.0, -1.0, -1.0), painter);
        const QPainterPath path = roundedRectPath(r, qMin(4.0, radius));
        const bool checked = option->state & State_On;
        const bool partial = option->state & State_NoChange;
        const qreal hoverAmt = m_animator.hoverProgress(widget, hovered);
        const QColor acc = accentColor(pal);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        const QColor fill = (checked || partial) ? (enabled ? acc : mix(acc, pal.color(QPalette::Window), 0.5))
                                                 : pal.color(QPalette::Base);
        painter->fillPath(path, fill);
        m_texture.paintSurfaceTexture(painter, r, SurfaceControls, fill, path, 0.7, widget, &pal);
        painter->setPen(QPen((checked || partial) ? acc : borderColor(pal, focused ? 1.0 : 0.0, hoverAmt, enabled),
                             focused ? penW * 1.5 : penW * 1.1));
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
        const QColor acc = accentColor(pal);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setBrush(checked ? acc : pal.color(QPalette::Base));
        painter->setPen(QPen(checked ? acc : borderColor(pal, focused ? 1.0 : 0.0, hoverAmt, enabled),
                             focused ? penW * 1.5 : penW * 1.1));
        painter->drawEllipse(r);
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

    case PE_FrameFocusRect: {
        const QRectF r = TextureEngine::snappedRect(QRectF(option->rect).adjusted(1.0, 1.0, -1.0, -1.0), painter);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        QColor ring = accentColor(pal);
        ring.setAlpha(185);
        painter->setPen(QPen(ring, penW * 1.25, Qt::SolidLine));
        painter->setBrush(Qt::NoBrush);
        painter->drawRoundedRect(r, qMax(2.0, radius - 2.0), qMax(2.0, radius - 2.0));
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
    case CE_ShapedFrame: {
        const auto *fopt = qstyleoption_cast<const QStyleOptionFrame *>(option);
        if (!fopt) {
            break;
        }
        if (fopt->frameShape == QFrame::HLine || fopt->frameShape == QFrame::VLine) {
            const QRectF r(fopt->rect);
            painter->save();
            QColor lineCol = borderColor(pal, 0.0, 0.0, fopt->state & State_Enabled);
            lineCol.setAlphaF(0.75);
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

    case CE_TabBarTabShape: {
        const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option);
        if (!tab) break;
        const bool selected = tab->state & State_Selected;
        const bool hovered = tab->state & State_MouseOver;
        const QRectF r = TextureEngine::snappedRect(QRectF(tab->rect).adjusted(1.0, 2.0, -1.0, selected ? 0.0 : -1.0), painter);
        const QPainterPath path = roundedRectPath(r, qMax(3.0, radius - 1.0));

        QColor fill = selected ? pal.color(QPalette::Base)
                               : (hovered ? mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), 0.06)
                                          : mix(pal.color(QPalette::Window), pal.color(QPalette::Dark), 0.12));

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->fillPath(path, fill);
        m_texture.paintSurfaceTexture(painter, r, SurfaceControls, fill, path, 1.0, widget, &pal);
        painter->setPen(QPen(borderColor(pal, 0.0, hovered ? 1.0 : 0.0, true), penW));
        painter->drawPath(path);

        if (selected) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(accentColor(pal));
            const QRectF bar(r.left() + 4.0, r.top() + 1.0, qMax(0.0, r.width() - 8.0), 2.5);
            painter->drawRoundedRect(bar, 1.25, 1.25);
        }
        painter->restore();
        return;
    }

    case CE_ProgressBarGroove: {
        const QRectF r = TextureEngine::snappedRect(QRectF(option->rect), painter);
        const QPainterPath path = roundedRectPath(r, radius);
        const QColor bg = mix(pal.color(QPalette::Base), pal.color(QPalette::Window), 0.35);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->fillPath(path, bg);
        m_texture.paintSurfaceTexture(painter, r, SurfaceInputs, bg, path, 0.8, widget, &pal);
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

        QRect inner = pb->rect.adjusted(2, 2, -2, -2);
        QRect filled(inner.left(), inner.top(), qRound(inner.width() * frac), inner.height());
        filled = visualRect(pb->direction, inner, filled); // RTL aware
        const QRectF r(filled);
        const QPainterPath path = roundedRectPath(r, qMax(2.0, radius - 1.0));
        const QColor fill = accentColor(pal);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->fillPath(path, fill);
        m_texture.paintSurfaceTexture(painter, r, SurfaceControls, fill, path, 1.25, widget, &pal);
        paintSpecularSheen(painter, r, path, false);
        painter->restore();
        return;
    }

    case CE_HeaderSection: {
        const QRectF r(option->rect);
        const bool hovered = option->state & State_MouseOver;
        QColor fill = mix(pal.color(QPalette::Window), pal.color(QPalette::Button), 0.5);
        if (hovered) {
            fill = mix(fill, pal.color(QPalette::WindowText), 0.06);
        }
        painter->save();
        painter->fillRect(r, fill);
        m_texture.paintSurfaceTexture(painter, r, SurfaceToolbars, fill, QPainterPath(), 1.0, widget, &pal);
        painter->setPen(QPen(borderColor(pal, 0.0, 0.0, true), penW));
        painter->drawLine(r.bottomLeft(), r.bottomRight());
        painter->drawLine(r.topRight(), r.bottomRight());
        painter->restore();
        return;
    }

    case CE_MenuBarEmptyArea: {
        const QRectF r(option->rect);
        const QColor bg = pal.color(QPalette::Window);
        painter->fillRect(r, bg);
        m_texture.paintSurfaceTexture(painter, r, SurfaceToolbars, bg, QPainterPath(), 1.0, widget, &pal);
        return;
    }

    case CE_MenuBarItem: {
        const auto *mi = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
        if (!mi) break;
        const bool active = (mi->state & State_Selected) && (mi->state & State_Enabled);
        const bool sunken = active && (mi->state & State_Sunken);
        if (active) {
            const QRectF r = QRectF(mi->rect).adjusted(2.0, 2.0, -2.0, -2.0);
            const QPainterPath path = roundedRectPath(r, qMax(3.0, radius - 2.0));
            const QColor fill = sunken ? accentColor(pal)
                                       : mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), 0.12);
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            painter->fillPath(path, fill);
            m_texture.paintSurfaceTexture(painter, r, SurfaceMenus, fill, path, 0.8, widget, &pal);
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
        if (mi->menuItemType == QStyleOptionMenuItem::Separator) {
            const qreal y = mi->rect.center().y() + 0.5;
            painter->save();
            painter->setPen(QPen(borderColor(pal, 0.0, 0.0, true), penW));
            painter->drawLine(QPointF(mi->rect.left() + 8.0, y), QPointF(mi->rect.right() - 8.0, y));
            painter->restore();
            return;
        }
        if ((mi->state & State_Selected) && (mi->state & State_Enabled)) {
            const QRectF r = QRectF(mi->rect).adjusted(3.0, 1.0, -3.0, -1.0);
            const QPainterPath path = roundedRectPath(r, qMax(3.0, radius - 2.0));
            const QColor hl = accentColor(pal);
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            painter->fillPath(path, hl);
            m_texture.paintSurfaceTexture(painter, r, SurfaceMenus, hl, path, 0.9, widget, &pal);
            painter->restore();
        }
        QStyleOptionMenuItem copy(*mi);
        if ((mi->state & State_Selected) && (mi->state & State_Enabled)) {
            copy.palette.setColor(QPalette::Highlight, Qt::transparent);
        }
        QProxyStyle::drawControl(element, &copy, painter, widget);
        return;
    }

    case CE_Splitter: {
        const QRectF r(option->rect);
        const bool horiz = option->state & State_Horizontal;
        const QColor dot = mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText),
                               (option->state & State_MouseOver) ? 0.50 : 0.26);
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

    case CE_HeaderEmptyArea: {
        const QRectF r(option->rect);
        const bool isHovered = (option->state & State_Enabled) && (option->state & State_MouseOver);
        const bool isSunken = option->state & State_Sunken;
        QColor bg = mix(pal.color(QPalette::Window), pal.color(QPalette::Button), 0.55);
        if (isSunken) {
            bg = mix(bg, accentColor(pal), 0.18);
        } else if (isHovered && element == CE_HeaderSection) {
            bg = mix(bg, pal.color(QPalette::WindowText), 0.06);
        }
        painter->save();
        painter->fillRect(r, bg);
        m_texture.paintSurfaceTexture(painter, r, SurfaceToolbars, bg, QPainterPath(), 0.85, widget, &pal);
        painter->setPen(QPen(borderColor(pal, 0.0, isHovered ? 0.5 : 0.0, true), penW));
        painter->drawLine(r.bottomLeft(), r.bottomRight());
        if (element == CE_HeaderSection) {
            const qreal edgeX = (option->direction == Qt::RightToLeft) ? r.left() : r.right();
            painter->drawLine(QPointF(edgeX, r.top() + 4.0), QPointF(edgeX, r.bottom() - 4.0));
        }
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
            const QPainterPath path = roundedRectPath(r, qMax(3.0, radius - 1.0));

            QColor fill = pal.color(QPalette::Button);
            if (sunken) {
                fill = mix(fill, accentColor(pal), 0.24);
            } else if (hoverAmt > 0.001) {
                fill = mix(fill, pal.color(QPalette::ButtonText), 0.08 * hoverAmt);
            }

            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            painter->fillPath(path, fill);
            m_texture.paintSurfaceTexture(painter, r, SurfaceControls, fill, path, 1.0, widget, &pal);
            paintSpecularSheen(painter, r, path, sunken);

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

        // Draw tool button label (icon + text) inside main button rect
        QStyleOptionToolButton labelOpt = *tb;
        labelOpt.rect = hasSplitMenu ? buttonRect : tb->rect;
        if (hasPopupArrow) {
            labelOpt.rect.adjust(0, 0, -10, 0);
        }
        drawControl(CE_ToolButtonLabel, &labelOpt, painter, widget);

        // Draw split dropdown or popup indicator arrow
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
            track = QRectF(grooveRect.left(), grooveRect.center().y() - 2.5, grooveRect.width(), 5.0);
        } else {
            track = QRectF(grooveRect.center().x() - 2.5, grooveRect.top(), 5.0, grooveRect.height());
        }
        const QColor trackBg = mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), 0.16);
        painter->setPen(Qt::NoPen);
        painter->setBrush(trackBg);
        painter->drawRoundedRect(track, 2.5, 2.5);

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
        painter->setBrush(enabled ? accentColor(pal) : mix(accentColor(pal), pal.color(QPalette::Window), 0.5));
        painter->drawRoundedRect(filled, 2.5, 2.5);

        const QRectF h = QRectF(handleRect).adjusted(1.5, 1.5, -1.5, -1.5);
        QPainterPath hPath;
        hPath.addEllipse(h);
        const bool hHover = enabled && (sl->activeSubControls & SC_SliderHandle) && (sl->state & State_MouseOver);
        const qreal hoverAmt = m_animator.hoverProgress(widget, hHover);
        const QColor hFill = pal.color(QPalette::Button);
        painter->fillPath(hPath, hFill);
        m_texture.paintSurfaceTexture(painter, h, SurfaceControls, hFill, hPath, 1.0, widget, &pal);
        paintSpecularSheen(painter, h, hPath, false);
        painter->setPen(QPen(borderColor(pal, (sl->state & State_HasFocus) ? 1.0 : 0.0, hoverAmt, enabled), penW * 1.25));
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
        m_texture.paintSurfaceTexture(painter, circle, SurfaceControls, fill, path, 1.1, widget, &pal);
        paintSpecularSheen(painter, circle, path, false);
        painter->setPen(QPen(borderColor(pal, (sl->state & State_HasFocus) ? 1.0 : 0.0, 0.0, enabled), penW));
        painter->drawPath(path);

        // Accent arc + indicator notch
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
        if (!m_texture.settings().slimScrollBars) {
            break;
        }
        const auto *sb = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (!sb) break;

        const QRect sliderRect = subControlRect(CC_ScrollBar, sb, SC_ScrollBarSlider, widget);
        const bool horiz = (sb->orientation == Qt::Horizontal);
        const bool hover = (sb->activeSubControls & SC_ScrollBarSlider) && (sb->state & State_MouseOver);
        const bool sunken = sb->state & State_Sunken;

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->fillRect(sb->rect, pal.color(QPalette::Window));

        QRectF thumb(sliderRect);
        const qreal inset = (hover || sunken) ? 2.0 : 3.5;
        if (horiz) {
            thumb.adjust(2.0, inset, -2.0, -inset);
        } else {
            thumb.adjust(inset, 2.0, -inset, -2.0);
        }

        QColor thumbCol = mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText),
                              sunken ? 0.55 : (hover ? 0.42 : 0.25));
        if (sunken) {
            thumbCol = mix(thumbCol, accentColor(pal), 0.45);
        }
        painter->setPen(Qt::NoPen);
        painter->setBrush(thumbCol);
        const qreal r = qMin(thumb.width(), thumb.height()) * 0.5;
        painter->drawRoundedRect(thumb, r, r);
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
        painter->fillPath(path, fill);
        m_texture.paintSurfaceTexture(painter, r, cb->editable ? SurfaceInputs : SurfaceControls, fill, path, 1.0, widget, &pal);
        if (!cb->editable) {
            paintSpecularSheen(painter, r, path, cb->state & State_Sunken);
        }
        painter->setPen(QPen(borderColor(pal, focusAmt, hoverAmt, enabled), focusAmt > 0.2 ? penW * 1.5 : penW));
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
        const QColor baseFill = enabled ? pal.color(QPalette::Base) : mix(pal.color(QPalette::Base), pal.color(QPalette::Window), 0.45);
        painter->fillPath(path, baseFill);
        m_texture.paintSurfaceTexture(painter, r, SurfaceInputs, baseFill, path, 0.7, widget, &pal);

        const QRect upRect = subControlRect(CC_SpinBox, sb, SC_SpinBoxUp, widget);
        const QRect downRect = subControlRect(CC_SpinBox, sb, SC_SpinBoxDown, widget);
        const QColor arrowCol = enabled ? pal.color(QPalette::ButtonText) : pal.color(QPalette::Disabled, QPalette::ButtonText);

        painter->setClipPath(path);
        const QRect stepBand = upRect.united(downRect);
        painter->fillRect(stepBand, pal.color(QPalette::Button));
        m_texture.paintSurfaceTexture(painter, QRectF(stepBand), SurfaceControls, pal.color(QPalette::Button), path, 1.0, widget, &pal);
        painter->setClipping(false);

        painter->setPen(QPen(borderColor(pal, focusAmt, hoverAmt, enabled), focusAmt > 0.2 ? penW * 1.5 : penW));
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
        const QRectF fr = TextureEngine::snappedRect(QRectF(frameRect), painter);
        const QPainterPath path = roundedRectPath(fr, radius);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        const QColor cardBg = mix(pal.color(QPalette::Window), pal.color(QPalette::Button), 0.22);
        painter->fillPath(path, cardBg);
        m_texture.paintSurfaceTexture(painter, fr, SurfaceWindow, cardBg, path, 1.05, widget, &pal);
        painter->setPen(QPen(borderColor(pal, 0.0, 0.0, enabled), penW));
        painter->drawPath(path);

        if (!gb->text.isEmpty()) {
            QFont f = painter->font();
            f.setBold(true);
            painter->setFont(f);
            const QRect wideLabelRect = labelRect.adjusted(0, 0, qMax(24, frameRect.right() - labelRect.right()), 0);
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
    switch (metric) {
    case PM_ScrollBarExtent:
        return m_texture.settings().slimScrollBars ? 12 : 16;
    case PM_SliderThickness:
    case PM_SliderLength:
        return 18;
    case PM_ButtonMargin:
        return 6;
    case PM_LayoutHorizontalSpacing:
    case PM_LayoutVerticalSpacing:
        return 8;
    case PM_LayoutLeftMargin:
    case PM_LayoutTopMargin:
    case PM_LayoutRightMargin:
    case PM_LayoutBottomMargin:
        return 10;
    case PM_ButtonIconSize:
    case PM_SmallIconSize:
        return 16;
    case PM_ToolBarIconSize:
        return 22;
    case PM_MenuHMargin:
    case PM_MenuVMargin:
        return 4;
    case PM_MenuButtonIndicator:
        return 14;
    case PM_TabBarTabVSpace:
        return 10;
    case PM_TabBarTabHSpace:
        return 18;
    case PM_IndicatorWidth:
    case PM_IndicatorHeight:
    case PM_ExclusiveIndicatorWidth:
    case PM_ExclusiveIndicatorHeight:
        return 18;
    case PM_MenuPanelWidth:
        return 4;
    case PM_SplitterWidth:
        return 5;
    default:
        break;
    }
    return QProxyStyle::pixelMetric(metric, option, widget);
}

int KuteStyle::styleHint(StyleHint hint,
                         const QStyleOption *option,
                         const QWidget *widget,
                         QStyleHintReturn *returnData) const
{
    switch (hint) {
    case SH_ScrollBar_Transient:
        return m_texture.settings().slimScrollBars ? 1 : 0;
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
    QSize sz = QProxyStyle::sizeFromContents(type, option, size, widget);
    if (type == CT_PushButton) {
        sz.setHeight(qMax(sz.height(), 32));
        sz.setWidth(sz.width() + 10);
        if (const auto *btn = qstyleoption_cast<const QStyleOptionButton *>(option)) {
            if (!btn->text.isEmpty() && !(btn->features & QStyleOptionButton::Flat)) {
                sz.setWidth(qMax(sz.width(), 80));
            }
        }
    } else if (type == CT_ComboBox || type == CT_LineEdit || type == CT_SpinBox) {
        sz.setHeight(qMax(sz.height(), 32));
    } else if (type == CT_MenuItem) {
        if (const auto *mi = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
            if (mi->menuItemType != QStyleOptionMenuItem::Separator) {
                sz.setHeight(qMax(sz.height(), 28));
            }
        }
    }
    return sz;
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
