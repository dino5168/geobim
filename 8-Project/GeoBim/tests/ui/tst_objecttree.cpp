#include "core/Project.h"
#include "core/SampleProject.h"
#include "ui/ObjectTreePanel.h"
#include "ui/PropertyPanel.h"

#include <QAbstractItemModel>
#include <QTest>

using namespace geobim;

namespace
{
// 在樹中依顯示文字找項目（深度優先）
QModelIndex findItem(const QAbstractItemModel* model, const QString& text, const QModelIndex& parent = {})
{
    for (int r = 0; r < model->rowCount(parent); ++r) {
        const QModelIndex index = model->index(r, 0, parent);
        if (index.data().toString() == text) {
            return index;
        }
        if (const QModelIndex found = findItem(model, text, index); found.isValid()) {
            return found;
        }
    }
    return {};
}

// 屬性表中某個屬性的值
QString propertyValue(const PropertyPanel& panel, const QString& name)
{
    const QAbstractItemModel* model = panel.model();
    for (int r = 0; r < model->rowCount(); ++r) {
        if (model->index(r, 0).data().toString() == name) {
            return model->index(r, 1).data().toString();
        }
    }
    return {};
}
}  // namespace

class TestObjectTree : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        m_project = SampleProject::create();
        m_tree    = std::make_unique<ObjectTreePanel>(*m_project);
        m_props   = std::make_unique<PropertyPanel>();
        connect(m_tree.get(), &ObjectTreePanel::currentPropertiesChanged, m_props.get(), &PropertyPanel::setProperties);
        m_tree->selectRoot();
    }

    void cleanup()
    {
        m_tree.reset();
        m_props.reset();
        m_project.reset();
    }

    void treeShowsProjectContents()
    {
        const QAbstractItemModel* model = m_tree->model();
        const QModelIndex root = model->index(0, 0);
        QCOMPARE(root.data().toString(), m_project->name());
        QCOMPARE(model->rowCount(root), 3);  // 資料、網格、圖層
        for (const char* name : { "鑽孔點", "測試曲面", "色彩填色", "等值線", "色階圖例" }) {
            QVERIFY2(findItem(model, QString::fromUtf8(name)).isValid(), name);
        }
    }

    void rootSelectedInitially()
    {
        QCOMPARE(propertyValue(*m_props, QStringLiteral("名稱")), m_project->name());
        QCOMPARE(propertyValue(*m_props, QStringLiteral("圖層數")), QStringLiteral("3"));
    }

    void selectingItemUpdatesProperties()
    {
        m_tree->setCurrentIndex(findItem(m_tree->model(), QStringLiteral("測試曲面")));
        QCOMPARE(propertyValue(*m_props, QStringLiteral("網格大小")), QStringLiteral("121 × 121"));

        m_tree->setCurrentIndex(findItem(m_tree->model(), QStringLiteral("鑽孔點")));
        QCOMPARE(propertyValue(*m_props, QStringLiteral("點數")), QStringLiteral("128"));

        m_tree->setCurrentIndex(findItem(m_tree->model(), QStringLiteral("圖層")));
        QCOMPARE(propertyValue(*m_props, QStringLiteral("項目數")), QStringLiteral("3"));
    }

    void layerVisibilityChangeRefreshesProperties()
    {
        m_tree->setCurrentIndex(findItem(m_tree->model(), QStringLiteral("等值線")));
        QCOMPARE(propertyValue(*m_props, QStringLiteral("顯示")), QStringLiteral("是"));

        m_project->setLayerVisible(SampleProject::kContourLayerId, false);
        QCOMPARE(propertyValue(*m_props, QStringLiteral("顯示")), QStringLiteral("否"));
    }

    void itemPathsListWholeTree()
    {
        const QString root = m_project->name();
        const QStringList paths = m_tree->itemPaths();
        QCOMPARE(paths.size(), 9);   // 專案、3 個資料夾、鑽孔點、測試曲面、3 個圖層
        QCOMPARE(paths.first(), root);
        QVERIFY(paths.contains(root + QStringLiteral("/圖層/等值線")));
    }

    void findPathsMatchesSuffix()
    {
        const QString contour = m_project->name() + QStringLiteral("/圖層/等值線");
        QCOMPARE(m_tree->findPaths(QStringLiteral("等值線")), QStringList{ contour });
        QCOMPARE(m_tree->findPaths(QStringLiteral("圖層/等值線")), QStringList{ contour });
        QCOMPARE(m_tree->findPaths(contour), QStringList{ contour });
        QVERIFY(m_tree->findPaths(QStringLiteral("值線")).isEmpty());   // 只比對完整的一段
        QVERIFY(m_tree->findPaths(QStringLiteral("不存在")).isEmpty());
    }

    void selectPathUpdatesProperties()
    {
        const QString grid = m_project->name() + QStringLiteral("/網格/測試曲面");
        QVERIFY(m_tree->selectPath(grid));
        QCOMPARE(m_tree->currentPath(), grid);
        QCOMPARE(propertyValue(*m_props, QStringLiteral("網格大小")), QStringLiteral("121 × 121"));

        QVERIFY(!m_tree->selectPath(QStringLiteral("不存在/項目")));
        QCOMPARE(m_tree->currentPath(), grid);   // 選取不變
    }

    void propertyPanelReadsBackRows()
    {
        const PropertyList rows = m_props->properties();
        QCOMPARE(rows, m_project->properties());
    }

    void projectDeletedBeforePanel()
    {
        // 主視窗解構時專案比面板先刪除：之後的選取變化不能存取已刪除的專案
        m_project.reset();
        m_tree->setCurrentIndex(findItem(m_tree->model(), QStringLiteral("測試曲面")));
        QCOMPARE(m_props->model()->rowCount(), 0);
    }

private:
    std::unique_ptr<Project> m_project;
    std::unique_ptr<ObjectTreePanel> m_tree;
    std::unique_ptr<PropertyPanel> m_props;
};

QTEST_MAIN(TestObjectTree)
#include "tst_objecttree.moc"
