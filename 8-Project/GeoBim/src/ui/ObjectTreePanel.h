#pragma once

#include <QStyle>
#include <QTreeView>

class QStandardItem;
class QStandardItemModel;

// 物件樹：目前顯示假資料（R4 改用資料模型）。選取項目改變時送出該項目的屬性。
class ObjectTreePanel : public QTreeView
{
    Q_OBJECT

public:
    explicit ObjectTreePanel(QWidget* parent = nullptr);

    // 選取根節點（專案）。在連接 currentPropertiesChanged 之後呼叫，屬性表才會收到初始內容。
    void selectRoot();

signals:
    // properties 的格式為 [名稱1, 值1, 名稱2, 值2, ...]
    void currentPropertiesChanged(const QStringList& properties);

private:
    void populate();
    QStandardItem* addItem(QStandardItem* parent, const QString& text, QStyle::StandardPixmap icon,
                           const QStringList& properties);

    QStandardItemModel* m_model = nullptr;
};
