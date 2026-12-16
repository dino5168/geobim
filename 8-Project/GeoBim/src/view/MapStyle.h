#pragma once

// 地圖視圖的主題色（與 QSS 一致），各圖層共用
namespace MapStyle
{
inline constexpr double kBgBottom[3] = { 0x1b / 255.0, 0x22 / 255.0, 0x26 / 255.0 };  // #1b2226
inline constexpr double kBgTop[3]    = { 0x23 / 255.0, 0x2b / 255.0, 0x30 / 255.0 };  // #232b30
inline constexpr double kText[3]     = { 0xe6 / 255.0, 0xea / 255.0, 0xed / 255.0 };  // #e6eaed
}  // namespace MapStyle
