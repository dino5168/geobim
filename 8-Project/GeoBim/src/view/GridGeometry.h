#pragma once

#include <vtkLookupTable.h>
#include <vtkPolyData.h>
#include <vtkSmartPointer.h>

namespace geobim
{
class Grid;
}

// 把 core 的資料模型轉成 VTK 資料（view 層唯一知道兩邊格式的地方）
namespace GridGeometry
{
// 規則網格 → 四邊形曲面；點座標 (x, y, z)，點資料含 "Elevation" 純量（= z）
vtkSmartPointer<vtkPolyData> toPolyData(const geobim::Grid& grid);

// 高程色階：藍（低）→ 紅（高），範圍 [zMin, zMax]
vtkSmartPointer<vtkLookupTable> elevationLut(double zMin, double zMax);
}  // namespace GridGeometry
