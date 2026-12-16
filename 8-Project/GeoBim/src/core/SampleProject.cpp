#include "core/SampleProject.h"

#include "core/Project.h"

#include <cmath>
#include <numbers>

namespace geobim::SampleProject
{
namespace
{
constexpr double kExtent     = 6.0;  // x、y 範圍 -6 ~ 6
constexpr int    kNodes      = 121;  // 每邊 121 個節點（120 格）
constexpr double kZScale     = 1.2;
constexpr int    kPointCount = 128;

double elevation(double x, double y)
{
    return kZScale * std::sin(x) * std::cos(y);
}

// 鑽孔點：在半徑 kExtent 的圓內用黃金角螺旋均勻分布（固定、可重現）
std::vector<Point3> samplePoints()
{
    const double goldenAngle = std::numbers::pi * (3.0 - std::sqrt(5.0));
    std::vector<Point3> points;
    points.reserve(kPointCount);
    for (int k = 0; k < kPointCount; ++k) {
        const double r     = kExtent * std::sqrt((k + 0.5) / kPointCount);
        const double theta = k * goldenAngle;
        const double x     = r * std::cos(theta);
        const double y     = r * std::sin(theta);
        points.push_back({ x, y, elevation(x, y) });
    }
    return points;
}
}  // namespace

std::unique_ptr<Project> create()
{
    auto project = std::make_unique<Project>(QStringLiteral("GeoBim 範例專案"));
    project->setCoordinateSystem(QStringLiteral("TWD97 / TM2"));
    project->setLengthUnit(QStringLiteral("公尺"));

    Dataset boreholes(QStringLiteral("鑽孔點"), samplePoints());
    boreholes.setSource(QStringLiteral("範例資料"));
    project->addDataset(std::move(boreholes));

    const QString gridName = QStringLiteral("測試曲面");
    Grid grid = Grid::fromFunction(gridName, kNodes, kNodes, { -kExtent, kExtent }, { -kExtent, kExtent }, elevation);
    grid.setDescription(QStringLiteral("z = 1.2 · sin(x) · cos(y)"));
    project->addGrid(std::move(grid));

    project->addLayer(Layer(kSurfaceLayerId, QStringLiteral("色彩填色"), LayerKind::Surface, gridName));
    project->addLayer(Layer(kContourLayerId, QStringLiteral("等值線"), LayerKind::Contour, gridName));
    project->addLayer(Layer(kScalarBarLayerId, QStringLiteral("色階圖例"), LayerKind::ScalarBar, gridName));

    return project;
}
}  // namespace geobim::SampleProject
