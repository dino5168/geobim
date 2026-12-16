# UI 實作計畫 v1

依據：`3-Tech/1-技術框架v1.md`（Qt 6 Widgets + SARibbon + VTK + Qt Advanced Docking System）

## 已確認的決定

| 項目 | 決定 |
|---|---|
| 專案位置 | `C:\3-CPlusPlus\8-Project\GeoBim` |
| Qt | 使用現有的 `C:\Qt\6.8.3\msvc2022_64` |
| VTK | 使用現有的 `C:\dev\vtk-9.7.2`（9.7.2，Release、共用 DLL，已含 Qt 模組並連結到上面這份 Qt） |
| 建置組態 | 開發用 **RelWithDebInfo**（現有 VTK 只有 Release 版，Debug 版程式不能搭配） |
| SARibbon、Qt Advanced Docking System | 用 CMake `FetchContent` 取得並一起建置 |
| vcpkg | 這個階段不使用（避免 vcpkg 另外建一份 Qt 造成版本衝突）。這點和 `1-技術框架v1.md` 寫的「CMake + vcpkg」不同，以本計畫為準 |
| 編譯器 | Visual Studio Community 2026（MSVC 14.52），C++20，x64 |
| 第一版主題 | 深色 |
| 主色 | `#232b30` |
| 強調色 | `#3ba7c9` |

## 環境現況（2026-12-16 檢查）

| 工具 | 狀態 |
|---|---|
| CMake | 4.3.2（`C:\Program Files\CMake\bin`） |
| Qt | 6.8.3 msvc2022_64（`C:\Qt\6.8.3`） |
| Git | 有 |
| Ninja | PATH 上的 `ninja.exe` 來自 MinGW（WinLibs）。Ninja 本身可用，但要確保編譯器是 MSVC 的 `cl.exe`，不能讓 CMake 選到 MinGW 的 gcc |
| VTK | 9.7.2，安裝在 `C:\dev\vtk-9.7.2`（原始碼 `C:\dev\vtk-src`，建置目錄 `C:\dev\vtk-build`）。2026-12-12 用 VS 2022 Build Tools（MSVC 14.44）建置，Ninja、Release |

---

## 任務 1：建立專案骨架，確認 Qt 6、SARibbon、VTK 能一起編譯

> **狀態：完成（2026-12-16）**
> - 套件版本：SARibbon v2.11.0、Qt Advanced Docking System v5.1.1、VTK 9.7.2、Qt 6.8.3
> - 產生器改用 `Visual Studio 18 2026`（不用 Ninja），一定使用 MSVC 19.52，避開 PATH 上 MinGW 的 Ninja
> - SARibbon 先用內建的無邊框處理（`SARIBBON_USE_FRAMELESS_LIB=OFF`），不需要 QWindowKit
> - RelWithDebInfo、Release 都建置成功並能執行：SARibbon 主視窗 + VTK 圓錐。滑鼠旋轉尚未人工測試
> - 建置後自動複製 VTK / SARibbon / ADS DLL（`TARGET_RUNTIME_DLLS`）並執行 `windeployqt`

### 1.1 使用現有 VTK

- 使用 `C:\dev\vtk-9.7.2`，不重新建置。已確認：
  - `lib\cmake\vtk-9.7\vtk-config.cmake` 存在
  - `bin` 有 `vtkGUISupportQt-9.7.dll`（另有 QtQuick、QtSQL 模組）
  - 建置時的 Qt 為 `C:\Qt\6.8.3\msvc2022_64`，與本專案相同
- VTK 是用 MSVC 14.44（VS 2022）編譯的；VS 2026（MSVC 14.52）可以連結較舊版本編譯的檔案，所以可以直接用。
- 注意：`C:\dev\vtk-build` 記錄的編譯器路徑已隨 VS 2022 移除而失效。日後要重建或改設定 VTK，需用 VS 2026 重新設定（重新執行 CMake configure）。
- 只有 Release 版，所以專案開發用 RelWithDebInfo。日後需要逐步追進 VTK 內部時，再用 VS 2026 建一份 Debug 版 VTK。
- **驗收**：專案 `find_package(VTK)` 能找到 9.7.2，並能連結 `GUISupportQt`。

