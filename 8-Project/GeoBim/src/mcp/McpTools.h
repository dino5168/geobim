#pragma once

#include "mcp/McpServer.h"

namespace geobim::script
{
class LuaEngine;
struct ScriptResult;
}  // namespace geobim::script

namespace geobim::mcp
{

// run_lua 工具：在 engine 裡執行 AI 送來的 Lua 腳本。apiReference 會附在工具說明裡。
// engine 必須比 McpServer 活得久
McpTool makeRunLuaTool(script::LuaEngine& engine, const QString& apiReference);

// 把執行結果整理成給 AI 看的文字：print 輸出，接著「--> 回傳值」或「錯誤：...」
QString formatRunResult(const script::ScriptResult& result);

}  // namespace geobim::mcp
