#pragma once

#include <QString>

// 應用程式的基本資訊（名稱、版本）。版本號由 CMake 的 project(VERSION) 提供。
namespace AppInfo
{
QString name();
QString version();
}  // namespace AppInfo
