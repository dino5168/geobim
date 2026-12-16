#pragma once

#include <QHash>
#include <QObject>
#include <QStyle>

#include <functional>

class QAction;

// 集中管理所有命令（QAction）：ID、文字、圖示、處理函式。
// Ribbon、快速存取工具列、之後的右鍵選單都用 ID 向這裡取 QAction，同一個命令只有一個 QAction。
class ActionManager : public QObject
{
    Q_OBJECT

public:
    explicit ActionManager(QObject* parent = nullptr);

    // 一般命令：按下時呼叫 handler
    QAction* add(const char* id, const QString& text, QStyle::StandardPixmap icon, std::function<void()> handler);

    // 開關命令（checkable）：狀態改變時呼叫 handler(checked)
    QAction* addToggle(const char* id, const QString& text, QStyle::StandardPixmap icon, bool checked,
                       std::function<void(bool)> handler);

    // 尚未實作的命令：按下時送出 placeholderTriggered
    QAction* addPlaceholder(const char* id, const QString& text, QStyle::StandardPixmap icon);

    // 註冊外部建立的 QAction（例如 Dock 面板的 toggleViewAction）
    QAction* addExisting(const char* id, QAction* action, QStyle::StandardPixmap icon);

    // 依 ID 取得 QAction；ID 不存在時回傳 nullptr（Debug 版會 assert）
    QAction* action(const char* id) const;

    // 依 ID 查詢（給腳本用）；ID 不存在時回傳 nullptr，不 assert
    QAction* find(const QString& id) const;

    // 所有命令 ID（排序過）
    QStringList ids() const;

signals:
    void placeholderTriggered(const QString& text);

private:
    QAction* create(const char* id, const QString& text, QStyle::StandardPixmap icon);
    QAction* registerAction(const char* id, QAction* action);

    QHash<QString, QAction*> m_actions;
};
