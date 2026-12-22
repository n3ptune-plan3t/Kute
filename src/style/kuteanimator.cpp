#include "kuteanimator.h"

#include <QEasingCurve>
#include <QWidget>

namespace Kute {

KuteAnimator::KuteAnimator(QObject *parent)
    : QObject(parent)
{
}

qreal KuteAnimator::hoverProgress(const QWidget *widget, bool hovered)
{
    return updateChannel(m_hover, widget, hovered);
}

qreal KuteAnimator::focusProgress(const QWidget *widget, bool focused)
{
    return updateChannel(m_focus, widget, focused);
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
            anim->setEasingCurve(QEasingCurve::OutCubic);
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
