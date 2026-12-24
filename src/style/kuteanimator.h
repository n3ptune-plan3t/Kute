#pragma once

#include <QHash>
#include <QObject>
#include <QPointF>
#include <QPointer>
#include <QVariantAnimation>
#include <optional>

class QWidget;

namespace Kute {

// Zero-idle-cost micro-animation & pointer-glow controller.
// Uses a critically damped spring curve (never overshoots), spawns QVariantAnimation
// only while a widget is actively transitioning, tracks hover pointer position only
// for the currently hovered widget, and bypasses motion when reducedMotion or duration == 0.
class KuteAnimator : public QObject {
    Q_OBJECT

public:
    explicit KuteAnimator(QObject *parent = nullptr);
    ~KuteAnimator() override = default;

    void setEnabled(bool enabled) { m_enabled = enabled; }
    void setDurationMs(int ms) { m_durationMs = qBound(0, ms, 400); }

    qreal hoverProgress(const QWidget *widget, bool hovered);
    qreal focusProgress(const QWidget *widget, bool focused);

    // Returns true if the stored pointer moved by >= 3px (worth triggering a lightweight repaint)
    bool updatePointerPos(const QWidget *widget, const QPointF &pos);
    void clearPointerPos(const QWidget *widget);
    std::optional<QPointF> pointerPos(const QWidget *widget) const;

    // Normalized critically damped spring curve [0..1] -> [0..1] with zero overshoot
    static qreal criticallyDampedCurve(qreal t) noexcept;

    int trackedWidgetCount() const { return m_hover.size() + m_focus.size(); }

private:
    struct AnimEntry {
        QPointer<QVariantAnimation> anim;
        qreal target = 0.0;
        qreal current = 0.0;
    };

    qreal updateChannel(QHash<const QWidget *, AnimEntry> &map,
                        const QWidget *widget,
                        bool active);

    bool m_enabled = true;
    int m_durationMs = 135;
    QHash<const QWidget *, AnimEntry> m_hover;
    QHash<const QWidget *, AnimEntry> m_focus;
    QHash<const QWidget *, QPointF> m_pointerPos;
};

} // namespace Kute
