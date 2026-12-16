#include "view/GridGeometry.h"

#include "core/Grid.h"

#include <vtkCellArray.h>
#include <vtkDoubleArray.h>
#include <vtkNew.h>
#include <vtkPointData.h>
#include <vtkPoints.h>

namespace GridGeometry
{
vtkSmartPointer<vtkPolyData> toPolyData(const geobim::Grid& grid)
{
    const int nx = grid.nx();
    const int ny = grid.ny();

    // 點：依 j 再 i 的順序（與 Grid 內部順序相同），點編號 = j * nx + i
    vtkNew<vtkPoints> points;
    points->SetDataTypeToDouble();
    points->SetNumberOfPoints(static_cast<vtkIdType>(nx) * ny);
    vtkNew<vtkDoubleArray> elevation;
    elevation->SetName("Elevation");
    elevation->SetNumberOfTuples(static_cast<vtkIdType>(nx) * ny);
    for (int j = 0; j < ny; ++j) {
        for (int i = 0; i < nx; ++i) {
            const vtkIdType id = static_cast<vtkIdType>(j) * nx + i;
            const double z     = grid.z(i, j);
            points->SetPoint(id, grid.x(i), grid.y(j), z);
            elevation->SetValue(id, z);
        }
    }

    // 每一格一個四邊形（逆時針，法向量朝 +z）
    vtkNew<vtkCellArray> quads;
    quads->AllocateExact(static_cast<vtkIdType>(nx - 1) * (ny - 1), static_cast<vtkIdType>(nx - 1) * (ny - 1) * 4);
    for (int j = 0; j + 1 < ny; ++j) {
        for (int i = 0; i + 1 < nx; ++i) {
            const vtkIdType p0     = static_cast<vtkIdType>(j) * nx + i;
            const vtkIdType quad[] = { p0, p0 + 1, p0 + 1 + nx, p0 + nx };
            quads->InsertNextCell(4, quad);
        }
    }

    auto polyData = vtkSmartPointer<vtkPolyData>::New();
    polyData->SetPoints(points);
    polyData->SetPolys(quads);
    polyData->GetPointData()->SetScalars(elevation);
    return polyData;
}

vtkSmartPointer<vtkLookupTable> elevationLut(double zMin, double zMax)
{
    auto lut = vtkSmartPointer<vtkLookupTable>::New();
    lut->SetHueRange(0.667, 0.0);
    lut->SetNumberOfTableValues(256);
    lut->SetTableRange(zMin, zMax);
    lut->Build();
    return lut;
}
}  // namespace GridGeometry
