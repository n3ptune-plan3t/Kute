#include "kutedecoration.h"
#include "kdecolorscheme.h"

#include <QCursor>
#include <QGuiApplication>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QStyleHints>
#include <QWindow>

#include <QtWaylandClient/private/qwaylandinputdevice_p.h>
#include <QtWaylandClient/private/qwaylandwindow_p.h>

namespace Kute {

namespace {
constexpr int kTitleBarHeight = 32;
constexpr int kBorderWidth = 2;
constexpr qreal kButtonSize = 22.0;
constexpr qreal kButtonSpacing = 6.0;
constexpr qreal kButtonMarginRight = 8.0;

template <typename Window, typename Device>
void setResizeCursor(Window *window, Device *device, Qt::CursorShape shape)
{
    const QCursor cursor(shape);
    if constexpr (requires { window->applyCursor(device, cursor); }) {
        window->applyCursor(device, cursor);
    } else if constexpr (requires { window->setMouseCursor(device, cursor); }) {
        window->setMouseCursor(device, cursor);
    } else if constexpr (requires { window->setMouseCursor(device, shape); }) {
        window->setMouseCursor(device, shape);
    }
}

template <typename Window, typename Device>
void restoreResizeCursor(Window *window, Device *device)
{
    if constexpr (requires { window->restoreMouseCursor(device); }) {
        window->restoreMouseCursor(device);
    } else if constexpr (requires { window->applyCursor(device, QCursor(Qt::ArrowCursor)); }) {
        window->applyCursor(device, QCursor(Qt::ArrowCursor));
    }
}

template <typename Decoration, typename Device>
void triggerWindowMenu(Decoration *deco, Device *device, const QPointF &local)
{
    if constexpr (requires { deco->showWindowMenu(device, local); }) {
        deco->showWindowMenu(device, local);
    } else if constexpr (requires { deco->showWindowMenu(device); }) {
        deco->showWindowMenu(device);
    }
}
} // namespace

KuteWaylandDecoration::KuteWaylandDecoration()
{
    Config::registerStyleInstance(this);
    reloadSettings();
}

KuteWaylandDecoration::~KuteWaylandDecoration()
{
    Config::unregisterStyleInstance(this);
}

void KuteWaylandDecoration::reloadSettings()
{
    m_settings = Config::loadForApplication(QGuiApplication::applicationName());
    m_textureEngine.setSettings(m_settings.texture);

    if (m_settings.customPalette && !m_settings.colorSchemePath.isEmpty()) {
        if (const auto pal = KdeColorScheme::loadPalette(m_settings.colorSchemePath)) {
            m_palette = *pal;
        }
    } else if (const auto pal = KdeColorScheme::loadFromKdeGlobals()) {
        m_palette = *pal;
    } else {
        m_palette = QGuiApplication::palette();
    }

    if (waylandWindow()) {
        waylandWindow()->requestUpdate();
    }
}

bool KuteWaylandDecoration::isMaximized() const
{
    return waylandWindow() && (waylandWindow()->windowStates() & Qt::WindowMaximized);
}

bool KuteWaylandDecoration::hasCloseButton() const
{
    if (!waylandWindow() || !waylandWindow()->window()) {
        return true;
    }
    const Qt::WindowFlags f = waylandWindow()->window()->flags();
    return !(f & Qt::CustomizeWindowHint) || (f & Qt::WindowCloseButtonHint);
}

bool KuteWaylandDecoration::hasMaximizeButton() const
{
    if (!waylandWindow() || !waylandWindow()->window()) {
        return true;
    }
    const Qt::WindowFlags f = waylandWindow()->window()->flags();
    if (f & Qt::CustomizeWindowHint) {
        return f & Qt::WindowMaximizeButtonHint;
    }
    return (f & Qt::WindowType_Mask) != Qt::Dialog;
}

bool KuteWaylandDecoration::hasMinimizeButton() const
{
    if (!waylandWindow() || !waylandWindow()->window()) {
        return true;
    }
    const Qt::WindowFlags f = waylandWindow()->window()->flags();
    if (f & Qt::CustomizeWindowHint) {
        return f & Qt::WindowMinimizeButtonHint;
    }
    return (f & Qt::WindowType_Mask) != Qt::Dialog;
}

QMargins KuteWaylandDecoration::margins(MarginsType marginsType) const
{
    if (marginsType == ShadowsOnly) {
        return QMargins(0, 0, 0, 0);
    }
    if (waylandWindow() && (waylandWindow()->windowStates() & Qt::WindowFullScreen)) {
        return QMargins(0, 0, 0, 0);
    }
    const int border = isMaximized() ? 0 : kBorderWidth;
    return QMargins(border, kTitleBarHeight, border, border);
}

QRectF KuteWaylandDecoration::closeButtonRect() const
{
    if (!hasCloseButton()) {
        return QRectF();
    }
    const int border = isMaximized() ? 0 : kBorderWidth;
    const qreal w = waylandWindow()->windowContentGeometry().width();
    const qreal y = (kTitleBarHeight - kButtonSize) * 0.5;
    return QRectF(w - border - kButtonMarginRight - kButtonSize, y, kButtonSize, kButtonSize);
}

QRectF KuteWaylandDecoration::maximizeButtonRect() const
{
    if (!hasMaximizeButton()) {
        return QRectF();
    }
    const QRectF closeR = closeButtonRect();
    if (closeR.isValid()) {
        return closeR.translated(-(kButtonSize + kButtonSpacing), 0.0);
    }
    const int border = isMaximized() ? 0 : kBorderWidth;
    const qreal w = waylandWindow()->windowContentGeometry().width();
    const qreal y = (kTitleBarHeight - kButtonSize) * 0.5;
    return QRectF(w - border - kButtonMarginRight - kButtonSize, y, kButtonSize, kButtonSize);
}

QRectF KuteWaylandDecoration::minimizeButtonRect() const
{
    if (!hasMinimizeButton()) {
        return QRectF();
    }
    const QRectF maxR = maximizeButtonRect();
    if (maxR.isValid()) {
        return maxR.translated(-(kButtonSize + kButtonSpacing), 0.0);
    }
    const QRectF closeR = closeButtonRect();
    if (closeR.isValid()) {
        return closeR.translated(-(kButtonSize + kButtonSpacing), 0.0);
    }
    const int border = isMaximized() ? 0 : kBorderWidth;
    const qreal w = waylandWindow()->windowContentGeometry().width();
    const qreal y = (kTitleBarHeight - kButtonSize) * 0.5;
    return QRectF(w - border - kButtonMarginRight - kButtonSize, y, kButtonSize, kButtonSize);
}

qreal KuteWaylandDecoration::buttonsLeftEdge() const
{
    const qreal w = waylandWindow()->windowContentGeometry().width();
    qreal left = w - kButtonMarginRight;
    if (const QRectF r = closeButtonRect(); r.isValid()) left = qMin(left, r.left());
    if (const QRectF r = maximizeButtonRect(); r.isValid()) left = qMin(left, r.left());
    if (const QRectF r = minimizeButtonRect(); r.isValid()) left = qMin(left, r.left());
    return left;
}

KuteWaylandDecoration::Button KuteWaylandDecoration::buttonAt(const QPointF &pos) const
{
    if (closeButtonRect().contains(pos)) {
        return Button::Close;
    }
    if (maximizeButtonRect().contains(pos)) {
        return Button::Maximize;
    }
    if (minimizeButtonRect().contains(pos)) {
        return Button::Minimize;
    }
    return Button::None;
}

void KuteWaylandDecoration::paint(QPaintDevice *device)
{
    if (!waylandWindow() || (waylandWindow()->windowStates() & Qt::WindowFullScreen)) {
        return;
    }

    const bool active = waylandWindow()->window()->isActive();
    const bool maxState = isMaximized();
    const int border = maxState ? 0 : kBorderWidth;
    const QRect surfaceRect(QPoint(0, 0), waylandWindow()->windowContentGeometry().size());
    const QRectF titleRect(0.0, 0.0, surfaceRect.width(), kTitleBarHeight);

    const QColor baseBg = m_palette.color(active ? QPalette::Active : QPalette::Inactive, QPalette::Window);
    const QColor titleBg = active ? baseBg.lighter(108) : baseBg.darker(104);
    const QColor fg = m_palette.color(active ? QPalette::Active : QPalette::Inactive, QPalette::WindowText);
    const QColor accent = m_palette.color(QPalette::Active, QPalette::Highlight);
    const qreal radius = maxState ? 0.0 : qMin<qreal>(m_settings.texture.cornerRadius, 10.0);

    QPainter p(device);
    p.setRenderHint(QPainter::Antialiasing, true);

    // Outer frame fill
    QPainterPath framePath;
    if (radius > 0.5) {
        framePath.addRoundedRect(QRectF(surfaceRect).adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);
    } else {
        framePath.addRect(QRectF(surfaceRect));
    }
    p.fillPath(framePath, baseBg);

    // Titlebar surface + subtle sheen + Kute texture
    QPainterPath titlePath;
    if (radius > 0.5) {
        titlePath.addRoundedRect(titleRect, radius, radius);
    } else {
        titlePath.addRect(titleRect);
    }
    QLinearGradient grad(titleRect.topLeft(), titleRect.bottomLeft());
    grad.setColorAt(0.0, titleBg.lighter(106));
    grad.setColorAt(1.0, titleBg);
    p.fillPath(titlePath, grad);

    m_textureEngine.paintSurfaceTexture(&p, titleRect, SurfaceWindow, titleBg, titlePath, 1.0, nullptr, &m_palette);

    // Crisp hairline separator below titlebar & outer border
    const qreal hairline = TextureEngine::snappedHairlineWidth(&p, 1.0);
    QColor borderCol = fg;
    borderCol.setAlphaF(active ? 0.24 : 0.14);
    p.setPen(QPen(borderCol, hairline));
    p.setBrush(Qt::NoBrush);
    if (!maxState) {
        p.drawPath(framePath);
    }
    p.drawLine(QPointF(border, kTitleBarHeight - hairline * 0.5),
               QPointF(surfaceRect.width() - border, kTitleBarHeight - hairline * 0.5));

    // Title text
    QFont titleFont = QGuiApplication::font();
    if (!m_settings.titleBarFont.isEmpty()) {
        titleFont.fromString(m_settings.titleBarFont);
    } else {
        titleFont.setWeight(QFont::DemiBold);
    }
    p.setFont(titleFont);
    p.setPen(fg);
    const QString title = waylandWindow()->window()->title();
    const QRectF textRect(border + 10.0, 0.0,
                          qMax(0.0, buttonsLeftEdge() - border - 18.0), kTitleBarHeight);
    const QString elided = p.fontMetrics().elidedText(title, Qt::ElideRight, qRound(textRect.width()));
    p.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, elided);

