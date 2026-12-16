#include "core/Project.h"

#include <QtGlobal>

namespace geobim
{
Project::Project(QString name, QObject* parent)
    : QObject(parent)
    , m_name(std::move(name))
{
}

Project::~Project() = default;

Dataset* Project::addDataset(Dataset dataset)
{
    m_datasets.push_back(std::make_unique<Dataset>(std::move(dataset)));
    return m_datasets.back().get();
}

Grid* Project::addGrid(Grid grid)
{
    Q_ASSERT(!findGrid(grid.name()));
    m_grids.push_back(std::make_unique<Grid>(std::move(grid)));
    return m_grids.back().get();
}

const Grid* Project::findGrid(const QString& name) const
{
    for (const auto& grid : m_grids) {
        if (grid->name() == name) {
            return grid.get();
        }
    }
    return nullptr;
}

Layer* Project::addLayer(Layer layer)
{
    Q_ASSERT(!findLayer(layer.id()));
    m_layers.push_back(std::make_unique<Layer>(std::move(layer)));
    return m_layers.back().get();
}

const Layer* Project::findLayer(const QString& id) const
{
    for (const auto& layer : m_layers) {
        if (layer->id() == id) {
            return layer.get();
        }
    }
    return nullptr;
}

bool Project::setLayerVisible(const QString& id, bool visible)
{
    for (const auto& layer : m_layers) {
        if (layer->id() == id) {
            if (layer->isVisible() != visible) {
                layer->setVisible(visible);
                emit layerVisibilityChanged(id, visible);
            }
            return true;
        }
    }
    return false;
}

PropertyList Project::properties() const
{
    return {
        { QStringLiteral("名稱"), m_name },
        { QStringLiteral("座標系統"), m_coordinateSystem },
        { QStringLiteral("長度單位"), m_lengthUnit },
        { QStringLiteral("點資料數"), QString::number(datasetCount()) },
        { QStringLiteral("網格數"), QString::number(gridCount()) },
        { QStringLiteral("圖層數"), QString::number(layerCount()) },
    };
}
}  // namespace geobim
