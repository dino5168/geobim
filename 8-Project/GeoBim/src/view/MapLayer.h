#pragma once

#include <QString>

#include <utility>
#include <vector>

class vtkProp;
class vtkRenderer;

// 地圖圖層介面：每個圖層自己建立並管理 VTK prop（actor、圖例等）。
// MapView 只負責把圖層加入 renderer、切換顯示與拾取，不需要知道圖層內部的 VTK 管線。
class MapLayer
{
public:
    explicit MapLayer(QString id) : m_id(std::move(id)) {}
    virtual ~MapLayer() = default;

    MapLayer(const MapLayer&) = delete;
    MapLayer& operator=(const MapLayer&) = delete;

    // 圖層識別字，MapView::setLayerVisible 等用它找圖層
    const QString& id() const { return m_id; }

    virtual void addTo(vtkRenderer* renderer) = 0;
    virtual void removeFrom(vtkRenderer* renderer) = 0;

    virtual void setVisible(bool visible) = 0;
    virtual bool isVisible() const = 0;

    // 可被滑鼠拾取的 prop（狀態列座標用）；預設沒有
    virtual std::vector<vtkProp*> pickableProps() const { return {}; }

private:
    QString m_id;
};
