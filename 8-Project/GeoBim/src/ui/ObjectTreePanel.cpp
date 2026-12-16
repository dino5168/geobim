#include "ui/ObjectTreePanel.h"

#include <QItemSelectionModel>
#include <QStandardItemModel>

namespace
{
// 每個項目的屬性存在 item data，格式為 [名稱1, 值1, 名稱2, 值2, ...]
constexpr int kPropertiesRole = Qt::UserRole + 1;
}  // namespace

ObjectTreePanel::ObjectTreePanel(QWidget* parent)
    : QTreeView(parent)
{
    m_model = new QStandardItemModel(this);
    populate();

    setModel(m_model);
    setHeaderHidden(true);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    expandAll();

    connect(selectionModel(), &QItemSelectionModel::currentChanged, this, [this](const QModelIndex& current) {
        emit currentPropertiesChanged(current.data(kPropertiesRole).toStringList());
    });
}

void ObjectTreePanel::selectRoot()
{
    setCurrentIndex(m_model->index(0, 0));
}

void ObjectTreePanel::populate()
{
    QStandardItem* root = m_model->invisibleRootItem();

    // 假資料：之後由實際的專案資料取代
    QStandardItem* project = addItem(root, QStringLiteral("GeoBim 範例專案"), QStyle::SP_DirHomeIcon,
        { QStringLiteral("名稱"), QStringLiteral("GeoBim 範例專案"),
          QStringLiteral("座標系統"), QStringLiteral("TWD97 / TM2（假資料）"),
          QStringLiteral("長度單位"), QStringLiteral("公尺") });

    QStandardItem* data = addItem(project, QStringLiteral("資料"), QStyle::SP_DirIcon,
        { QStringLiteral("類型"), QStringLiteral("資料夾"), QStringLiteral("項目數"), QStringLiteral("1") });
    addItem(data, QStringLiteral("鑽孔點.csv"), QStyle::SP_FileIcon,
        { QStringLiteral("類型"), QStringLiteral("點資料（假資料）"),
          QStringLiteral("點數"), QStringLiteral("128"),
          QStringLiteral("欄位"), QStringLiteral("X, Y, Z") });

    QStandardItem* grids = addItem(project, QStringLiteral("網格"), QStyle::SP_DirIcon,
        { QStringLiteral("類型"), QStringLiteral("資料夾"), QStringLiteral("項目數"), QStringLiteral("1") });
    addItem(grids, QStringLiteral("測試曲面"), QStyle::SP_FileDialogContentsView,
        { QStringLiteral("類型"), QStringLiteral("規則網格"),
          QStringLiteral("網格大小"), QStringLiteral("121 × 121"),
          QStringLiteral("X 範圍"), QStringLiteral("-6 ~ 6"),
          QStringLiteral("Y 範圍"), QStringLiteral("-6 ~ 6"),
          QStringLiteral("Z 範圍"), QStringLiteral("-1.2 ~ 1.2"),
          QStringLiteral("公式"), QStringLiteral("z = 1.2 · sin(x) · cos(y)") });

    QStandardItem* layers = addItem(project, QStringLiteral("圖層"), QStyle::SP_DirIcon,
        { QStringLiteral("類型"), QStringLiteral("資料夾"), QStringLiteral("項目數"), QStringLiteral("3") });
    for (const QString& name : { QStringLiteral("色彩填色"), QStringLiteral("等值線"), QStringLiteral("色階圖例") }) {
        addItem(layers, name, QStyle::SP_FileDialogListView,
            { QStringLiteral("類型"), QStringLiteral("圖層"),
              QStringLiteral("來源"), QStringLiteral("測試曲面"),
              QStringLiteral("顯示切換"), QStringLiteral("Ribbon「地圖」分頁") });
    }
}

QStandardItem* ObjectTreePanel::addItem(QStandardItem* parent, const QString& text, QStyle::StandardPixmap icon,
                                        const QStringList& properties)
{
    auto* item = new QStandardItem(style()->standardIcon(icon), text);
    item->setData(properties, kPropertiesRole);
    parent->appendRow(item);
    return item;
}
