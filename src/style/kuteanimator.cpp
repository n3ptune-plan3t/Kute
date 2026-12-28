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

qreal KuteAnimator::springReboundCurve(qreal t) noexcept
{
    if (t <= 0.0) {
        return 0.0;
    }
    if (t >= 1.0) {
        return 1.0;
    }
    // Lightly underdamped tactile spring (zeta ~ 0.68, ~5% crisp rebound that settles cleanly at t=1)
    constexpr qreal decay = 5.2;
    constexpr qreal freq = 5.4;
    const qreal endVal = 1.0 - std::exp(-decay) * (std::cos(freq) + (decay / freq) * std::sin(freq));
    const qreal raw = 1.0 - std::exp(-decay * t) * (std::cos(freq * t) + (decay / freq) * std::sin(freq * t));
    return raw / endVal;
}

QTransform KuteAnimator::areaAwareTiltTransform(const QRectF &rect,
                                                const QPointF &normAnchor,
                                                qreal pressAmt) noexcept
{
    QTransform xf;
    if (pressAmt <= 0.001 || rect.width() < 8.0 || rect.height() < 8.0) {
        return xf;
    }
    const qreal p = qBound(0.0, pressAmt, 1.2);
    const qreal nx = qBound(-1.0, normAnchor.x(), 1.0);
    const qreal ny = qBound(-1.0, normAnchor.y(), 1.0);
    const qreal radial = std::hypot(nx, ny);
    const QPointF c = rect.center();

    xf.translate(c.x(), c.y());
    if (radial < 0.35) {
        // Center press: uniform tactile inward depression
        const qreal sc = 1.0 - 0.045 * p;
        xf.scale(sc, sc);
    } else {
        // Edge/corner press: physically hinge the pressed side inward while slightly lifting the opposite side
        const qreal edgeFactor = qBound(0.0, (radial - 0.20) / 0.80, 1.0);
        const qreal maxTiltDeg = 9.5;
        const qreal tiltX = -ny * maxTiltDeg * edgeFactor * p;
        const qreal tiltY = nx * maxTiltDeg * edgeFactor * p;
        xf.rotate(tiltX, Qt::XAxis);
        xf.rotate(tiltY, Qt::YAxis);
        const qreal sc = 1.0 - 0.025 * p;
        xf.scale(sc, sc);
    }
    xf.translate(-c.x(), -c.y());
    return xf;
}

qreal KuteAnimator::hoverProgress(const QWidget *widget, bool hovered)
{
    return updateChannel(m_hover, widget, hovered);
}

qreal KuteAnimator::focusProgress(const QWidget *widget, bool focused)
{
    return updateChannel(m_focus, widget, focused);
}

void KuteAnimator::recordPress(const QWidget *widget, const QPointF &localPos, const QSizeF &widgetSize)
{
    if (!widget) {
        return;
    }
    const qreal w = qMax(1.0, widgetSize.width());
    const qreal h = qMax(1.0, widgetSize.height());
    const qreal nx = qBound(-1.0, (localPos.x() / w) * 2.0 - 1.0, 1.0);
    const qreal ny = qBound(-1.0, (localPos.y() / h) * 2.0 - 1.0, 1.0);
    const bool inserted = !m_pressAnchor.contains(widget);
    m_pressAnchor.insert(widget, QPointF(nx, ny));
    if (inserted) {
        connect(widget, &QObject::destroyed, this, [this, widget]() {
            m_pressAnchor.remove(widget);
        });
    }
    const int pressMs = (m_durationMs > 0) ? qMin(85, m_durationMs) : 0;
    updateChannel(m_press, widget, true, pressMs, false);
}

void KuteAnimator::recordRelease(const QWidget *widget)
{
    if (!widget || !m_press.contains(widget)) {
        return;
    }
    const int releaseMs = (m_durationMs > 0) ? qBound(140, qRound(m_durationMs * 1.55), 260) : 0;
    updateChannel(m_press, widget, false, releaseMs, true);
}

qreal KuteAnimator::pressProgress(const QWidget *widget, bool currentlyPressed)
{
    if (!widget) {
        return currentlyPressed ? 1.0 : 0.0;
    }
    if (!m_enabled || m_durationMs <= 0) {
        return currentlyPressed ? 1.0 : 0.0;
    }
    const auto it = m_press.constFind(widget);
    if (it != m_press.constEnd()) {
        // Keep press channel synced if Qt toggled sunken state without an eventFilter press
        if (currentlyPressed && it->target < 0.5) {
            return updateChannel(m_press, widget, true, qMin(85, m_durationMs), false);
        }
        return it->current;
    }
    if (currentlyPressed) {
        return updateChannel(m_press, widget, true, qMin(85, m_durationMs), false);
    }
    return 0.0;
}

QPointF KuteAnimator::pressAnchor(const QWidget *widget) const
{
    if (!widget) {
        return QPointF(0.0, 0.0);
    }
    return m_pressAnchor.value(widget, QPointF(0.0, 0.0));
}

bool KuteAnimator::updatePointerPos(const QWidget *widget, const QPointF &pos)
{
    if (!widget) {
        return false;
    }
    const auto it = m_pointerPos.find(widget);
    if (it != m_pointerPos.end()) {
        if ((pos - it.value()).manhattanLength() < 2.0) {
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
                                  bool active,
                                  int overrideDurationMs,
                                  bool useReboundCurve)
{
    const int durMs = (overrideDurationMs >= 0) ? overrideDurationMs : m_durationMs;
    if (!widget || !m_enabled || durMs <= 0) {
        return active ? 1.0 : 0.0;
    }

    const qreal desired = active ? 1.0 : 0.0;
    auto it = map.find(widget);
    if (it == map.end()) {
        // Static widgets (never hovered/focused/pressed) incur zero hash or signal overhead.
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
        QEasingCurve springCurve;
        springCurve.setCustomType(useReboundCurve ? &KuteAnimator::springReboundCurve
                                                  : &KuteAnimator::criticallyDampedCurve);
        it->anim->setEasingCurve(springCurve);
        it->anim->stop();
        it->anim->setDuration(durMs);
        it->anim->setStartValue(it->current);
        it->anim->setEndValue(desired);
        it->anim->start();
    }

    return it->current;
}

} // namespace Kute
