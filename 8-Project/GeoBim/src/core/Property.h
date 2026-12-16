#pragma once

#include <QList>
#include <QString>

namespace geobim
{
// 屬性表的一列：名稱與顯示用的值。資料模型的每個物件用 properties() 提供自己的屬性。
struct Property
{
    QString name;
    QString value;

    bool operator==(const Property&) const = default;
};

using PropertyList = QList<Property>;

// 數值轉成屬性表顯示用的文字（最多 4 位有效數字，例如 -1.199、6、121）
QString formatNumber(double value);

// 範圍的顯示文字，例如「-6 ~ 6」
QString formatRange(double min, double max);
}  // namespace geobim
