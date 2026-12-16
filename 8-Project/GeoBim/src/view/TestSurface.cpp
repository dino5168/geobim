#include "view/TestSurface.h"

#include <vtkDoubleArray.h>
#include <vtkNew.h>
#include <vtkPlaneSource.h>
#include <vtkPointData.h>
#include <vtkPoints.h>

#include <cmath>

namespace
{
constexpr double kExtent     = 6.0;   // 曲面範圍：x、y 都是 -6 ~ 6
constexpr int    kResolution = 120;   // 每邊 120 格（121 個點）
constexpr double kZScale     = 1.2;   // z = kZScale · sin(x) · cos(y)
}  // namespace

TestSurface buildTestSurface()
{
    // 1. 規則網格平面，再依 z = sin(x)·cos(y) 抬高每個點
    vtkNew<vtkPlaneSource> plane;
    plane->SetOrigin(-kExtent, -kExtent, 0.0);
    plane->SetPoint1(kExtent, -kExtent, 0.0);
    plane->SetPoint2(-kExtent, kExtent, 0.0);
    plane->SetResolution(kResolution, kResolution);
    plane->Update();

    TestSurface result;
    result.zMin = -kZScale;
    result.zMax = kZScale;

    result.surface = vtkSmartPointer<vtkPolyData>::New();
    result.surface->DeepCopy(plane->GetOutput());
    result.surface->GetPointData()->RemoveArray("Normals");  // 平面的法向量在抬高後不再正確，由 SurfaceLayer 重算

    vtkPoints* points = result.surface->GetPoints();
    const vtkIdType n = points->GetNumberOfPoints();
    vtkNew<vtkDoubleArray> elevation;
    elevation->SetName("Elevation");
    elevation->SetNumberOfTuples(n);
    for (vtkIdType i = 0; i < n; ++i) {
        double p[3];
        points->GetPoint(i, p);
        const double z = kZScale * std::sin(p[0]) * std::cos(p[1]);
        points->SetPoint(i, p[0], p[1], z);
        elevation->SetValue(i, z);
    }
    result.surface->GetPointData()->SetScalars(elevation);

    // 2. 色階：藍（低）→ 紅（高）
    result.lut = vtkSmartPointer<vtkLookupTable>::New();
    result.lut->SetHueRange(0.667, 0.0);
    result.lut->SetNumberOfTableValues(256);
    result.lut->SetTableRange(result.zMin, result.zMax);
    result.lut->Build();

    return result;
}
