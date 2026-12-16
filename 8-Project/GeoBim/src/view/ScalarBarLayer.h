#pragma once

#include "view/MapLayer.h"

#include <vtkScalarBarActor.h>
#include <vtkSmartPointer.h>

class vtkScalarsToColors;

// 色階圖例：固定在視圖右側（VTK 預設字型沒有中文，標題先用英文）
class ScalarBarLayer : public MapLayer
{
public:
    ScalarBarLayer(QString id, vtkScalarsToColors* lut, const char* title);

    void addTo(vtkRenderer* renderer) override;
    void removeFrom(vtkRenderer* renderer) override;
    void setVisible(bool visible) override;
    bool isVisible() const override;

private:
    vtkSmartPointer<vtkScalarBarActor> m_scalarBar;
};
