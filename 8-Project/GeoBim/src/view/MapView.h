#pragma once

#include <QVTKOpenGLNativeWidget.h>

#include <vtkCellPicker.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>

#include <array>
#include <memory>
#include <vector>

class MapLayer;
class vtkObject;

// 中央的 VTK 地圖視圖：只管理圖層清單與相機，圖層內容由各 MapLayer 負責
class MapView : public QVTKOpenGLNativeWidget
{
    Q_OBJECT

public:
    enum class ViewPreset { Top, Front, Side, Iso };

    struct CameraState
    {
        std::array<double, 3> position{};
        std::array<double, 3> focalPoint{};
        std::array<double, 3> viewUp{};
    };

    explicit MapView(QWidget* parent = nullptr);
    ~MapView() override;

    // ---- 圖層 ----
    // 加入圖層（依加入順序繪製）；圖層的 pickableProps 會加入滑鼠拾取清單
    MapLayer* addLayer(std::unique_ptr<MapLayer> layer);
    MapLayer* layer(const QString& id) const;
    void setLayerVisible(const QString& id, bool visible);

    // ---- 相機 ----
    void resetCamera();
    void setViewPreset(ViewPreset preset);
    CameraState cameraState() const;

signals:
    // 滑鼠在可拾取的圖層上時送出世界座標；離開時送出 cursorLeftSurface
    void cursorWorldPositionChanged(double x, double y, double z);
    void cursorLeftSurface();

private:
    void onMouseMove(vtkObject* caller, unsigned long eventId, void* callData);
    void render();

    vtkSmartPointer<vtkGenericOpenGLRenderWindow> m_renderWindow;
    vtkSmartPointer<vtkRenderer> m_renderer;
    vtkSmartPointer<vtkCellPicker> m_picker;
    std::vector<std::unique_ptr<MapLayer>> m_layers;
    unsigned long m_mouseMoveObserver = 0;
};
