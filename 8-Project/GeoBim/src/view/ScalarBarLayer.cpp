#include "view/ScalarBarLayer.h"

#include "view/MapStyle.h"

#include <vtkRenderer.h>
#include <vtkScalarsToColors.h>
#include <vtkTextProperty.h>

ScalarBarLayer::ScalarBarLayer(QString id, vtkScalarsToColors* lut, const char* title)
    : MapLayer(std::move(id))
{
    m_scalarBar = vtkSmartPointer<vtkScalarBarActor>::New();
    m_scalarBar->SetLookupTable(lut);
    m_scalarBar->SetTitle(title);
    m_scalarBar->SetNumberOfLabels(7);
    m_scalarBar->SetLabelFormat("%.2f");
    m_scalarBar->SetPosition(0.90, 0.10);
    m_scalarBar->SetWidth(0.07);
    m_scalarBar->SetHeight(0.80);
    m_scalarBar->SetBarRatio(0.25);
    // 固定字型大小；預設會依圖例框大小自動縮放，標題會大得不成比例
    m_scalarBar->UnconstrainedFontSizeOn();
    for (vtkTextProperty* text : { m_scalarBar->GetTitleTextProperty(), m_scalarBar->GetLabelTextProperty() }) {
        text->SetColor(MapStyle::kText[0], MapStyle::kText[1], MapStyle::kText[2]);
        text->ShadowOff();
        text->ItalicOff();
        text->BoldOff();
    }
    m_scalarBar->GetTitleTextProperty()->SetFontSize(16);
    m_scalarBar->GetLabelTextProperty()->SetFontSize(13);
}

void ScalarBarLayer::addTo(vtkRenderer* renderer) { renderer->AddViewProp(m_scalarBar); }
void ScalarBarLayer::removeFrom(vtkRenderer* renderer) { renderer->RemoveViewProp(m_scalarBar); }
void ScalarBarLayer::setVisible(bool visible) { m_scalarBar->SetVisibility(visible); }
bool ScalarBarLayer::isVisible() const { return m_scalarBar->GetVisibility() != 0; }
