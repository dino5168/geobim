#include "view/ContourLayer.h"

#include "view/MapStyle.h"

#include <vtkContourFilter.h>
#include <vtkNew.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>

ContourLayer::ContourLayer(QString id, vtkPolyData* surface, double scalarMin, double scalarMax, int intervals)
    : MapLayer(std::move(id))
{
    vtkNew<vtkContourFilter> contour;
    contour->SetInputData(surface);
    const double step = (scalarMax - scalarMin) / intervals;
    contour->SetNumberOfContours(intervals - 1);
    for (int i = 1; i < intervals; ++i) {
        contour->SetValue(i - 1, scalarMin + i * step);
    }

    vtkNew<vtkPolyDataMapper> mapper;
    mapper->SetInputConnection(contour->GetOutputPort());
    mapper->ScalarVisibilityOff();

    m_actor = vtkSmartPointer<vtkActor>::New();
    m_actor->SetMapper(mapper);
    m_actor->GetProperty()->SetColor(MapStyle::kText[0], MapStyle::kText[1], MapStyle::kText[2]);
    m_actor->GetProperty()->SetLineWidth(1.5);
    m_actor->GetProperty()->LightingOff();
    m_actor->PickableOff();
}

void ContourLayer::addTo(vtkRenderer* renderer) { renderer->AddViewProp(m_actor); }
void ContourLayer::removeFrom(vtkRenderer* renderer) { renderer->RemoveViewProp(m_actor); }
void ContourLayer::setVisible(bool visible) { m_actor->SetVisibility(visible); }
bool ContourLayer::isVisible() const { return m_actor->GetVisibility() != 0; }
