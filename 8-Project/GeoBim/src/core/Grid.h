#pragma once

#include "core/Property.h"

#include <QString>

#include <functional>
#include <vector>

namespace geobim
{
// 數值範圍 [min, max]
struct Range
{
    double min = 0.0;
    double max = 0.0;

    bool operator==(const Range&) const = default;
};

// 規則網格（高程曲面）：nx × ny 個節點，x、y 等間距，每個節點一個 z 值。
// 節點 (i, j)：i 沿 x 方向（0 ~ nx-1），j 沿 y 方向（0 ~ ny-1）；z 依 j 再 i 的順序存放（x 變化最快）。
class Grid
{
public:
    // nx、ny 至少為 2；z 初始為 0
    Grid(QString name, int nx, int ny, Range x, Range y);

    // 用函式 z = f(x, y) 計算每個節點的高程
    static Grid fromFunction(QString name, int nx, int ny, Range x, Range y,
                             const std::function<double(double, double)>& f);

    const QString& name() const { return m_name; }

    // 說明（例如產生方式或公式），顯示在屬性表
    const QString& description() const { return m_description; }
    void setDescription(QString description) { m_description = std::move(description); }

    int nx() const { return m_nx; }
    int ny() const { return m_ny; }
    int nodeCount() const { return m_nx * m_ny; }

    Range xRange() const { return m_x; }
    Range yRange() const { return m_y; }

    // 第 i 欄的 x 座標、第 j 列的 y 座標
    double x(int i) const;
    double y(int j) const;

    double z(int i, int j) const { return m_z[index(i, j)]; }
    void setZ(int i, int j, double z) { m_z[index(i, j)] = z; }

    // 所有節點 z 的最小、最大值
    Range zRange() const;

    PropertyList properties() const;

private:
    std::size_t index(int i, int j) const;

    QString m_name;
    QString m_description;
    int m_nx = 0;
    int m_ny = 0;
    Range m_x;
    Range m_y;
    std::vector<double> m_z;
};
}  // namespace geobim
