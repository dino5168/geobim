#pragma once

#include <QTableView>

class QStandardItemModel;

// 屬性表：顯示「屬性 / 值」兩欄，唯讀
class PropertyPanel : public QTableView
{
    Q_OBJECT

public:
    explicit PropertyPanel(QWidget* parent = nullptr);

    // properties 的格式為 [名稱1, 值1, 名稱2, 值2, ...]
    void setProperties(const QStringList& properties);

private:
    QStandardItemModel* m_model = nullptr;
};
