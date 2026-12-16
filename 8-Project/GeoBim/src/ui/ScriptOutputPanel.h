#pragma once

#include <QPlainTextEdit>

// 腳本輸出面板：顯示每次執行腳本的 print 輸出、回傳值與錯誤。唯讀，右鍵選單可以清除。
class ScriptOutputPanel : public QPlainTextEdit
{
    Q_OBJECT

public:
    explicit ScriptOutputPanel(QWidget* parent = nullptr);

    // 加入一次執行的結果：標題（例如檔名）、print 輸出、回傳值（Lua 寫法）、錯誤訊息（成功時為空）
    void appendRun(const QString& title, const QString& output, const QString& values, const QString& error);

protected:
    void contextMenuEvent(QContextMenuEvent* event) override;
};
