#include "core/Dataset.h"

#include <QTest>

using geobim::Dataset;
using geobim::Range;

class TestDataset : public QObject
{
    Q_OBJECT

private slots:
    void emptyDataset()
    {
        const Dataset ds(QStringLiteral("空"), {});
        QCOMPARE(ds.pointCount(), 0);
        QCOMPARE(ds.xRange(), (Range{}));
        QCOMPARE(ds.zRange(), (Range{}));
    }

    void rangesCoverAllPoints()
    {
        const Dataset ds(QStringLiteral("鑽孔"), { { 1, 5, -2 }, { -3, 2, 4 }, { 0, 9, 0.5 } });
        QCOMPARE(ds.pointCount(), 3);
        QCOMPARE(ds.xRange(), (Range{ -3, 1 }));
        QCOMPARE(ds.yRange(), (Range{ 2, 9 }));
        QCOMPARE(ds.zRange(), (Range{ -2, 4 }));
    }

    void propertiesIncludeCountAndSource()
    {
        Dataset ds(QStringLiteral("鑽孔"), { { 0, 0, 0 }, { 1, 1, 1 } });
        ds.setSource(QStringLiteral("a.csv"));
        const auto props = ds.properties();
        QVERIFY(props.contains(geobim::Property{ QStringLiteral("點數"), QStringLiteral("2") }));
        QVERIFY(props.contains(geobim::Property{ QStringLiteral("來源"), QStringLiteral("a.csv") }));
    }
};

QTEST_GUILESS_MAIN(TestDataset)
#include "tst_dataset.moc"
