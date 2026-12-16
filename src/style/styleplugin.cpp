#include "kutestyle.h"

#include <QStylePlugin>

class KuteStylePlugin : public QStylePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QStyleFactoryInterface_iid FILE "kute.json")

public:
    QStyle *create(const QString &key) override
    {
        if (key.compare(QStringLiteral("kute"), Qt::CaseInsensitive) == 0) {
            return new Kute::KuteStyle();
        }
        if (key.compare(QStringLiteral("kute-proxy"), Qt::CaseInsensitive) == 0) {
            return new Kute::KuteProxyStyle();
        }
        return nullptr;
    }
};

#include "styleplugin.moc"
