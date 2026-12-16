#include "core/Grid.h"

#include <QtGlobal>

#include <algorithm>

namespace geobim
{
Grid::Grid(QString name, int nx, int ny, Range x, Range y)
    : m_name(std::move(name))
    , m_nx(std::max(nx, 2))
    , m_ny(std::max(ny, 2))
    , m_x(x)
    , m_y(y)
    , m_z(static_cast<std::size_t>(m_nx) * static_cast<std::size_t>(m_ny), 0.0)
{
    Q_ASSERT(nx >= 2 && ny >= 2);
}

Grid Grid::fromFunction(QString name, int nx, int ny, Range x, Range y,
                        const std::function<double(double, double)>& f)
{
    Grid grid(std::move(name), nx, ny, x, y);
    for (int j = 0; j < grid.ny(); ++j) {
        for (int i = 0; i < grid.nx(); ++i) {
            grid.setZ(i, j, f(grid.x(i), grid.y(j)));
        }
    }
    return grid;
}

double Grid::x(int i) const
{
    return m_x.min + (m_x.max - m_x.min) * i / (m_nx - 1);
}

double Grid::y(int j) const
{
    return m_y.min + (m_y.max - m_y.min) * j / (m_ny - 1);
}

Range Grid::zRange() const
{
    const auto [lo, hi] = std::minmax_element(m_z.begin(), m_z.end());
    return { *lo, *hi };
}

PropertyList Grid::properties() const
{
    const Range z = zRange();
    PropertyList list = {
        { QStringLiteral("名稱"), m_name },
        { QStringLiteral("類型"), QStringLiteral("規則網格") },
        { QStringLiteral("網格大小"), QStringLiteral("%1 × %2").arg(m_nx).arg(m_ny) },
        { QStringLiteral("X 範圍"), formatRange(m_x.min, m_x.max) },
        { QStringLiteral("Y 範圍"), formatRange(m_y.min, m_y.max) },
        { QStringLiteral("Z 範圍"), formatRange(z.min, z.max) },
    };
    if (!m_description.isEmpty()) {
        list.append({ QStringLiteral("說明"), m_description });
    }
    return list;
}

std::size_t Grid::index(int i, int j) const
{
    Q_ASSERT(i >= 0 && i < m_nx && j >= 0 && j < m_ny);
    return static_cast<std::size_t>(j) * static_cast<std::size_t>(m_nx) + static_cast<std::size_t>(i);
}
}  // namespace geobim
