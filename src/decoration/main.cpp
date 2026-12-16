#include "kutedecoration.h"

#include <QtWaylandClient/private/qwaylanddecorationplugin_p.h>

class KuteWaylandDecorationPlugin : public QtWaylandClient::QWaylandDecorationPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QWaylandDecorationFactoryInterface_iid FILE "kute-decoration.json")

public:
    QtWaylandClient::QWaylandAbstractDecoration *create(const QString &key, const QStringList &paramList) override
    {
        Q_UNUSED(paramList)
        if (key.compare(QStringLiteral("kute"), Qt::CaseInsensitive) == 0) {
            return new Kute::KuteWaylandDecoration();
        }
        return nullptr;
    }
};

#include "main.moc"
