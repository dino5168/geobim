#pragma once

#include <QVTKOpenGLNativeWidget.h>

#include <vtkActor.h>
#include <vtkCellPicker.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkScalarBarActor.h>
#include <vtkSmartPointer.h>

class vtkObject;

// 中央的 VTK 地圖視圖：目前顯示測試曲面 z = sin(x)·cos(y)，含色彩填色、等值線與色階圖例
class MapView : public QVTKOpenGLNativeWidget
{
    Q_OBJECT

public:
    enum class ViewPreset { Top, Front, Side, Iso };

    explicit MapView(QWidget* parent = nullptr);
    ~MapView() override;

    void resetCamera();
    void setViewPreset(ViewPreset preset);

    void setColorFillVisible(bool visible);
    void setContoursVisible(bool visible);
    void setScalarBarVisible(bool visible);

signals:
    // 滑鼠在曲面上時送出世界座標；離開曲面時送出 cursorLeftSurface
    void cursorWorldPositionChanged(double x, double y, double z);
    void cursorLeftSurface();

private:
    void buildTestSurface();
    void onMouseMove(vtkObject* caller, unsigned long eventId, void* callData);
    void render();

    vtkSmartPointer<vtkGenericOpenGLRenderWindow> m_renderWindow;
    vtkSmartPointer<vtkRenderer> m_renderer;
    vtkSmartPointer<vtkActor> m_surfaceActor;
    vtkSmartPointer<vtkActor> m_contourActor;
    vtkSmartPointer<vtkScalarBarActor> m_scalarBar;
    vtkSmartPointer<vtkCellPicker> m_picker;
    unsigned long m_mouseMoveObserver = 0;
};
