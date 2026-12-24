#include "kuteanimator.h"

#include <QEasingCurve>
#include <QWidget>
#include <cmath>

namespace Kute {

KuteAnimator::KuteAnimator(QObject *parent)
    : QObject(parent)
{
}

qreal KuteAnimator::criticallyDampedCurve(qreal t) noexcept
{
    if (t <= 0.0) {
        return 0.0;
    }
    if (t >= 1.0) {
        return 1.0;
    }
    // Critically damped spring response: x(t) = 1 - (1 + omega*t) * exp(-omega*t), omega = 6.0
    // Normalized so x(1) == 1.0 exactly (98.3% natural settle -> smooth, zero overshoot).
    constexpr qreal omega = 6.0;
    const qreal denom = 1.0 - (1.0 + omega) * std::exp(-omega);
    const qreal raw = 1.0 - (1.0 + omega * t) * std::exp(-omega * t);
    return qBound(0.0, raw / denom, 1.0);
}

qreal KuteAnimator::hoverProgress(const QWidget *widget, bool hovered)
{
    return updateChannel(m_hover, widget, hovered);
}

qreal KuteAnimator::focusProgress(const QWidget *widget, bool focused)
{
    return updateChannel(m_focus, widget, focused);
}

bool KuteAnimator::updatePointerPos(const QWidget *widget, const QPointF &pos)
{
    if (!widget) {
        return false;
    }
    const auto it = m_pointerPos.find(widget);
    if (it != m_pointerPos.end()) {
        if ((pos - it.value()).manhattanLength() < 3.0) {
            return false;
        }
        it.value() = pos;
        return true;
    }
    m_pointerPos.insert(widget, pos);
    connect(widget, &QObject::destroyed, this, [this, widget]() {
        m_pointerPos.remove(widget);
    });
    return true;
}

void KuteAnimator::clearPointerPos(const QWidget *widget)
{
    if (widget) {
        m_pointerPos.remove(widget);
    }
}

std::optional<QPointF> KuteAnimator::pointerPos(const QWidget *widget) const
{
    if (!widget) {
        return std::nullopt;
    }
    const auto it = m_pointerPos.constFind(widget);
    if (it == m_pointerPos.constEnd()) {
        return std::nullopt;
    }
    return it.value();
}

qreal KuteAnimator::updateChannel(QHash<const QWidget *, AnimEntry> &map,
                                  const QWidget *widget,
                                  bool active)
{
    if (!widget || !m_enabled || m_durationMs <= 0) {
        return active ? 1.0 : 0.0;
    }

    const qreal desired = active ? 1.0 : 0.0;
    auto it = map.find(widget);
    if (it == map.end()) {
        // Static widgets (never hovered/focused) incur zero hash or signal overhead.
        if (!active) {
            return 0.0;
        }
        AnimEntry entry;
        entry.target = desired;
        entry.current = desired;
        map.insert(widget, entry);

        connect(widget, &QObject::destroyed, this, [&map, widget]() {
            auto dit = map.find(widget);
            if (dit != map.end()) {
                if (dit->anim) {
                    dit->anim->stop();
                    dit->anim->deleteLater();
                }
                map.erase(dit);
            }
        });
        return desired;
    }

    if (!qFuzzyCompare(it->target, desired)) {
        it->target = desired;
        if (!it->anim) {
            auto *anim = new QVariantAnimation(this);
            QEasingCurve springCurve;
            springCurve.setCustomType(&KuteAnimator::criticallyDampedCurve);
            anim->setEasingCurve(springCurve);
            it->anim = anim;
            QPointer<QWidget> mutableWidget(const_cast<QWidget *>(widget));
            connect(anim, &QVariantAnimation::valueChanged, this, [&map, widget, mutableWidget](const QVariant &v) {
                auto vit = map.find(widget);
                if (vit != map.end()) {
                    vit->current = v.toReal();
                }
                if (mutableWidget) {
                    mutableWidget->update();
                }
            });
        }
        it->anim->stop();
        it->anim->setDuration(m_durationMs);
        it->anim->setStartValue(it->current);
        it->anim->setEndValue(desired);
        it->anim->start();
    }

    return it->current;
}

} // namespace Kute
