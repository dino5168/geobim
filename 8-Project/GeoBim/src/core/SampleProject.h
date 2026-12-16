#pragma once

#include <QString>

#include <memory>

namespace geobim
{
class Project;

// 範例專案（尚未有匯入功能前使用）：
// - 點資料「鑽孔點」：128 點，取自 z = 1.2·sin(x)·cos(y)
// - 網格「測試曲面」：121 × 121，x、y 都是 -6 ~ 6，z = 1.2·sin(x)·cos(y)
// - 圖層：surface（色彩填色）、contour（等值線）、scalarBar（色階圖例），都顯示測試曲面
namespace SampleProject
{
inline const QString kSurfaceLayerId   = QStringLiteral("surface");
inline const QString kContourLayerId   = QStringLiteral("contour");
inline const QString kScalarBarLayerId = QStringLiteral("scalarBar");

std::unique_ptr<Project> create();
}  // namespace SampleProject
}  // namespace geobim
