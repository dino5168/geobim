#pragma once

#include "core/Property.h"

#include <QTableView>

class QStandardItemModel;

// 屬性表：顯示「屬性 / 值」兩欄，唯讀
class PropertyPanel : public QTableView
{
    Q_OBJECT

public:
    explicit PropertyPanel(QWidget* parent = nullptr);

    void setProperties(const geobim::PropertyList& properties);

    // 目前顯示的內容（給腳本與測試讀取）
    geobim::PropertyList properties() const;

private:
    QStandardItemModel* m_model = nullptr;
};
