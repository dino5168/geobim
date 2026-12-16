#include "view/MapView.h"

#include "view/MapLayer.h"
#include "view/MapStyle.h"

#include <vtkCamera.h>
#include <vtkCommand.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkNew.h>
#include <vtkProp.h>
#include <vtkRenderWindowInteractor.h>

MapView::MapView(QWidget* parent)
    : QVTKOpenGLNativeWidget(parent)
{
    m_renderWindow = vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
    setRenderWindow(m_renderWindow);

    m_renderer = vtkSmartPointer<vtkRenderer>::New();
    m_renderer->SetBackground(MapStyle::kBgBottom[0], MapStyle::kBgBottom[1], MapStyle::kBgBottom[2]);
    m_renderer->SetBackground2(MapStyle::kBgTop[0], MapStyle::kBgTop[1], MapStyle::kBgTop[2]);
    m_renderer->GradientBackgroundOn();
    m_renderWindow->AddRenderer(m_renderer);

    // 滑鼠左鍵旋轉、中鍵平移、滾輪縮放
    vtkRenderWindowInteractor* interactor = m_renderWindow->GetInteractor();
    vtkNew<vtkInteractorStyleTrackballCamera> style;
    interactor->SetInteractorStyle(style);

    // 滑鼠移動時用 picker 取得圖層上的座標，給狀態列顯示；拾取清單由 addLayer 填入
    m_picker = vtkSmartPointer<vtkCellPicker>::New();
    m_picker->SetTolerance(0.0005);
    m_picker->PickFromListOn();
    m_mouseMoveObserver = interactor->AddObserver(vtkCommand::MouseMoveEvent, this, &MapView::onMouseMove);
}

MapView::~MapView()
{
    if (vtkRenderWindowInteractor* interactor = m_renderWindow->GetInteractor()) {
        interactor->RemoveObserver(m_mouseMoveObserver);
    }
}

MapLayer* MapView::addLayer(std::unique_ptr<MapLayer> layer)
{
    Q_ASSERT(layer && !this->layer(layer->id()));
    layer->addTo(m_renderer);
    for (vtkProp* prop : layer->pickableProps()) {
        m_picker->AddPickList(prop);
    }
    m_layers.push_back(std::move(layer));
    return m_layers.back().get();
}

MapLayer* MapView::layer(const QString& id) const
{
    for (const auto& layer : m_layers) {
        if (layer->id() == id) {
            return layer.get();
        }
    }
    return nullptr;
}

void MapView::setLayerVisible(const QString& id, bool visible)
{
    if (MapLayer* l = layer(id)) {
        l->setVisible(visible);
        render();
    }
}

void MapView::resetCamera()
{
    setViewPreset(ViewPreset::Iso);
}

void MapView::setViewPreset(ViewPreset preset)
{
    vtkCamera* camera = m_renderer->GetActiveCamera();
    camera->SetFocalPoint(0.0, 0.0, 0.0);

    constexpr double d = 10.0;  // 只決定方向，距離由 ResetCamera 重新計算
    switch (preset) {
    case ViewPreset::Top:
        camera->SetPosition(0.0, 0.0, d);
        camera->SetViewUp(0.0, 1.0, 0.0);
        break;
    case ViewPreset::Front:
        camera->SetPosition(0.0, -d, 0.0);
        camera->SetViewUp(0.0, 0.0, 1.0);
        break;
    case ViewPreset::Side:
        camera->SetPosition(d, 0.0, 0.0);
        camera->SetViewUp(0.0, 0.0, 1.0);
        break;
    case ViewPreset::Iso:
        camera->SetPosition(d, -d, d);
        camera->SetViewUp(0.0, 0.0, 1.0);
        break;
    }
    m_renderer->ResetCamera();
    render();
}

MapView::CameraState MapView::cameraState() const
{
    vtkCamera* camera = m_renderer->GetActiveCamera();
    CameraState state;
    camera->GetPosition(state.position.data());
    camera->GetFocalPoint(state.focalPoint.data());
    camera->GetViewUp(state.viewUp.data());
    return state;
}

void MapView::onMouseMove(vtkObject* /*caller*/, unsigned long /*eventId*/, void* /*callData*/)
{
    const int* pos = m_renderWindow->GetInteractor()->GetEventPosition();
    if (m_picker->Pick(pos[0], pos[1], 0.0, m_renderer) && m_picker->GetCellId() >= 0) {
        const double* p = m_picker->GetPickPosition();
        emit cursorWorldPositionChanged(p[0], p[1], p[2]);
    } else {
        emit cursorLeftSurface();
    }
}

void MapView::render()
{
    m_renderWindow->Render();
}
