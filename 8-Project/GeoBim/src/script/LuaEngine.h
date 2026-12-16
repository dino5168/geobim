#pragma once

#include <QString>

#include <cstddef>
#include <functional>
#include <memory>

namespace sol
{
class state;
}

namespace geobim::script
{

// 一次 run() 的結果
struct ScriptResult
{
    bool ok = false;         // 載入與執行都成功
    bool timedOut = false;   // 因為超過執行時間而中止
    QString output;          // print() 的輸出（每次 print 一行）
    QString values;          // return 的值，Lua 寫法，多個值用 ", " 分隔；沒有 return 時是空字串
    QString error;           // 錯誤訊息；執行時的錯誤附上 stack traceback
};

// Lua 執行環境。同一個 LuaEngine 的多次 run() 共用全域變數，reset() 才會清空。
//
// - Sandboxed（MCP 用）：沒有 io、package、require、dofile、loadfile、debug；
//   os 只剩 clock、time、date、difftime；load 只接受文字，不接受編譯過的 bytecode
// - Trusted（使用者從 Ribbon 執行的腳本）：標準函式庫都可用，只移除 os.exit（避免關掉 GeoBim）
// - 兩種模式都會：攔截 print、限制執行時間與記憶體；pcall / xpcall / coroutine.resume
//   擋不住逾時（逾時錯誤會繼續往外拋）
//
// 只能在建立它的執行緒（UI 執行緒）使用。
class LuaEngine
{
public:
    enum class Mode
    {
        Sandboxed,
        Trusted,
    };

    static constexpr int kDefaultTimeoutMs = 5000;
    static constexpr std::size_t kDefaultMemoryLimit = 256u * 1024u * 1024u;

    explicit LuaEngine(Mode mode = Mode::Sandboxed);
    ~LuaEngine();

    LuaEngine(const LuaEngine&) = delete;
    LuaEngine& operator=(const LuaEngine&) = delete;

    Mode mode() const;

    // 每次 run() 的執行時間上限（毫秒），0 表示不限制
    void setTimeout(int ms);
    int timeout() const;

    // Lua 可用的記憶體上限（位元組），0 表示不限制
    void setMemoryLimit(std::size_t bytes);
    std::size_t memoryLimit() const;
    std::size_t memoryUsed() const;

    // 建立環境後呼叫，用來註冊綁定（例如 geobim 模組）。設定時立刻套用一次，之後每次 reset() 都會再呼叫
    void setInitializer(std::function<void(sol::state&)> initializer);

    // 執行一段 Lua 腳本。chunkName 會出現在錯誤訊息裡，例如 "script:3: ..."
    ScriptResult run(const QString& script, const QString& chunkName = QStringLiteral("script"));

    // 清空環境（全域變數）並重新呼叫 initializer。在 run() 執行中呼叫時（例如 Lua 呼叫 geobim.reset()），
    // 會等這次 run() 結束後才清空
    void reset();

    // 直接操作 Lua 環境（註冊綁定用）
    sol::state& state();

private:
    struct Impl;
    std::unique_ptr<Impl> d;
};

}  // namespace geobim::script
