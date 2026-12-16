#pragma once

#include "core/Property.h"

#include <QPointer>
#include <QStyle>
#include <QTreeView>

class QStandardItem;
class QStandardItemModel;

namespace geobim
{
class Project;
}

// 物件樹：顯示 Project 的內容（專案 → 資料 / 網格 / 圖層）。
// 選取項目改變、或選取中的物件內容改變時，送出該物件的屬性。
class ObjectTreePanel : public QTreeView
{
    Q_OBJECT

public:
    explicit ObjectTreePanel(const geobim::Project& project, QWidget* parent = nullptr);

    // 選取根節點（專案）。在連接 currentPropertiesChanged 之後呼叫，屬性表才會收到初始內容。
    void selectRoot();

    // ---- 用路徑操作（給腳本與測試）----
    // 路徑是從根到項目的顯示文字，用 "/" 連接，例如「GeoBim 範例專案/圖層/等值線」

    // 所有項目的完整路徑（深度優先）
    QStringList itemPaths() const;

    // 找出符合的完整路徑：完全相同，或結尾是「/<path>」（例如「等值線」「圖層/等值線」）
    QStringList findPaths(const QString& path) const;

    // 選取完整路徑對應的項目；找不到時回傳 false
    bool selectPath(const QString& fullPath);

    // 目前選取項目的完整路徑；沒有選取時是空字串
    QString currentPath() const;

signals:
    void currentPropertiesChanged(const geobim::PropertyList& properties);

private:
    // 每個項目代表的物件種類；與 index 一起找出 Project 裡的物件
    enum class NodeKind
    {
        Project,
        DatasetFolder,
        Dataset,
        GridFolder,
        Grid,
        LayerFolder,
        Layer,
    };

    void populate();
    QString pathOf(const QModelIndex& index) const;
    QModelIndex indexOfPath(const QString& fullPath) const;
    QStandardItem* addItem(QStandardItem* parent, const QString& text, QStyle::StandardPixmap icon, NodeKind kind,
                           int index = -1);
    geobim::PropertyList propertiesOf(const QModelIndex& index) const;
    void emitCurrentProperties();

    // 用 QPointer：主視窗解構時專案可能比面板先被刪除
    QPointer<const geobim::Project> m_project;
    QStandardItemModel* m_model = nullptr;
};
