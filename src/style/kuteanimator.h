#pragma once

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QVariantAnimation>

class QWidget;

namespace Kute {

// Zero-idle-cost micro-animation controller for hover and focus transitions.
// Spawns QVariantAnimation only while a widget is actively transitioning,
// cleans up automatically on widget destruction, and bypasses animations
// immediately when reducedMotion or duration == 0.
class KuteAnimator : public QObject {
    Q_OBJECT

public:
    explicit KuteAnimator(QObject *parent = nullptr);
    ~KuteAnimator() override = default;

    void setEnabled(bool enabled) { m_enabled = enabled; }
    void setDurationMs(int ms) { m_durationMs = qBound(0, ms, 400); }

    qreal hoverProgress(const QWidget *widget, bool hovered);
    qreal focusProgress(const QWidget *widget, bool focused);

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
};

} // namespace Kute
