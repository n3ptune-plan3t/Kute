#pragma once

#include "kuteconfig.h"
#include "textureengine.h"

#include <QPalette>
#include <QRectF>
#include <QtWaylandClient/private/qwaylandabstractdecoration_p.h>

namespace Kute {

class KuteWaylandDecoration : public QtWaylandClient::QWaylandAbstractDecoration {
    Q_OBJECT

public:
    KuteWaylandDecoration();
    ~KuteWaylandDecoration() override = default;

protected:
    QMargins margins(MarginsType marginsType = Full) const override;
    void paint(QPaintDevice *device) override;
    bool handleMouse(QtWaylandClient::QWaylandInputDevice *inputDevice,
                     const QPointF &local,
                     const QPointF &global,
                     Qt::MouseButtons b,
                     Qt::KeyboardModifiers mods) override;
    bool handleTouch(QtWaylandClient::QWaylandInputDevice *inputDevice,
                     const QPointF &local,
                     const QPointF &global,
                     QEventPoint::State state,
                     Qt::KeyboardModifiers mods) override;

private:
    enum class Button {
        None,
        Close,
        Maximize,
        Minimize
    };

    QRectF closeButtonRect() const;
    QRectF maximizeButtonRect() const;
    QRectF minimizeButtonRect() const;
    Button buttonAt(const QPointF &pos) const;
    void processButtonClick(Button button);
    void updateCursor(QtWaylandClient::QWaylandInputDevice *inputDevice, const QPointF &local);

    ThemeSettings m_settings;
    TextureEngine m_textureEngine;
    QPalette m_palette;
    Button m_hovered = Button::None;
    Button m_pressed = Button::None;
    Qt::MouseButtons m_mouseButtons = Qt::NoButton;
};

} // namespace Kute
