#pragma once

#include <vtkLookupTable.h>
#include <vtkPolyData.h>
#include <vtkSmartPointer.h>

// 測試資料：z = sin(x)·cos(y) 的曲面與藍→紅色階。
// R4 改用資料模型（core 的 Grid）後會被取代。
struct TestSurface
{
    vtkSmartPointer<vtkPolyData> surface;     // 點資料含 "Elevation" 純量
    vtkSmartPointer<vtkLookupTable> lut;      // 色階，範圍 = [zMin, zMax]
    double zMin = 0.0;
    double zMax = 0.0;
};

TestSurface buildTestSurface();
