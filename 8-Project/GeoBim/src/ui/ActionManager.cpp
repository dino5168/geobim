#include "ui/ActionManager.h"

#include <QAction>
#include <QApplication>

ActionManager::ActionManager(QObject* parent)
    : QObject(parent)
{
}

QAction* ActionManager::add(const char* id, const QString& text, QStyle::StandardPixmap icon, std::function<void()> handler)
{
    QAction* action = create(id, text, icon);
    connect(action, &QAction::triggered, this, [handler = std::move(handler)] { handler(); });
    return action;
}

QAction* ActionManager::addToggle(const char* id, const QString& text, QStyle::StandardPixmap icon, bool checked,
                                  std::function<void(bool)> handler)
{
    QAction* action = create(id, text, icon);
    action->setCheckable(true);
    action->setChecked(checked);  // 先設定初始狀態再連接，避免初始化時就呼叫 handler
    connect(action, &QAction::toggled, this, [handler = std::move(handler)](bool on) { handler(on); });
    return action;
}

QAction* ActionManager::addPlaceholder(const char* id, const QString& text, QStyle::StandardPixmap icon)
{
    QAction* action = create(id, text, icon);
    connect(action, &QAction::triggered, this, [this, text] { emit placeholderTriggered(text); });
    return action;
}

QAction* ActionManager::addExisting(const char* id, QAction* action, QStyle::StandardPixmap icon)
{
    action->setIcon(QApplication::style()->standardIcon(icon));
    return registerAction(id, action);
}

QAction* ActionManager::action(const char* id) const
{
    QAction* action = m_actions.value(QLatin1StringView(id));
    Q_ASSERT_X(action, "ActionManager::action", id);
    return action;
}

QAction* ActionManager::find(const QString& id) const
{
    return m_actions.value(id);
}

QStringList ActionManager::ids() const
{
    QStringList list = m_actions.keys();
    list.sort();
    return list;
}

QAction* ActionManager::create(const char* id, const QString& text, QStyle::StandardPixmap icon)
{
    return registerAction(id, new QAction(QApplication::style()->standardIcon(icon), text, this));
}

QAction* ActionManager::registerAction(const char* id, QAction* action)
{
    const QString key = QLatin1StringView(id);
    Q_ASSERT_X(!m_actions.contains(key), "ActionManager", "重複的命令 ID");
    action->setObjectName(key);
    m_actions.insert(key, action);
    return action;
}
