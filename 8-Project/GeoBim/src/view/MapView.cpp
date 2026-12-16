#include "view/MapView.h"

#include <vtkCamera.h>
#include <vtkCommand.h>
#include <vtkContourFilter.h>
#include <vtkDoubleArray.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkLookupTable.h>
#include <vtkNew.h>
#include <vtkPlaneSource.h>
#include <vtkPointData.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkPolyDataNormals.h>
#include <vtkProperty.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkTextProperty.h>

#include <cmath>

namespace
{
constexpr double kExtent     = 6.0;   // 曲面範圍：x、y 都是 -6 ~ 6
constexpr int    kResolution = 120;   // 每邊 120 格（121 個點）
constexpr double kZScale     = 1.2;   // z = kZScale · sin(x) · cos(y)
constexpr int    kContourIntervals = 12;

// 主題色（與 QSS 一致）
constexpr double kBgBottom[3] = { 0x1b / 255.0, 0x22 / 255.0, 0x26 / 255.0 };  // #1b2226
constexpr double kBgTop[3]    = { 0x23 / 255.0, 0x2b / 255.0, 0x30 / 255.0 };  // #232b30
constexpr double kText[3]     = { 0xe6 / 255.0, 0xea / 255.0, 0xed / 255.0 };  // #e6eaed
}  // namespace

MapView::MapView(QWidget* parent)
    : QVTKOpenGLNativeWidget(parent)
{
    m_renderWindow = vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
    setRenderWindow(m_renderWindow);

    m_renderer = vtkSmartPointer<vtkRenderer>::New();
    m_renderer->SetBackground(kBgBottom[0], kBgBottom[1], kBgBottom[2]);
    m_renderer->SetBackground2(kBgTop[0], kBgTop[1], kBgTop[2]);
    m_renderer->GradientBackgroundOn();
    m_renderWindow->AddRenderer(m_renderer);

    buildTestSurface();

    // 滑鼠左鍵旋轉、中鍵平移、滾輪縮放
    vtkRenderWindowInteractor* interactor = m_renderWindow->GetInteractor();
    vtkNew<vtkInteractorStyleTrackballCamera> style;
    interactor->SetInteractorStyle(style);

    // 滑鼠移動時用 picker 取得曲面上的座標，給狀態列顯示
    m_picker = vtkSmartPointer<vtkCellPicker>::New();
    m_picker->SetTolerance(0.0005);
    m_picker->PickFromListOn();
    m_picker->AddPickList(m_surfaceActor);
    m_mouseMoveObserver = interactor->AddObserver(vtkCommand::MouseMoveEvent, this, &MapView::onMouseMove);

    setViewPreset(ViewPreset::Iso);
}

MapView::~MapView()
{
    if (vtkRenderWindowInteractor* interactor = m_renderWindow->GetInteractor()) {
        interactor->RemoveObserver(m_mouseMoveObserver);
    }
}

