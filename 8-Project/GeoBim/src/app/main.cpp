#include <QApplication>
#include <QCommandLineParser>
#include <QScreen>
#include <QSurfaceFormat>
#include <QTimer>

#include <algorithm>

#include <QVTKOpenGLNativeWidget.h>

#include "SARibbonBar.h"

#include "AppConfig.h"
#include "MainWindow.h"
#include "core/AppInfo.h"

#include <QDir>
#include <QStatusBar>

int main(int argc, char* argv[])
{
    // 高 DPI 設定與 OpenGL 格式都必須在建立 QApplication 之前設定
    SARibbonBar::initHighDpi();
    QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat());
    // Qt ADS 要求：OpenGL 視圖在停靠面板、浮動視窗之間移動時需要共用 OpenGL context
    QApplication::setAttribute(Qt::AA_ShareOpenGLContexts);

    QApplication app(argc, argv);
    QApplication::setApplicationName(AppInfo::name());
    QApplication::setApplicationVersion(AppInfo::version());

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("GeoBim：地質 / BIM 資料的 3D 檢視與網格化工具"));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption scriptOption(QStringLiteral("script"),
                                          QStringLiteral("啟動後執行 Lua 腳本（不套用沙箱），結果顯示在「腳本輸出」面板"),
                                          QStringLiteral("file"));
    parser.addOption(scriptOption);
    const QCommandLineOption mcpOption(QStringLiteral("mcp"), QStringLiteral("啟動時開啟 MCP 伺服器"));
    parser.addOption(mcpOption);
    const QCommandLineOption mcpPortOption(QStringLiteral("mcp-port"),
                                           QStringLiteral("MCP 伺服器的 port（預設 8765，或 geobim.lua 的 mcp.port）"),
                                           QStringLiteral("port"));
    parser.addOption(mcpPortOption);
    parser.process(app);

    // 設定檔 → 啟動參數（參數優先）
    QStringList problems;
    const AppConfig config = AppConfig::load(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("geobim.lua")));
    if (!config.error.isEmpty()) {
        problems << QStringLiteral("geobim.lua：%1").arg(config.error);
    }
    quint16 mcpPort      = config.mcpPort;
    const bool mcpEnable = config.mcpAutostart || parser.isSet(mcpOption);
    if (parser.isSet(mcpPortOption)) {
        bool ok         = false;
        const int value = parser.value(mcpPortOption).toInt(&ok);
        if (ok && value >= 1 && value <= 65535) {
            mcpPort = static_cast<quint16>(value);
        } else {
            problems << QStringLiteral("--mcp-port 必須是 1～65535 的整數");
        }
    }

    MainWindow window;
    // 預設 1400×860，但不超過螢幕可用範圍（扣掉工作列）的 90%
    const QRect available = window.screen()->availableGeometry();
    window.resize(std::min(1400, available.width() * 9 / 10),
                  std::min(860, available.height() * 9 / 10));
    window.move(available.center() - window.rect().center());
    window.show();

    window.setMcpPort(mcpPort);
    if (mcpEnable) {
        window.setMcpEnabled(true);   // 失敗時狀態列會顯示原因
    }
    if (!problems.isEmpty()) {
        window.statusBar()->showMessage(problems.join(QStringLiteral("；")), 10000);
    }

    if (parser.isSet(scriptOption)) {
        // 等視窗顯示後再執行，腳本看到的是完整初始化的畫面
        const QString path = parser.value(scriptOption);
        QTimer::singleShot(0, &window, [&window, path] { window.runScriptFile(path); });
    }

    return app.exec();
}
