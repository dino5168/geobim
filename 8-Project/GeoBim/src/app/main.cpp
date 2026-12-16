#include <QApplication>
#include <QScreen>
#include <QSurfaceFormat>

#include <algorithm>

#include <QVTKOpenGLNativeWidget.h>

#include "SARibbonBar.h"

#include "MainWindow.h"
#include "core/AppInfo.h"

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

    MainWindow window;
    // 預設 1400×860，但不超過螢幕可用範圍（扣掉工作列）的 90%
    const QRect available = window.screen()->availableGeometry();
    window.resize(std::min(1400, available.width() * 9 / 10),
                  std::min(860, available.height() * 9 / 10));
    window.move(available.center() - window.rect().center());
    window.show();

    return app.exec();
}
