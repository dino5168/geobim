#include "mcp/McpTools.h"

#include "script/LuaEngine.h"

namespace geobim::mcp
{

QString formatRunResult(const script::ScriptResult& result)
{
    QString text = result.output;
    const auto newline = [&text] {
        if (!text.isEmpty() && !text.endsWith(QLatin1Char('\n'))) {
            text += QLatin1Char('\n');
        }
    };
    if (result.ok) {
        if (!result.values.isEmpty()) {
            newline();
            text += QStringLiteral("--> ") + result.values;
        }
        if (text.isEmpty()) {
            text = QStringLiteral("（執行完成，沒有輸出也沒有回傳值）");
        }
    } else {
        newline();
        text += QStringLiteral("錯誤：") + result.error;
    }
    return text;
}

McpTool makeRunLuaTool(script::LuaEngine& engine, const QString& apiReference)
{
    McpTool tool;
    tool.name = QStringLiteral("run_lua");
    tool.description =
        QStringLiteral(
            "在 GeoBim 裡執行 Lua 5.4 腳本，透過 geobim 模組操作程式（觸發命令、切換視角與圖層、讀取專案資料、"
            "讀取介面狀態）。回傳 print 的輸出，以及 return 的值（用 Lua 寫法表示，前面加「--> 」）。\n"
            "- 沙箱：沒有 io、require、dofile、loadfile、debug、os.execute\n"
            "- 全域變數會保留到下一次呼叫；geobim.reset() 清空\n"
            "- 執行時間上限 %1 秒；錯誤時 isError = true，附上 stack traceback\n\n"
            "API 說明：\n%2")
            .arg(engine.timeout() / 1000.0)
            .arg(apiReference);
    tool.params  = { { QStringLiteral("script"), QStringLiteral("要執行的 Lua 原始碼"), true } };
    tool.handler = [&engine](const QVariantMap& arguments) {
        const auto result = engine.run(arguments.value(QStringLiteral("script")).toString(), QStringLiteral("run_lua"));
        return McpToolResult{ { McpContent::fromText(formatRunResult(result)) }, !result.ok };
    };
    return tool;
}

}  // namespace geobim::mcp
