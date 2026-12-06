#include "plugin/DaveyStylePlugin.h"
#include "style/DaveyStyle.h"

namespace davey {

DaveyStylePlugin::DaveyStylePlugin(QObject *parent)
    : QStylePlugin(parent)
{
}

QStyle *DaveyStylePlugin::create(const QString &key)
{
    if (key.compare(QStringLiteral("davey"), Qt::CaseInsensitive) == 0) {
        return new DaveyStyle();
    }
    return nullptr;
}

} // namespace davey
