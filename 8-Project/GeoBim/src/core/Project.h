#pragma once

#include "core/Dataset.h"
#include "core/Grid.h"
#include "core/Layer.h"
#include "core/Property.h"

#include <QObject>
#include <QString>

#include <memory>
#include <vector>

namespace geobim
{
// 專案：擁有點資料、網格與圖層。物件樹、屬性表、地圖圖層都從這裡取得內容。
// 加入的物件由 Project 擁有，回傳的指標在 Project 存在期間有效。
class Project : public QObject
{
    Q_OBJECT

public:
    explicit Project(QString name, QObject* parent = nullptr);
    ~Project() override;

    const QString& name() const { return m_name; }

    const QString& coordinateSystem() const { return m_coordinateSystem; }
    void setCoordinateSystem(QString crs) { m_coordinateSystem = std::move(crs); }

    const QString& lengthUnit() const { return m_lengthUnit; }
    void setLengthUnit(QString unit) { m_lengthUnit = std::move(unit); }

    // ---- 點資料 ----
    Dataset* addDataset(Dataset dataset);
    int datasetCount() const { return static_cast<int>(m_datasets.size()); }
    const Dataset& dataset(int index) const { return *m_datasets.at(index); }

    // ---- 網格（名稱不可重複）----
    Grid* addGrid(Grid grid);
    int gridCount() const { return static_cast<int>(m_grids.size()); }
    const Grid& grid(int index) const { return *m_grids.at(index); }
    const Grid* findGrid(const QString& name) const;

    // ---- 圖層（ID 不可重複，依加入順序繪製）----
    Layer* addLayer(Layer layer);
    int layerCount() const { return static_cast<int>(m_layers.size()); }
    const Layer& layer(int index) const { return *m_layers.at(index); }
    const Layer* findLayer(const QString& id) const;

    // 改變圖層顯示；狀態有變時送出 layerVisibilityChanged。找不到圖層時回傳 false。
    bool setLayerVisible(const QString& id, bool visible);

    PropertyList properties() const;

signals:
    void layerVisibilityChanged(const QString& id, bool visible);

private:
    QString m_name;
    QString m_coordinateSystem;
    QString m_lengthUnit;
    std::vector<std::unique_ptr<Dataset>> m_datasets;
    std::vector<std::unique_ptr<Grid>> m_grids;
    std::vector<std::unique_ptr<Layer>> m_layers;
};
}  // namespace geobim