### 1.2 專案目錄結構

```
GeoBim/
├─ CMakeLists.txt
├─ CMakePresets.json        # 固定 MSVC、Qt 與 VTK 路徑
├─ cmake/
│  └─ Dependencies.cmake    # FetchContent：SARibbon、Qt Advanced Docking System
├─ src/
│  ├─ main.cpp
│  ├─ MainWindow.h / .cpp
│  └─ ...
├─ resources/
│  ├─ icons/                # 自繪或 Fluent UI System Icons（MIT）
│  ├─ themes/dark.qss
│  └─ resources.qrc
└─ README.md
```

### 1.3 CMake 設定重點

- `CMakePresets.json` 設定：
  - 產生器用 Ninja 或 Visual Studio 2026
  - 指定 `CMAKE_CXX_COMPILER=cl`，不使用 MinGW
  - `CMAKE_PREFIX_PATH` 包含 `C:\Qt\6.8.3\msvc2022_64` 與 `C:\dev\vtk-9.7.2`
  - 預設組態 **RelWithDebInfo**（開發、除錯用），另有 Release（發行用）；不提供 Debug
- `find_package(Qt6 REQUIRED COMPONENTS Widgets OpenGLWidgets)`
- `find_package(VTK REQUIRED COMPONENTS GUISupportQt RenderingOpenGL2 InteractionStyle RenderingAnnotation FiltersSources)`
- `vtk_module_autoinit(...)`，避免執行時找不到渲染模組
- 建置後執行 `windeployqt`，並複製 VTK 的 DLL 到輸出目錄

### 1.4 驗收

- 一個最小程式：Qt 視窗中只放一個 `QVTKOpenGLNativeWidget`，畫出一個圓錐或球體，可以用滑鼠旋轉。
- SARibbon 的範例主視窗可以編譯並開啟。
- RelWithDebInfo、Release 都能編譯、執行；RelWithDebInfo 可以在自己的程式碼設中斷點除錯。

---

## 任務 2：最小原型

> **狀態：實作完成，待人工驗收（2026-12-16）**
> - 程式結構：`MapView`（VTK 視圖、測試曲面、圖層、相機預設、座標拾取）與 `MainWindow`（Ribbon、Dock、狀態列）分開
> - 已自動驗證：RelWithDebInfo、Release 建置無錯誤無警告並能執行；畫面含 Ribbon 四個分頁、快速存取工具列、物件樹、屬性表、測試曲面（色彩填色 + 等值線 + 色階圖例）；狀態列座標會跟著滑鼠更新；選取物件樹項目時屬性表會更新
> - 未能自動驗證（SARibbon 的按鈕不支援 UI Automation）：Ribbon 按鈕效果、Dock 面板拖曳 / 浮動 / 關閉後重開、拖曳時 VTK 視圖是否變黑或閃爍，需人工測試
> - 依 Qt ADS 文件設定 `Qt::AA_ShareOpenGLContexts`，VTK 視圖使用 `ForceNoScrollArea`
> - 圖示暫用 Qt 內建的 `QStyle` 標準圖示；VTK 色階圖例標題用英文「Z」（VTK 預設字型沒有中文）

### 2.1 主視窗

- `MainWindow` 繼承 `SARibbonMainWindow`，使用 SARibbon 的自訂標題列。
- 標題列：應用程式名稱、快速存取工具列（儲存、復原、重做）、視窗按鈕。

### 2.2 Ribbon 內容（先放假功能，按下只在狀態列顯示訊息）

| 分頁 | 群組 | 按鈕 |
|---|---|---|
| 首頁 | 檔案 | 新增、開啟、儲存 |
| 首頁 | 檢視 | 重設視角、上 / 前 / 側視圖 |
| 資料 | 匯入 | 匯入點資料（CSV）、匯入 IFC |
| 網格化 | 網格化 | 建立網格、網格設定 |
| 地圖 | 圖層 | 等值線、色彩填色、色階圖例 |

### 2.3 中央 VTK 視圖

- 放在 Qt Advanced Docking System 的中央區域。
- 先顯示一個測試用曲面（例如 z = sin(x)·cos(y)），加上色階與 `vtkScalarBarActor`，驗證未來 Surfer 類功能的基本畫面。

