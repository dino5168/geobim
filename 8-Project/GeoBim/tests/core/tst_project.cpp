#include "core/Project.h"
#include "core/SampleProject.h"

#include <QSignalSpy>
#include <QTest>

using namespace geobim;

class TestProject : public QObject
{
    Q_OBJECT

private slots:
    void addAndFind()
    {
        Project project(QStringLiteral("p"));
        project.addGrid(Grid(QStringLiteral("g1"), 2, 2, { 0, 1 }, { 0, 1 }));
        project.addLayer(Layer(QStringLiteral("l1"), QStringLiteral("圖層 1"), LayerKind::Surface, QStringLiteral("g1")));

        QCOMPARE(project.gridCount(), 1);
        QVERIFY(project.findGrid(QStringLiteral("g1")));
        QVERIFY(!project.findGrid(QStringLiteral("none")));
        QCOMPARE(project.findLayer(QStringLiteral("l1"))->gridName(), QStringLiteral("g1"));
        QVERIFY(!project.findLayer(QStringLiteral("none")));
    }

    void setLayerVisibleEmitsOnlyOnChange()
    {
        Project project(QStringLiteral("p"));
        project.addLayer(Layer(QStringLiteral("l1"), QStringLiteral("圖層 1"), LayerKind::Contour, QStringLiteral("g")));
        QSignalSpy spy(&project, &Project::layerVisibilityChanged);

        QVERIFY(project.setLayerVisible(QStringLiteral("l1"), true));   // 已經是顯示：不送訊號
        QCOMPARE(spy.count(), 0);

        QVERIFY(project.setLayerVisible(QStringLiteral("l1"), false));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.at(0).at(0).toString(), QStringLiteral("l1"));
        QCOMPARE(spy.at(0).at(1).toBool(), false);
        QVERIFY(!project.findLayer(QStringLiteral("l1"))->isVisible());

        QVERIFY(!project.setLayerVisible(QStringLiteral("none"), false));  // 找不到圖層
        QCOMPARE(spy.count(), 1);
    }

    void layerPropertiesReflectVisibility()
    {
        Layer layer(QStringLiteral("c"), QStringLiteral("等值線"), LayerKind::Contour, QStringLiteral("g"));
        QVERIFY(layer.properties().contains(Property{ QStringLiteral("顯示"), QStringLiteral("是") }));
        QVERIFY(layer.properties().contains(Property{ QStringLiteral("等值線數"), QStringLiteral("11") }));
        layer.setVisible(false);
        QVERIFY(layer.properties().contains(Property{ QStringLiteral("顯示"), QStringLiteral("否") }));
    }

    void sampleProjectContents()
    {
        const auto project = SampleProject::create();
        QCOMPARE(project->datasetCount(), 1);
        QCOMPARE(project->dataset(0).pointCount(), 128);

        QCOMPARE(project->gridCount(), 1);
        const Grid& grid = project->grid(0);
        QCOMPARE(grid.nx(), 121);
        QCOMPARE(grid.ny(), 121);
        const Range z = grid.zRange();
        QVERIFY(z.min >= -1.2 && z.min < -1.19);
        QVERIFY(z.max <= 1.2 && z.max > 1.19);

        // 三個圖層，ID 與 Ribbon 開關一致，來源網格都存在，預設都顯示
        QCOMPARE(project->layerCount(), 3);
        for (const QString& id : { SampleProject::kSurfaceLayerId, SampleProject::kContourLayerId,
                                   SampleProject::kScalarBarLayerId }) {
            const Layer* layer = project->findLayer(id);
            QVERIFY2(layer, qPrintable(id));
            QVERIFY(project->findGrid(layer->gridName()));
            QVERIFY(layer->isVisible());
        }
    }
};

QTEST_GUILESS_MAIN(TestProject)
#include "tst_project.moc"
