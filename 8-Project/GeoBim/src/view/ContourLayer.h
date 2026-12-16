#pragma once

#include "view/MapLayer.h"

#include <vtkActor.h>
#include <vtkSmartPointer.h>

class vtkPolyData;

// 等值線：把 [scalarMin, scalarMax] 平均分成 intervals 段，畫出中間的 intervals - 1 條線
class ContourLayer : public MapLayer
{
public:
    ContourLayer(QString id, vtkPolyData* surface, double scalarMin, double scalarMax, int intervals);

    void addTo(vtkRenderer* renderer) override;
    void removeFrom(vtkRenderer* renderer) override;
    void setVisible(bool visible) override;
    bool isVisible() const override;

private:
    vtkSmartPointer<vtkActor> m_actor;
};