void MapView::buildTestSurface()
{
    // 1. 規則網格平面，再依 z = sin(x)·cos(y) 抬高每個點
    vtkNew<vtkPlaneSource> plane;
    plane->SetOrigin(-kExtent, -kExtent, 0.0);
    plane->SetPoint1(kExtent, -kExtent, 0.0);
    plane->SetPoint2(-kExtent, kExtent, 0.0);
    plane->SetResolution(kResolution, kResolution);
    plane->Update();

    auto surface = vtkSmartPointer<vtkPolyData>::New();
    surface->DeepCopy(plane->GetOutput());
    surface->GetPointData()->RemoveArray("Normals");  // 平面的法向量在抬高後不再正確，下面重算

    vtkPoints* points  = surface->GetPoints();
    const vtkIdType n  = points->GetNumberOfPoints();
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
    surface->GetPointData()->SetScalars(elevation);

    // 2. 色階：藍（低）→ 紅（高）
    vtkNew<vtkLookupTable> lut;
    lut->SetHueRange(0.667, 0.0);
    lut->SetNumberOfTableValues(256);
    lut->SetTableRange(-kZScale, kZScale);
    lut->Build();

    // 3. 色彩填色曲面
    vtkNew<vtkPolyDataNormals> normals;
    normals->SetInputData(surface);
    normals->SplittingOff();

    vtkNew<vtkPolyDataMapper> surfaceMapper;
    surfaceMapper->SetInputConnection(normals->GetOutputPort());
    surfaceMapper->SetLookupTable(lut);
    surfaceMapper->SetScalarRange(-kZScale, kZScale);
    surfaceMapper->ScalarVisibilityOn();
    // 把曲面往後推一點，避免與貼在曲面上的等值線互相遮蔽（z-fighting）
    surfaceMapper->SetResolveCoincidentTopologyToPolygonOffset();
    surfaceMapper->SetRelativeCoincidentTopologyPolygonOffsetParameters(1.0, 1.0);

    m_surfaceActor = vtkSmartPointer<vtkActor>::New();
    m_surfaceActor->SetMapper(surfaceMapper);
    m_surfaceActor->GetProperty()->SetSpecular(0.15);
    m_renderer->AddActor(m_surfaceActor);

    // 4. 等值線：把 z 範圍平均分成 kContourIntervals 段
    vtkNew<vtkContourFilter> contour;
    contour->SetInputData(surface);
    const double step = 2.0 * kZScale / kContourIntervals;
    contour->SetNumberOfContours(kContourIntervals - 1);
    for (int i = 1; i < kContourIntervals; ++i) {
        contour->SetValue(i - 1, -kZScale + i * step);
    }

    vtkNew<vtkPolyDataMapper> contourMapper;
    contourMapper->SetInputConnection(contour->GetOutputPort());
    contourMapper->ScalarVisibilityOff();

    m_contourActor = vtkSmartPointer<vtkActor>::New();
    m_contourActor->SetMapper(contourMapper);
    m_contourActor->GetProperty()->SetColor(kText[0], kText[1], kText[2]);
    m_contourActor->GetProperty()->SetLineWidth(1.5);
    m_contourActor->GetProperty()->LightingOff();
    m_contourActor->PickableOff();
    m_renderer->AddActor(m_contourActor);

    // 5. 色階圖例（VTK 預設字型沒有中文，標題先用英文）
    m_scalarBar = vtkSmartPointer<vtkScalarBarActor>::New();
    m_scalarBar->SetLookupTable(lut);
    m_scalarBar->SetTitle("Z");
    m_scalarBar->SetNumberOfLabels(7);
    m_scalarBar->SetLabelFormat("%.2f");
    m_scalarBar->SetPosition(0.90, 0.10);
    m_scalarBar->SetWidth(0.07);
    m_scalarBar->SetHeight(0.80);
    m_scalarBar->SetBarRatio(0.25);
    // 固定字型大小；預設會依圖例框大小自動縮放，標題會大得不成比例
    m_scalarBar->UnconstrainedFontSizeOn();
    for (vtkTextProperty* text : { m_scalarBar->GetTitleTextProperty(), m_scalarBar->GetLabelTextProperty() }) {
        text->SetColor(kText[0], kText[1], kText[2]);
        text->ShadowOff();
        text->ItalicOff();
        text->BoldOff();
    }
    m_scalarBar->GetTitleTextProperty()->SetFontSize(16);
    m_scalarBar->GetLabelTextProperty()->SetFontSize(13);
    m_renderer->AddViewProp(m_scalarBar);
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

void MapView::setColorFillVisible(bool visible)
{
    m_surfaceActor->SetVisibility(visible);
    render();
}

void MapView::setContoursVisible(bool visible)
{
    m_contourActor->SetVisibility(visible);
    render();
}

void MapView::setScalarBarVisible(bool visible)
{
    m_scalarBar->SetVisibility(visible);
    render();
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
