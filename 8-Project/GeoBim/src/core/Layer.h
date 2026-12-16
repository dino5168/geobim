#pragma once

#include "core/Property.h"

#include <QString>

namespace geobim
{
enum class LayerKind
{
    Surface,    // 色彩填色
    Contour,    // 等值線
    ScalarBar,  // 色階圖例
};

// 圖層的資料描述：顯示哪個網格、用哪種方式、是否顯示。
// 實際的 VTK 繪製由 view 層的 MapLayer 依這份描述建立。
class Layer
{
public:
    Layer(QString id, QString name, LayerKind kind, QString gridName);

    // 識別字（與 view 的 MapLayer id 相同）
    const QString& id() const { return m_id; }
    const QString& name() const { return m_name; }
    LayerKind kind() const { return m_kind; }

    // 資料來源：Project 裡的網格名稱
    const QString& gridName() const { return m_gridName; }

    bool isVisible() const { return m_visible; }
    void setVisible(bool visible) { m_visible = visible; }

    // 等值線分段數（只有 Contour 使用）：把範圍平均分成 n 段，畫中間的 n - 1 條線
    int contourIntervals() const { return m_contourIntervals; }
    void setContourIntervals(int intervals) { m_contourIntervals = intervals; }

    PropertyList properties() const;

    static QString kindName(LayerKind kind);

private:
    QString m_id;
    QString m_name;
    LayerKind m_kind;
    QString m_gridName;
    bool m_visible = true;
    int m_contourIntervals = 12;
};
}  // namespace geobim
