#pragma once

#include "core/Grid.h"
#include "core/Property.h"

#include <QString>

#include <vector>

namespace geobim
{
struct Point3
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

// 點資料（例如鑽孔點）：一組 (x, y, z) 點，之後網格化的輸入
class Dataset
{
public:
    Dataset(QString name, std::vector<Point3> points);

    const QString& name() const { return m_name; }

    // 來源說明（例如檔案路徑或「範例資料」），顯示在屬性表
    const QString& source() const { return m_source; }
    void setSource(QString source) { m_source = std::move(source); }

    const std::vector<Point3>& points() const { return m_points; }
    int pointCount() const { return static_cast<int>(m_points.size()); }

    // x、y、z 的範圍；沒有點時全部為 {0, 0}
    Range xRange() const;
    Range yRange() const;
    Range zRange() const;

    PropertyList properties() const;

private:
    QString m_name;
    QString m_source;
    std::vector<Point3> m_points;
};
}  // namespace geobim