### 2.4 左右 Dock 面板

| 位置 | 面板 | 內容 |
|---|---|---|
| 左 | 物件樹 | `QTreeView`，先放假資料（專案 → 資料 / 網格 / 圖層） |
| 右 | 屬性 | `QTableView` 或屬性表，顯示選取物件的屬性（假資料） |

- 面板可以拖曳、分頁、浮動、關閉後從「檢視」重新開啟。

### 2.5 狀態列

- 顯示滑鼠在 VTK 視圖中的座標，以及操作訊息。

### 2.6 驗收

- 一個執行檔同時包含 Ribbon、VTK 視圖、左右 Dock 面板，視窗縮放時排版正常。
- 在 VTK 視圖中旋轉、縮放流暢，切換 Ribbon 分頁或拖曳 Dock 面板時，VTK 視圖不會變黑或閃爍。

---

## 任務 3：第一版深色主題（QSS）

### 3.1 配色

主色 `#232b30` 是很深的藍灰色，當**基底色**（背景）。**強調色** `#3ba7c9` 用在選取、焦點、目前分頁等地方。

| 用途 | 色碼 | 說明 |
|---|---|---|
| 主色 / 視窗背景 | `#232b30` | 指定的主色 |
| 面板背景（較深） | `#1b2226` | Dock 面板、Ribbon 下方內容 |
| 控制項背景（較亮） | `#2e383e` | 按鈕、輸入框、Ribbon 群組 |
| 滑過 | `#3a464d` | 滑鼠移到按鈕上 |
| 邊框 / 分隔線 | `#3f4a51` | |
| 主要文字 | `#e6eaed` | |
| 次要文字 | `#9aa5ab` | 群組標題、停用文字 |
| 強調色 | `#3ba7c9` | 選取、焦點、目前分頁底線 |

### 3.2 套用範圍

- SARibbon（標題列、分頁、群組、按鈕、下拉選單）
- Qt Advanced Docking System（面板標題、分頁）
- 一般 Qt 控制項：`QTreeView`、`QTableView`、`QScrollBar`、`QMenu`、`QToolTip`、`QStatusBar`
- VTK 視圖背景配合主題（例如 `#1b2226` 到 `#232b30` 的漸層）

### 3.3 做法

- 顏色集中定義在一處（QSS 本身不支援變數，用 C++ 讀檔後替換 `@base`、`@accent` 這類代號）。
- QSS 放在 `resources/themes/dark.qss`，編譯進資源檔；開發時可改成從磁碟讀取，方便即時調整。

### 3.4 驗收

- 所有可見元件都是深色，沒有殘留的系統預設白色元件。
- 文字與背景的對比足夠閱讀（主要文字對比至少 4.5:1）。

---

## 待確認事項

1. **Ribbon 分頁內容**：任務 2.2 的分頁與按鈕是暫定的，之後依實際功能調整。
2. ~~**SARibbon 的自訂標題列**~~（已確認：先用 SARibbon 內建方式，見任務 1 狀態）：較新的 SARibbon 版本的無邊框視窗可能要另外搭配 QWindowKit，實作任務 1 時確認。

## 風險

| 風險 | 對策 |
|---|---|
| 現有 VTK 只有 Release 版，無法逐步追進 VTK 內部 | 開發用 RelWithDebInfo；真的需要時再用 VS 2026 建 Debug 版 VTK（約 30–60 分鐘） |
| 現有 VTK 由已移除的 VS 2022 編譯 | MSVC 14.4x 與 14.5x 二進位相容，可以直接使用；任務 1 驗收時確認 |
| Qt 6.8.3 是為 MSVC 2022 編譯的 | VS 2026 的 MSVC 14.5x 與 14.4x 二進位相容，可以直接用；若遇到問題再改用 VS 2026 自建 Qt |
| CMake 誤選 MinGW 編譯器 | 在 `CMakePresets.json` 中固定 `cl.exe`，並在 VS 開發者環境中執行 |
| OpenGL 視圖嵌在 Dock 面板中拖曳時變黑或閃爍 | 使用 `QVTKOpenGLNativeWidget`（VTK 推薦的 Qt 元件），任務 2 驗收時特別測試 |
