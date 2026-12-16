#include "core/Property.h"

namespace geobim
{
QString formatNumber(double value)
{
    // -0 顯示成 0
    if (value == 0.0) {
        return QStringLiteral("0");
    }
    return QString::number(value, 'g', 4);
}

QString formatRange(double min, double max)
{
    return QStringLiteral("%1 ~ %2").arg(formatNumber(min), formatNumber(max));
}
}  // namespace geobim
