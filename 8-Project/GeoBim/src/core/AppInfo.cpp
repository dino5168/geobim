#include "core/AppInfo.h"

namespace AppInfo
{
QString name()
{
    return QStringLiteral("GeoBim");
}

QString version()
{
    return QStringLiteral(GEOBIM_VERSION);
}
}  // namespace AppInfo
