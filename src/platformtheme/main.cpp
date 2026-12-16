#include "kuteplatformtheme.h"

#include <qpa/qplatformthemeplugin.h>

class KutePlatformThemePlugin : public QPlatformThemePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QPlatformThemeFactoryInterface_iid FILE "kute.json")

public:
    QPlatformTheme *create(const QString &key, const QStringList &params) override
    {
        Q_UNUSED(params)
        if (key.compare(QStringLiteral("kute"), Qt::CaseInsensitive) == 0) {
            return new Kute::KutePlatformTheme();
        }
        return nullptr;
    }
};

#include "main.moc"
