#include "ui/ObjectTreePanel.h"

#include "core/Project.h"

#include <QItemSelectionModel>
#include <QStandardItemModel>

#include <functional>

namespace
{
// 項目上存放的資料：物件種類（NodeKind）與在 Project 中的索引
constexpr int kKindRole  = Qt::UserRole + 1;
constexpr int kIndexRole = Qt::UserRole + 2;

geobim::PropertyList folderProperties(int count)
{
    return { { QStringLiteral("類型"), QStringLiteral("資料夾") },
             { QStringLiteral("項目數"), QString::number(count) } };
}
}  // namespace

ObjectTreePanel::ObjectTreePanel(const geobim::Project& project, QWidget* parent)
    : QTreeView(parent)
    , m_project(&project)
{
    m_model = new QStandardItemModel(this);
    populate();

    setModel(m_model);
    setHeaderHidden(true);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    expandAll();

    setSelectionMode(QAbstractItemView::SingleSelection);
    // 監聽選取而不是 currentChanged：滑鼠、鍵盤與 UI Automation 的選取都會觸發
    connect(selectionModel(), &QItemSelectionModel::selectionChanged, this, &ObjectTreePanel::emitCurrentProperties);
    // 圖層顯示切換後，若正在看該圖層（或專案），屬性表要更新「顯示」欄
    connect(&project, &geobim::Project::layerVisibilityChanged, this, &ObjectTreePanel::emitCurrentProperties);
}

void ObjectTreePanel::selectRoot()
{
    setCurrentIndex(m_model->index(0, 0));
}

QStringList ObjectTreePanel::itemPaths() const
{
    QStringList paths;
    const std::function<void(const QModelIndex&)> visit = [&](const QModelIndex& parent) {
        for (int r = 0; r < m_model->rowCount(parent); ++r) {
            const QModelIndex index = m_model->index(r, 0, parent);
            paths << pathOf(index);
            visit(index);
        }
    };
    visit({});
    return paths;
}

QStringList ObjectTreePanel::findPaths(const QString& path) const
{
    QStringList matches;
    for (const QString& full : itemPaths()) {
        if (full == path || full.endsWith(QLatin1Char('/') + path)) {
            matches << full;
        }
    }
    return matches;
}

bool ObjectTreePanel::selectPath(const QString& fullPath)
{
    const QModelIndex index = indexOfPath(fullPath);
    if (!index.isValid()) {
        return false;
    }
    setCurrentIndex(index);
    scrollTo(index);
    return true;
}

QString ObjectTreePanel::currentPath() const
{
    const QModelIndexList selected = selectionModel()->selectedIndexes();
    return selected.isEmpty() ? QString() : pathOf(selected.first());
}

QString ObjectTreePanel::pathOf(const QModelIndex& index) const
{
    QStringList parts;
    for (QModelIndex i = index; i.isValid(); i = i.parent()) {
        parts.prepend(i.data().toString());
    }
    return parts.join(QLatin1Char('/'));
}

QModelIndex ObjectTreePanel::indexOfPath(const QString& fullPath) const
{
    QModelIndex current;
    for (const QString& part : fullPath.split(QLatin1Char('/'))) {
        QModelIndex next;
        for (int r = 0; r < m_model->rowCount(current); ++r) {
            const QModelIndex child = m_model->index(r, 0, current);
            if (child.data().toString() == part) {
                next = child;
                break;
            }
        }
        if (!next.isValid()) {
            return {};
        }
        current = next;
    }
    return current;
}

void ObjectTreePanel::populate()
{
    const geobim::Project& p = *m_project;
    QStandardItem* root    = m_model->invisibleRootItem();
    QStandardItem* project = addItem(root, p.name(), QStyle::SP_DirHomeIcon, NodeKind::Project);

    QStandardItem* datasets = addItem(project, QStringLiteral("資料"), QStyle::SP_DirIcon, NodeKind::DatasetFolder);
    for (int i = 0; i < p.datasetCount(); ++i) {
        addItem(datasets, p.dataset(i).name(), QStyle::SP_FileIcon, NodeKind::Dataset, i);
    }

    QStandardItem* grids = addItem(project, QStringLiteral("網格"), QStyle::SP_DirIcon, NodeKind::GridFolder);
    for (int i = 0; i < p.gridCount(); ++i) {
        addItem(grids, p.grid(i).name(), QStyle::SP_FileDialogContentsView, NodeKind::Grid, i);
    }

    QStandardItem* layers = addItem(project, QStringLiteral("圖層"), QStyle::SP_DirIcon, NodeKind::LayerFolder);
    for (int i = 0; i < p.layerCount(); ++i) {
        addItem(layers, p.layer(i).name(), QStyle::SP_FileDialogListView, NodeKind::Layer, i);
    }
}

QStandardItem* ObjectTreePanel::addItem(QStandardItem* parent, const QString& text, QStyle::StandardPixmap icon,
                                        NodeKind kind, int index)
{
    auto* item = new QStandardItem(style()->standardIcon(icon), text);
    item->setData(static_cast<int>(kind), kKindRole);
    item->setData(index, kIndexRole);
    parent->appendRow(item);
    return item;
}

geobim::PropertyList ObjectTreePanel::propertiesOf(const QModelIndex& index) const
{
    if (!index.isValid() || !m_project) {
        return {};
    }
    const geobim::Project& p = *m_project;
    const int i = index.data(kIndexRole).toInt();
    switch (static_cast<NodeKind>(index.data(kKindRole).toInt())) {
    case NodeKind::Project:       return p.properties();
    case NodeKind::DatasetFolder: return folderProperties(p.datasetCount());
    case NodeKind::Dataset:       return p.dataset(i).properties();
    case NodeKind::GridFolder:    return folderProperties(p.gridCount());
    case NodeKind::Grid:          return p.grid(i).properties();
    case NodeKind::LayerFolder:   return folderProperties(p.layerCount());
    case NodeKind::Layer:         return p.layer(i).properties();
    }
    return {};
}

void ObjectTreePanel::emitCurrentProperties()
{
    const QModelIndexList selected = selectionModel()->selectedIndexes();
    emit currentPropertiesChanged(propertiesOf(selected.isEmpty() ? QModelIndex() : selected.first()));
}