    // Vector window control buttons
    auto drawBtn = [&](Button id, const QRectF &r, bool isClose) {
        if (!r.isValid()) {
            return;
        }
        const bool hov = (m_hovered == id);
        const bool prs = (m_pressed == id);
        if (hov || prs) {
            QColor bg = isClose ? QColor(200, 72, 72) : accent;
            bg.setAlphaF(prs ? 0.90 : (isClose ? 0.78 : 0.28));
            p.setPen(Qt::NoPen);
            p.setBrush(bg);
            p.drawRoundedRect(r, 4.0, 4.0);
        }

        const QColor glyphColor = (isClose && (hov || prs)) ? Qt::white : fg;
        p.setPen(QPen(glyphColor, 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);

        const QPointF c = r.center();
        const qreal d = 4.2;
        if (id == Button::Close) {
            p.drawLine(QPointF(c.x() - d, c.y() - d), QPointF(c.x() + d, c.y() + d));
            p.drawLine(QPointF(c.x() + d, c.y() - d), QPointF(c.x() - d, c.y() + d));
        } else if (id == Button::Maximize) {
            if (maxState) {
                p.drawRoundedRect(QRectF(c.x() - d + 1.2, c.y() - d + 1.2, d * 1.6, d * 1.6), 1.0, 1.0);
            } else {
                p.drawRoundedRect(QRectF(c.x() - d, c.y() - d, d * 2.0, d * 2.0), 1.2, 1.2);
            }
        } else if (id == Button::Minimize) {
            p.drawLine(QPointF(c.x() - d, c.y() + 2.5), QPointF(c.x() + d, c.y() + 2.5));
        }
    };

    drawBtn(Button::Minimize, minimizeButtonRect(), false);
    drawBtn(Button::Maximize, maximizeButtonRect(), false);
    drawBtn(Button::Close, closeButtonRect(), true);
}

void KuteWaylandDecoration::processButtonClick(Button button)
{
    if (!waylandWindow() || !waylandWindow()->window()) {
        return;
    }
    QWindow *win = waylandWindow()->window();
    switch (button) {
    case Button::Close:
        QWindowSystemInterface::handleCloseEvent(win);
        break;
    case Button::Maximize:
        if (win->windowStates() & Qt::WindowMaximized) {
            win->showNormal();
        } else {
            win->showMaximized();
        }
        break;
    case Button::Minimize:
        win->showMinimized();
        break;
    case Button::None:
        break;
    }
}

void KuteWaylandDecoration::updateCursor(QtWaylandClient::QWaylandInputDevice *inputDevice, const QPointF &local)
{
    if (!inputDevice) {
        return;
    }
    if (isMaximized()) {
        restoreResizeCursor(waylandWindow(), inputDevice);
        return;
    }
    const QRect r(QPoint(0, 0), waylandWindow()->windowContentGeometry().size());
    const bool left = local.x() <= kBorderWidth + 3;
    const bool right = local.x() >= r.width() - kBorderWidth - 3;
    const bool top = local.y() <= kBorderWidth + 2;
    const bool bottom = local.y() >= r.height() - kBorderWidth - 3;

    if ((top && left) || (bottom && right)) {
        setResizeCursor(waylandWindow(), inputDevice, Qt::SizeFDiagCursor);
    } else if ((top && right) || (bottom && left)) {
        setResizeCursor(waylandWindow(), inputDevice, Qt::SizeBDiagCursor);
    } else if (left || right) {
        setResizeCursor(waylandWindow(), inputDevice, Qt::SizeHorCursor);
    } else if (top || bottom) {
        setResizeCursor(waylandWindow(), inputDevice, Qt::SizeVerCursor);
    } else {
        restoreResizeCursor(waylandWindow(), inputDevice);
    }
}

bool KuteWaylandDecoration::handleMouse(QtWaylandClient::QWaylandInputDevice *inputDevice,
                                        const QPointF &local,
                                        const QPointF &global,
                                        Qt::MouseButtons b,
                                        Qt::KeyboardModifiers mods)
{
    Q_UNUSED(global)
    Q_UNUSED(mods)

    const Button prevHovered = m_hovered;
    m_hovered = buttonAt(local);
    updateCursor(inputDevice, local);

    const bool leftPressed = (b & Qt::LeftButton) && !(m_mouseButtons & Qt::LeftButton);
    const bool leftReleased = !(b & Qt::LeftButton) && (m_mouseButtons & Qt::LeftButton);
    const bool rightPressed = (b & Qt::RightButton) && !(m_mouseButtons & Qt::RightButton);
    m_mouseButtons = b;

    if (rightPressed && local.y() <= kTitleBarHeight && m_hovered == Button::None) {
        triggerWindowMenu(this, inputDevice, local);
        return true;
    }

    if (leftPressed) {
        if (m_hovered != Button::None) {
            m_pressed = m_hovered;
            waylandWindow()->requestUpdate();
            return true;
        }

        if (!isMaximized()) {
            const QRect r(QPoint(0, 0), waylandWindow()->windowContentGeometry().size());
            Qt::Edges edges;
            if (local.x() <= kBorderWidth + 4) edges |= Qt::LeftEdge;
            if (local.x() >= r.width() - kBorderWidth - 4) edges |= Qt::RightEdge;
            if (local.y() <= kBorderWidth + 2) edges |= Qt::TopEdge;
            if (local.y() >= r.height() - kBorderWidth - 4) edges |= Qt::BottomEdge;
            if (edges != Qt::Edges()) {
                startResize(inputDevice, edges, b);
                return true;
            }
        }

        if (local.y() <= kTitleBarHeight) {
            const int dblMs = QGuiApplication::styleHints()
                                  ? QGuiApplication::styleHints()->mouseDoubleClickInterval()
                                  : 400;
            const bool isDoubleClick = m_lastTitleClick.isValid()
                                       && m_lastTitleClick.elapsed() <= dblMs
                                       && (local - m_lastTitleClickPos).manhattanLength() <= 8.0;
            if (isDoubleClick && hasMaximizeButton()) {
                m_lastTitleClick.invalidate();
                processButtonClick(Button::Maximize);
                return true;
            }
            m_lastTitleClick.restart();
            m_lastTitleClickPos = local;
            startMove(inputDevice, b);
            return true;
        }
    } else if (leftReleased) {
        if (m_pressed != Button::None && m_pressed == m_hovered) {
            processButtonClick(m_pressed);
        }
        m_pressed = Button::None;
        waylandWindow()->requestUpdate();
        return true;
    }

    if (prevHovered != m_hovered) {
        waylandWindow()->requestUpdate();
    }
    return false;
}

bool KuteWaylandDecoration::handleTouch(QtWaylandClient::QWaylandInputDevice *inputDevice,
                                        const QPointF &local,
                                        const QPointF &global,
                                        QEventPoint::State state,
                                        Qt::KeyboardModifiers mods)
{
    Q_UNUSED(global)
    Q_UNUSED(mods)

    if (state == QEventPoint::Pressed) {
        const Button btn = buttonAt(local);
        if (btn != Button::None) {
            processButtonClick(btn);
            return true;
        }
        if (local.y() <= kTitleBarHeight) {
            startMove(inputDevice, Qt::LeftButton);
            return true;
        }
    }
    return false;
}

} // namespace Kute
