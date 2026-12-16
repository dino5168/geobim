#pragma once

#include "view/MapLayer.h"

#include <vtkActor.h>
#include <vtkSmartPointer.h>

class vtkPolyData;
class vtkScalarsToColors;

// 色彩填色曲面：依點資料的純量上色，可被滑鼠拾取
class SurfaceLayer : public MapLayer
{
public:
    SurfaceLayer(QString id, vtkPolyData* surface, vtkScalarsToColors* lut, double scalarMin, double scalarMax);

    void addTo(vtkRenderer* renderer) override;
    void removeFrom(vtkRenderer* renderer) override;
    void setVisible(bool visible) override;
    bool isVisible() const override;
    std::vector<vtkProp*> pickableProps() const override;

private:
    vtkSmartPointer<vtkActor> m_actor;
};
