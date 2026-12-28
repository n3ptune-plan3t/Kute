#pragma once

#include <QHash>
#include <QObject>
#include <QPointF>
#include <QPointer>
#include <QRectF>
#include <QSizeF>
#include <QTransform>
#include <QVariantAnimation>
#include <optional>

class QWidget;

namespace Kute {

// Zero-idle-cost micro-animation, pointer-following tile illumination, and
// area-aware spring press controller.
// Spawns QVariantAnimation only while a widget is actively transitioning,
// tracks hover pointer position only for the currently hovered widget, and
// bypasses motion when reducedMotion or duration == 0.
class KuteAnimator : public QObject {
    Q_OBJECT

public:
    explicit KuteAnimator(QObject *parent = nullptr);
    ~KuteAnimator() override = default;

    void setEnabled(bool enabled) { m_enabled = enabled; }
    void setDurationMs(int ms) { m_durationMs = qBound(0, ms, 400); }

    qreal hoverProgress(const QWidget *widget, bool hovered);
    qreal focusProgress(const QWidget *widget, bool focused);

    // Area-aware spring press physics
    void recordPress(const QWidget *widget, const QPointF &localPos, const QSizeF &widgetSize);
    void recordRelease(const QWidget *widget);
    qreal pressProgress(const QWidget *widget, bool currentlyPressed);
    QPointF pressAnchor(const QWidget *widget) const;

    // Returns true if the stored pointer moved by >= 2px (worth triggering a lightweight repaint)
    bool updatePointerPos(const QWidget *widget, const QPointF &pos);
    void clearPointerPos(const QWidget *widget);
    std::optional<QPointF> pointerPos(const QWidget *widget) const;

    // Normalized critically damped spring curve [0..1] -> [0..1] with zero overshoot
    static qreal criticallyDampedCurve(qreal t) noexcept;
    // Tactile spring rebound curve [0..1] -> [0..1] for tile release snap-back
    static qreal springReboundCurve(qreal t) noexcept;
    // Area-aware 3D perspective tilt + center-sink transform for tile press feedback
    static QTransform areaAwareTiltTransform(const QRectF &rect,
                                             const QPointF &normAnchor,
                                             qreal pressAmt) noexcept;

    int trackedWidgetCount() const { return m_hover.size() + m_focus.size() + m_press.size(); }

private:
    struct AnimEntry {
        QPointer<QVariantAnimation> anim;
        qreal target = 0.0;
        qreal current = 0.0;
    };

    qreal updateChannel(QHash<const QWidget *, AnimEntry> &map,
                        const QWidget *widget,
                        bool active,
                        int overrideDurationMs = -1,
                        bool useReboundCurve = false);

    bool m_enabled = true;
    int m_durationMs = 135;
    QHash<const QWidget *, AnimEntry> m_hover;
    QHash<const QWidget *, AnimEntry> m_focus;
    QHash<const QWidget *, AnimEntry> m_press;
    QHash<const QWidget *, QPointF> m_pressAnchor;
    QHash<const QWidget *, QPointF> m_pointerPos;
};

} // namespace Kute
