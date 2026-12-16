#include "ui/ScriptOutputPanel.h"

#include <QContextMenuEvent>
#include <QFontDatabase>
#include <QMenu>
#include <QScrollBar>
#include <QTextCharFormat>
#include <QTime>

namespace
{
QTextCharFormat colored(const QColor& color, bool bold = false)
{
    QTextCharFormat format;
    format.setForeground(color);
    if (bold) {
        format.setFontWeight(QFont::Bold);
    }
    return format;
}
}  // namespace

ScriptOutputPanel::ScriptOutputPanel(QWidget* parent)
    : QPlainTextEdit(parent)
{
    setReadOnly(true);
    setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    setMaximumBlockCount(10000);   // 太舊的行自動移除
    setPlaceholderText(QStringLiteral("從「工具 → 執行腳本」執行 Lua 腳本，輸出會顯示在這裡"));
}

void ScriptOutputPanel::appendRun(const QString& title, const QString& output, const QString& values,
                                  const QString& error)
{
    QTextCursor cursor(document());
    cursor.movePosition(QTextCursor::End);
    if (!document()->isEmpty()) {
        cursor.insertText(QStringLiteral("\n"));
    }

    const QString header = QStringLiteral("── %1  %2 ──\n").arg(QTime::currentTime().toString(QStringLiteral("HH:mm:ss")), title);
    cursor.insertText(header, colored(QColor(0x80, 0x80, 0x80), true));

    QString text = output;
    if (!text.isEmpty() && !text.endsWith(QLatin1Char('\n'))) {
        text += QLatin1Char('\n');
    }
    cursor.insertText(text, QTextCharFormat());

    if (!values.isEmpty()) {
        cursor.insertText(QStringLiteral("→ %1\n").arg(values), colored(QColor(0x15, 0x65, 0xc0)));
    }
    if (!error.isEmpty()) {
        cursor.insertText(QStringLiteral("✖ %1\n").arg(error), colored(QColor(0xd3, 0x2f, 0x2f)));
    } else {
        cursor.insertText(QStringLiteral("✔ 完成\n"), colored(QColor(0x2e, 0x7d, 0x32)));
    }

    verticalScrollBar()->setValue(verticalScrollBar()->maximum());
}

void ScriptOutputPanel::contextMenuEvent(QContextMenuEvent* event)
{
    QMenu* menu = createStandardContextMenu();
    menu->addSeparator();
    menu->addAction(QStringLiteral("清除"), this, &QPlainTextEdit::clear);
    menu->exec(event->globalPos());
    delete menu;
}
