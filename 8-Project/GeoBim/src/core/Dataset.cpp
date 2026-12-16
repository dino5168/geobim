#include "core/Dataset.h"

#include <algorithm>

namespace geobim
{
namespace
{
template <typename Getter>
Range rangeOf(const std::vector<Point3>& points, Getter get)
{
    if (points.empty()) {
        return {};
    }
    const auto [lo, hi] = std::minmax_element(points.begin(), points.end(),
                                              [&](const Point3& a, const Point3& b) { return get(a) < get(b); });
    return { get(*lo), get(*hi) };
}
}  // namespace

Dataset::Dataset(QString name, std::vector<Point3> points)
    : m_name(std::move(name))
    , m_points(std::move(points))
{
}

Range Dataset::xRange() const { return rangeOf(m_points, [](const Point3& p) { return p.x; }); }
Range Dataset::yRange() const { return rangeOf(m_points, [](const Point3& p) { return p.y; }); }
Range Dataset::zRange() const { return rangeOf(m_points, [](const Point3& p) { return p.z; }); }

PropertyList Dataset::properties() const
{
    const Range x = xRange();
    const Range y = yRange();
    const Range z = zRange();
    PropertyList list = {
        { QStringLiteral("名稱"), m_name },
        { QStringLiteral("類型"), QStringLiteral("點資料") },
        { QStringLiteral("點數"), QString::number(pointCount()) },
        { QStringLiteral("欄位"), QStringLiteral("X, Y, Z") },
        { QStringLiteral("X 範圍"), formatRange(x.min, x.max) },
        { QStringLiteral("Y 範圍"), formatRange(y.min, y.max) },
        { QStringLiteral("Z 範圍"), formatRange(z.min, z.max) },
    };
    if (!m_source.isEmpty()) {
        list.append({ QStringLiteral("來源"), m_source });
    }
    return list;
}
}  // namespace geobim
