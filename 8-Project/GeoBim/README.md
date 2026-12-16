# GeoBim

BIM / 等值線繪圖軟體原型。UI：Qt 6 Widgets + SARibbon + VTK + Qt Advanced Docking System。

## 環境需求

| 項目 | 版本 / 位置 |
|---|---|
| Visual Studio | 2026（MSVC 14.5x，含「使用 C++ 的桌面開發」） |
| CMake | 3.25 以上（需支援 `Visual Studio 18 2026` 產生器） |
| Qt | 6.8.3 msvc2022_64，位於 `C:\Qt\6.8.3\msvc2022_64` |
| VTK | 9.7.2（Release、共用 DLL、含 Qt 模組），位於 `C:\dev\vtk-9.7.2` |
| Git | 建置時由 CMake FetchContent 下載 SARibbon、Qt ADS |

Qt 或 VTK 裝在別的位置時，修改 `CMakePresets.json` 的 `CMAKE_PREFIX_PATH`，或自建 `CMakeUserPresets.json`。

## 建置與執行

```powershell
cmake --preset vs2026
cmake --build --preset relwithdebinfo
.\build\vs2026\bin\RelWithDebInfo\GeoBim.exe
```

也可以直接用 Visual Studio 2026 開啟這個資料夾（CMake 專案）。

- **RelWithDebInfo**：開發與除錯用（現有 VTK 只有 Release 版，所以不提供 Debug）。
- **Release**：`cmake --build --preset release`。

建置後會自動把 VTK、SARibbon、Qt ADS 與 Qt 的 DLL 複製到執行檔旁邊。
