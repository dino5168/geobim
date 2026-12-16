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

private:
    QStandardItemModel* m_model = nullptr;
};
