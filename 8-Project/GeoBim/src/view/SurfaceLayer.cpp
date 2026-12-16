#include "view/SurfaceLayer.h"

#include <vtkNew.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkPolyDataNormals.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkScalarsToColors.h>

SurfaceLayer::SurfaceLayer(QString id, vtkPolyData* surface, vtkScalarsToColors* lut, double scalarMin, double scalarMax)
    : MapLayer(std::move(id))
{
    vtkNew<vtkPolyDataNormals> normals;
    normals->SetInputData(surface);
    normals->SplittingOff();

    vtkNew<vtkPolyDataMapper> mapper;
    mapper->SetInputConnection(normals->GetOutputPort());
    mapper->SetLookupTable(lut);
    mapper->SetScalarRange(scalarMin, scalarMax);
    mapper->ScalarVisibilityOn();
    // 把曲面往後推一點，避免與貼在曲面上的等值線互相遮蔽（z-fighting）
    mapper->SetResolveCoincidentTopologyToPolygonOffset();
    mapper->SetRelativeCoincidentTopologyPolygonOffsetParameters(1.0, 1.0);

    m_actor = vtkSmartPointer<vtkActor>::New();
    m_actor->SetMapper(mapper);
    m_actor->GetProperty()->SetSpecular(0.15);
}

void SurfaceLayer::addTo(vtkRenderer* renderer) { renderer->AddViewProp(m_actor); }
void SurfaceLayer::removeFrom(vtkRenderer* renderer) { renderer->RemoveViewProp(m_actor); }
void SurfaceLayer::setVisible(bool visible) { m_actor->SetVisibility(visible); }
bool SurfaceLayer::isVisible() const { return m_actor->GetVisibility() != 0; }
std::vector<vtkProp*> SurfaceLayer::pickableProps() const { return { m_actor.Get() }; }
