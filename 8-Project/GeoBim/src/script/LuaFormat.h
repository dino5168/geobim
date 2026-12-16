#pragma once

#include <QString>

struct lua_State;

namespace geobim::script
{

// 把 Lua 堆疊上 index 位置的值轉成 Lua 寫法的文字，例如 { visible = true, name = "等值線" }。
// - 陣列部分（1..n）照順序，其他鍵排序後列出；短的表格寫成一行，長的分行縮排
// - 函式、userdata、執行緒寫成 <function> 等標記；循環參照寫成 <cycle>
// - 只用 raw 存取，不呼叫 metamethod，所以不會觸發 Lua 錯誤
QString toLuaText(lua_State* L, int index);

}  // namespace geobim::script
