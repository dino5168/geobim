#include "core/Layer.h"

namespace geobim
{
Layer::Layer(QString id, QString name, LayerKind kind, QString gridName)
    : m_id(std::move(id))
    , m_name(std::move(name))
    , m_kind(kind)
    , m_gridName(std::move(gridName))
{
}

PropertyList Layer::properties() const
{
    PropertyList list = {
        { QStringLiteral("名稱"), m_name },
        { QStringLiteral("類型"), QStringLiteral("圖層") },
        { QStringLiteral("圖層種類"), kindName(m_kind) },
        { QStringLiteral("來源"), m_gridName },
        { QStringLiteral("顯示"), m_visible ? QStringLiteral("是") : QStringLiteral("否") },
    };
    if (m_kind == LayerKind::Contour) {
        list.append({ QStringLiteral("等值線數"), QString::number(m_contourIntervals - 1) });
    }
    return list;
}

QString Layer::kindName(LayerKind kind)
{
    switch (kind) {
    case LayerKind::Surface:   return QStringLiteral("色彩填色");
    case LayerKind::Contour:   return QStringLiteral("等值線");
    case LayerKind::ScalarBar: return QStringLiteral("色階圖例");
    }
    return {};
}
}  // namespace geobim
