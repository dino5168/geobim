#include "script/LuaFormat.h"

#include <lua.hpp>

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

namespace geobim::script
{
namespace
{

constexpr int kMaxDepth = 8;               // 超過的巢狀表格寫成 {...}
constexpr std::size_t kMaxItems = 1000;    // 一個表格最多列出的項目數
constexpr std::size_t kLineWidth = 80;     // 一行寫得下就不分行

bool isIdentifier(std::string_view s)
{
    static constexpr std::array<std::string_view, 22> kKeywords = {
        "and", "break", "do",  "else", "elseif", "end",    "false", "for",  "function", "goto",  "if",
        "in",  "local", "nil", "not",  "or",     "repeat", "return", "then", "true",     "until", "while",
    };
    if (s.empty()) {
        return false;
    }
    const auto isAlpha = [](unsigned char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; };
    const auto isDigit = [](unsigned char c) { return c >= '0' && c <= '9'; };
    if (!isAlpha(static_cast<unsigned char>(s.front()))) {
        return false;
    }
    for (const char c : s) {
        if (!isAlpha(static_cast<unsigned char>(c)) && !isDigit(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    return std::find(kKeywords.begin(), kKeywords.end(), s) == kKeywords.end();
}

// 雙引號字串；控制字元用 \ddd，UTF-8（>= 0x80）原樣保留，方便閱讀中文
std::string quote(std::string_view s)
{
    std::string out;
    out.reserve(s.size() + 2);
    out += '"';
    for (const char ch : s) {
        const auto c = static_cast<unsigned char>(ch);
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (c < 0x20 || c == 0x7f) {
                std::array<char, 8> buf{};
                std::snprintf(buf.data(), buf.size(), "\\%03d", c);
                out += buf.data();
            } else {
                out += ch;
            }
        }
    }
    out += '"';
    return out;
}

std::string formatFloat(double d)
{
    if (std::isnan(d)) {
        return "0/0";
    }
    if (std::isinf(d)) {
        return d > 0 ? "math.huge" : "-math.huge";
    }
    std::array<char, 64> buf{};
    const auto [end, ec] = std::to_chars(buf.data(), buf.data() + buf.size(), d);   // 最短且可還原的寫法
    std::string s(buf.data(), ec == std::errc{} ? end : buf.data());
    if (s.find_first_of(".e") == std::string::npos) {
        s += ".0";   // 保持浮點數的樣子：1.0 而不是 1
    }
    return s;
}

class Formatter
{
public:
    explicit Formatter(lua_State* L) : m_L(L) {}

    std::string format(int index, int depth, int indent)
    {
        index = lua_absindex(m_L, index);
        switch (lua_type(m_L, index)) {
        case LUA_TNIL: return "nil";
        case LUA_TBOOLEAN: return lua_toboolean(m_L, index) ? "true" : "false";
        case LUA_TNUMBER:
            if (lua_isinteger(m_L, index)) {
                return std::to_string(lua_tointeger(m_L, index));
            }
            return formatFloat(lua_tonumber(m_L, index));
        case LUA_TSTRING: {
            std::size_t len = 0;
            const char* s = lua_tolstring(m_L, index, &len);   // 字串型別才呼叫，不會轉換數字
            return quote({ s, len });
        }
        case LUA_TTABLE: return formatTable(index, depth, indent);
        case LUA_TFUNCTION: return "<function>";
        case LUA_TTHREAD: return "<thread>";
        case LUA_TUSERDATA:
        case LUA_TLIGHTUSERDATA: return userdataName(index);
        default: return "<unknown>";
        }
    }

private:
    struct Entry
    {
        int rank = 0;        // 排序：數字鍵、字串鍵、布林鍵、其他
        double number = 0;
        std::string key;     // 字串鍵的內容，或其他鍵的文字
        std::string text;    // 完整的「鍵 = 值」
    };

    // 有 __name（例如 sol2 的型別）就寫成 <名稱>
    std::string userdataName(int index)
    {
        std::string name = "userdata";
        if (lua_checkstack(m_L, 2) && lua_getmetatable(m_L, index)) {
            lua_pushliteral(m_L, "__name");
            if (lua_rawget(m_L, -2) == LUA_TSTRING) {
                name = lua_tostring(m_L, -1);
            }
            lua_pop(m_L, 2);
        }
        return "<" + name + ">";
    }

    std::string formatTable(int index, int depth, int indent)
    {
        const void* id = lua_topointer(m_L, index);
        if (std::find(m_path.begin(), m_path.end(), id) != m_path.end()) {
            return "<cycle>";
        }
        if (depth >= kMaxDepth) {
            return "{...}";
        }
        if (!lua_checkstack(m_L, 4)) {
            return "{...}";
        }
        m_path.push_back(id);

        std::vector<std::string> items;
        bool truncated = false;

        // 陣列部分：1, 2, 3 ... 直到第一個 nil
        lua_Integer arrayCount = 0;
        while (true) {
            if (lua_rawgeti(m_L, index, arrayCount + 1) == LUA_TNIL) {
                lua_pop(m_L, 1);
                break;
            }
            ++arrayCount;
            if (items.size() < kMaxItems) {
                items.push_back(format(-1, depth + 1, indent + 2));
            } else {
                truncated = true;
            }
            lua_pop(m_L, 1);
        }

        // 其他鍵
        std::vector<Entry> entries;
        lua_pushnil(m_L);
        while (lua_next(m_L, index) != 0) {
            // 堆疊：-2 = 鍵，-1 = 值
            const int keyType = lua_type(m_L, -2);
            const bool inArray = keyType == LUA_TNUMBER && lua_isinteger(m_L, -2)
                && lua_tointeger(m_L, -2) >= 1 && lua_tointeger(m_L, -2) <= arrayCount;
            if (!inArray) {
                if (items.size() + entries.size() >= kMaxItems) {
                    truncated = true;
                    lua_pop(m_L, 2);   // 鍵也移除，結束 lua_next
                    break;
                }
                Entry e;
                std::string keyText;
                if (keyType == LUA_TSTRING) {
                    std::size_t len = 0;
                    const char* s = lua_tolstring(m_L, -2, &len);
                    e.rank = 1;
                    e.key.assign(s, len);
                    keyText = isIdentifier(e.key) ? e.key : "[" + quote(e.key) + "]";
                } else {
                    keyText = format(-2, depth + 1, indent + 2);
                    e.key = keyText;
                    if (keyType == LUA_TNUMBER) {
                        e.rank = 0;
                        e.number = lua_tonumber(m_L, -2);
                    } else {
                        e.rank = keyType == LUA_TBOOLEAN ? 2 : 3;
                    }
                    keyText = "[" + keyText + "]";
                }
                e.text = keyText + " = " + format(-1, depth + 1, indent + 2);
                entries.push_back(std::move(e));
            }
            lua_pop(m_L, 1);   // 移除值，保留鍵給下一次 lua_next
        }

        std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
            if (a.rank != b.rank) {
                return a.rank < b.rank;
            }
            if (a.rank == 0 && a.number != b.number) {
                return a.number < b.number;
            }
            return a.key < b.key;
        });
        for (auto& e : entries) {
            items.push_back(std::move(e.text));
        }
        if (truncated) {
            items.emplace_back("...");
        }
        m_path.pop_back();

        if (items.empty()) {
            return "{}";
        }

        std::size_t width = static_cast<std::size_t>(indent) + 4;
        bool multiline = false;
        for (const auto& item : items) {
            width += item.size() + 2;
            multiline = multiline || item.find('\n') != std::string::npos;
        }
        if (!multiline && width <= kLineWidth) {
            std::string out = "{ ";
            for (std::size_t i = 0; i < items.size(); ++i) {
                out += (i == 0 ? "" : ", ") + items[i];
            }
            return out + " }";
        }

        const std::string pad(static_cast<std::size_t>(indent) + 2, ' ');
        std::string out = "{\n";
        for (const auto& item : items) {
            out += pad + item + ",\n";
        }
        return out + std::string(static_cast<std::size_t>(indent), ' ') + "}";
    }

    lua_State* m_L;
    std::vector<const void*> m_path;   // 目前展開中的表格，用來偵測循環參照
};

}  // namespace

QString toLuaText(lua_State* L, int index)
{
    Formatter formatter(L);
    return QString::fromStdString(formatter.format(index, 0, 0));
}

}  // namespace geobim::script
