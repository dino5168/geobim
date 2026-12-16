#include "core/Grid.h"

#include <QTest>

using geobim::Grid;
using geobim::Range;

namespace
{
QString valueOf(const geobim::PropertyList& list, const QString& name)
{
    for (const auto& p : list) {
        if (p.name == name) {
            return p.value;
        }
    }
    return {};
}
}  // namespace

class TestGrid : public QObject
{
    Q_OBJECT

private slots:
    void constructorInitializesZeros()
    {
        const Grid grid(QStringLiteral("g"), 3, 4, { 0, 2 }, { 0, 3 });
        QCOMPARE(grid.nx(), 3);
        QCOMPARE(grid.ny(), 4);
        QCOMPARE(grid.nodeCount(), 12);
        QCOMPARE(grid.zRange(), (Range{ 0, 0 }));
    }

    void nodeCoordinatesAreEvenlySpaced()
    {
        const Grid grid(QStringLiteral("g"), 121, 121, { -6, 6 }, { -6, 6 });
        QCOMPARE(grid.x(0), -6.0);
        QCOMPARE(grid.x(60), 0.0);
        QCOMPARE(grid.x(120), 6.0);
        QCOMPARE(grid.y(0), -6.0);
        QCOMPARE(grid.y(120), 6.0);
        QVERIFY(qFuzzyCompare(grid.x(1) - grid.x(0), 0.1));
    }

    void setZAndZRange()
    {
        Grid grid(QStringLiteral("g"), 2, 2, { 0, 1 }, { 0, 1 });
        grid.setZ(0, 0, -3.5);
        grid.setZ(1, 1, 7.25);
        QCOMPARE(grid.z(0, 0), -3.5);
        QCOMPARE(grid.z(1, 0), 0.0);
        QCOMPARE(grid.z(1, 1), 7.25);
        QCOMPARE(grid.zRange(), (Range{ -3.5, 7.25 }));
    }

    void fromFunctionEvaluatesEachNode()
    {
        const Grid grid = Grid::fromFunction(QStringLiteral("plane"), 5, 3, { 0, 4 }, { 10, 12 },
                                             [](double x, double y) { return 2 * x + y; });
        for (int j = 0; j < grid.ny(); ++j) {
            for (int i = 0; i < grid.nx(); ++i) {
                QCOMPARE(grid.z(i, j), 2 * grid.x(i) + grid.y(j));
            }
        }
        QCOMPARE(grid.zRange(), (Range{ 10, 20 }));
    }

    void propertiesDescribeGrid()
    {
        Grid grid = Grid::fromFunction(QStringLiteral("測試曲面"), 121, 121, { -6, 6 }, { -6, 6 },
                                       [](double x, double) { return x / 5; });
        grid.setDescription(QStringLiteral("z = x / 5"));
        const auto props = grid.properties();
        QCOMPARE(valueOf(props, QStringLiteral("名稱")), QStringLiteral("測試曲面"));
        QCOMPARE(valueOf(props, QStringLiteral("網格大小")), QStringLiteral("121 × 121"));
        QCOMPARE(valueOf(props, QStringLiteral("X 範圍")), QStringLiteral("-6 ~ 6"));
        QCOMPARE(valueOf(props, QStringLiteral("Z 範圍")), QStringLiteral("-1.2 ~ 1.2"));
        QCOMPARE(valueOf(props, QStringLiteral("說明")), QStringLiteral("z = x / 5"));
    }

    void formatNumber()
    {
        QCOMPARE(geobim::formatNumber(6), QStringLiteral("6"));
        QCOMPARE(geobim::formatNumber(-0.0), QStringLiteral("0"));
        QCOMPARE(geobim::formatNumber(-1.19949), QStringLiteral("-1.199"));
        QCOMPARE(geobim::formatRange(-6, 6), QStringLiteral("-6 ~ 6"));
    }
};

QTEST_GUILESS_MAIN(TestGrid)
#include "tst_grid.moc"
