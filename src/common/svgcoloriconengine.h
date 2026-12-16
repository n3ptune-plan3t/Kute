#pragma once

#include "kuteconfig.h"

#include <QIconEngine>
#include <QString>

namespace Kute {

// Standalone KDE-compatible SVG icon engine (used when KF6::IconThemes is not linked).
// Resolves XDG icon theme SVGs and injects KDE ColorScheme-* CSS classes
// (ColorScheme-Text, ColorScheme-Highlight, ColorScheme-Background, etc.)
// so monochrome and Plasma-themed icons (e.g. Breeze, Fluent -c) match the active palette.
class KUTE_EXPORT SvgColorIconEngine : public QIconEngine {
public:
    explicit SvgColorIconEngine(const QString &iconName);
    ~SvgColorIconEngine() override = default;

    void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State state) override;
    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override;
    QPixmap scaledPixmap(const QSize &size, QIcon::Mode mode, QIcon::State state, qreal scale) override;
    QIconEngine *clone() const override;
    QString key() const override;
    QString iconName() override;
    bool isNull() override;

private:
    QString resolveSvgPath(const QSize &targetSize) const;
    QByteArray injectColorSchemeCss(const QByteArray &svgBytes, QIcon::Mode mode) const;

    QString m_iconName;
};

} // namespace Kute
