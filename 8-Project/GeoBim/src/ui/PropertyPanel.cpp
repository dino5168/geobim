#include "ui/PropertyPanel.h"

#include <QHeaderView>
#include <QStandardItemModel>

PropertyPanel::PropertyPanel(QWidget* parent)
    : QTableView(parent)
{
    m_model = new QStandardItemModel(0, 2, this);
    m_model->setHorizontalHeaderLabels({ QStringLiteral("屬性"), QStringLiteral("值") });

    setModel(m_model);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setSelectionBehavior(QAbstractItemView::SelectRows);
    verticalHeader()->hide();
    horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    horizontalHeader()->setStretchLastSection(true);
}

void PropertyPanel::setProperties(const geobim::PropertyList& properties)
{
    m_model->removeRows(0, m_model->rowCount());

    for (const geobim::Property& property : properties) {
        m_model->appendRow({ new QStandardItem(property.name), new QStandardItem(property.value) });
    }
    // ResizeToContents 在面板關閉再開啟後不會自動重算（第一欄會停在之前的寬度而被截斷），這裡主動重算
    resizeColumnToContents(0);
}

geobim::PropertyList PropertyPanel::properties() const
{
    geobim::PropertyList list;
    for (int r = 0; r < m_model->rowCount(); ++r) {
        list.append({ m_model->index(r, 0).data().toString(), m_model->index(r, 1).data().toString() });
    }
    return list;
}
