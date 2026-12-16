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
}
