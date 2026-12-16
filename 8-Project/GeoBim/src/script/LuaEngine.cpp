#include "script/LuaEngine.h"

#include "script/LuaFormat.h"

#include <sol/sol.hpp>

#include <QElapsedTimer>
#include <QStringList>

#include <cstdlib>
#include <cstring>
#include <stdexcept>

namespace geobim::script
{
namespace
{

// 逾時錯誤的標記（light userdata）。Lua 腳本拿不到它，只能從 hook 拋出
char kTimeoutTag = 0;

// 每執行這麼多個 Lua 指令檢查一次時間
constexpr int kHookInterval = 10000;

// print 輸出的上限，超過就截斷
constexpr qsizetype kMaxOutput = 1024 * 1024;

// 建立環境時執行一次：讓 pcall / xpcall / coroutine.resume 擋不住逾時，套用沙箱
// 參數：逾時標記、是否套用沙箱、isTimedOut()
constexpr const char* kSetupScript = R"lua(
local timeoutTag, sandboxed, isTimedOut = ...
local error, rawequal = error, rawequal
local pcall, xpcall, resume = pcall, xpcall, coroutine.resume

local function pass(ok, ...)
  if not ok and (rawequal((...), timeoutTag) or isTimedOut()) then
    error(timeoutTag, 0)
  end
  return ok, ...
end

_G.pcall = function(f, ...) return pass(pcall(f, ...)) end
_G.xpcall = function(f, handler, ...)
  return pass(xpcall(f, function(e)
    if rawequal(e, timeoutTag) then return e end
    return handler(e)
  end, ...))
end
coroutine.resume = function(co, ...) return pass(resume(co, ...)) end
os.exit = nil

if sandboxed then
  local load, os = load, os
  _G.load = function(chunk, name, mode, env) return load(chunk, name, "t", env) end
  _G.dofile, _G.loadfile, _G.require = nil, nil, nil
  _G.io, _G.package, _G.debug = nil, nil, nil
  _G.os = { clock = os.clock, time = os.time, date = os.date, difftime = os.difftime }
end
)lua";

}  // namespace

struct LuaEngine::Impl
{
    Mode mode = Mode::Sandboxed;
    int timeoutMs = kDefaultTimeoutMs;
    std::size_t memoryLimit = kDefaultMemoryLimit;
    std::size_t memoryUsed = 0;

    QElapsedTimer timer;
    bool running = false;
    bool timedOut = false;
    bool resetPending = false;

    QByteArray output;
    bool outputTruncated = false;

    std::function<void(sol::state&)> initializer;

    // 放在最後：解構時最先關閉 Lua，關閉過程中 alloc() 還會用到上面的計數
    std::unique_ptr<sol::state> lua;

    static Impl* from(lua_State* L) { return *static_cast<Impl**>(lua_getextraspace(L)); }

    // 計算用量的配置函式，超過上限就回傳 nullptr（Lua 會拋出記憶體不足錯誤）
    static void* alloc(void* ud, void* ptr, std::size_t osize, std::size_t nsize)
    {
        auto* d = static_cast<Impl*>(ud);
        const std::size_t oldSize = ptr ? osize : 0;   // ptr 為 nullptr 時 osize 是型別代碼，不是大小
        if (nsize == 0) {
            d->memoryUsed -= oldSize;
            std::free(ptr);
            return nullptr;
        }
        if (nsize > oldSize && d->memoryLimit > 0 && d->memoryUsed + (nsize - oldSize) > d->memoryLimit) {
            return nullptr;
        }
        void* p = std::realloc(ptr, nsize);
        if (p) {
            d->memoryUsed = d->memoryUsed - oldSize + nsize;
        }
        return p;
    }

    // 每 kHookInterval 個指令呼叫一次；逾時後每次都拋出，直到回到 run()
    static void hook(lua_State* L, lua_Debug*)
    {
        Impl* d = from(L);
        if (d->running && d->timeoutMs > 0 && (d->timedOut || d->timer.hasExpired(d->timeoutMs))) {
            d->timedOut = true;
            lua_pushlightuserdata(L, &kTimeoutTag);
            lua_error(L);
        }
    }

    static int isTimedOut(lua_State* L)
    {
        lua_pushboolean(L, from(L)->timedOut);
        return 1;
    }

    // 取代 print：輸出收集到 output，不寫到 stdout
    static int print(lua_State* L)
    {
        Impl* d = from(L);
        const int n = lua_gettop(L);
        for (int i = 1; i <= n; ++i) {
            std::size_t len = 0;
            const char* s = luaL_tolstring(L, i, &len);
            if (i > 1) {
                d->appendOutput("\t", 1);
            }
            d->appendOutput(s, len);
            lua_pop(L, 1);
        }
        d->appendOutput("\n", 1);
        return 0;
    }

    // lua_pcall 的訊息處理函式：錯誤訊息加上 stack traceback
    static int messageHandler(lua_State* L)
    {
        Impl* d = from(L);
        const char* msg = nullptr;
        if (lua_touserdata(L, 1) == &kTimeoutTag || d->timedOut) {
            msg = lua_pushfstring(L, "執行逾時（超過 %d 毫秒）", d->timeoutMs);
        } else if (lua_type(L, 1) == LUA_TSTRING) {
            msg = lua_tostring(L, 1);
        } else {
            msg = luaL_tolstring(L, 1, nullptr);
        }
        luaL_traceback(L, L, msg, 1);
        return 1;
    }

    void appendOutput(const char* s, std::size_t len)
    {
        if (outputTruncated) {
            return;
        }
        const qsizetype room = kMaxOutput - output.size();
        if (static_cast<qsizetype>(len) > room) {
            output.append(s, room);
            outputTruncated = true;
            return;
        }
        output.append(s, static_cast<qsizetype>(len));
    }

    void create()
    {
        lua.reset();   // 先關閉舊環境，記憶體計數歸零
        memoryUsed = 0;
        lua = std::make_unique<sol::state>(sol::default_at_panic, &Impl::alloc, this);
        lua_State* L = lua->lua_state();
        *static_cast<Impl**>(lua_getextraspace(L)) = this;

        if (mode == Mode::Trusted) {
            lua->open_libraries();
        } else {
            lua->open_libraries(sol::lib::base, sol::lib::coroutine, sol::lib::string, sol::lib::os,
                                sol::lib::math, sol::lib::table, sol::lib::utf8);
        }
        lua_pushcfunction(L, &Impl::print);
        lua_setglobal(L, "print");

        if (luaL_loadbufferx(L, kSetupScript, std::strlen(kSetupScript), "=setup", "t") != LUA_OK) {
            throw std::runtime_error(lua_tostring(L, -1));
        }
        lua_pushlightuserdata(L, &kTimeoutTag);
        lua_pushboolean(L, mode == Mode::Sandboxed);
        lua_pushcfunction(L, &Impl::isTimedOut);
        if (lua_pcall(L, 3, 0, 0) != LUA_OK) {
            throw std::runtime_error(lua_tostring(L, -1));
        }

        // 新的 coroutine 會沿用主執行緒的 hook
        lua_sethook(L, &Impl::hook, LUA_MASKCOUNT, kHookInterval);

        if (initializer) {
            initializer(*lua);
        }
    }
};

LuaEngine::LuaEngine(Mode mode) : d(std::make_unique<Impl>())
{
    d->mode = mode;
    d->create();
}

LuaEngine::~LuaEngine() = default;

LuaEngine::Mode LuaEngine::mode() const
{
    return d->mode;
}

void LuaEngine::setTimeout(int ms)
{
    d->timeoutMs = ms < 0 ? 0 : ms;
}

int LuaEngine::timeout() const
{
    return d->timeoutMs;
}

void LuaEngine::setMemoryLimit(std::size_t bytes)
{
    d->memoryLimit = bytes;
}

std::size_t LuaEngine::memoryLimit() const
{
    return d->memoryLimit;
}

std::size_t LuaEngine::memoryUsed() const
{
    return d->memoryUsed;
}

void LuaEngine::setInitializer(std::function<void(sol::state&)> initializer)
{
    d->initializer = std::move(initializer);
    if (d->initializer) {
        d->initializer(*d->lua);
    }
}

ScriptResult LuaEngine::run(const QString& script, const QString& chunkName)
{
    ScriptResult result;
    if (d->running) {
        result.error = QStringLiteral("腳本執行中，不能再呼叫 run()");
        return result;
    }

    lua_State* L = d->lua->lua_state();
    d->output.clear();
    d->outputTruncated = false;
    d->timedOut = false;
    d->running = true;
    d->timer.start();

    const int base = lua_gettop(L);
    lua_pushcfunction(L, &Impl::messageHandler);
    const QByteArray code = script.toUtf8();
    const QByteArray name = "=" + chunkName.toUtf8();
    int status = luaL_loadbufferx(L, code.constData(), static_cast<std::size_t>(code.size()), name.constData(), "t");
    if (status == LUA_OK) {
        status = lua_pcall(L, 0, LUA_MULTRET, base + 1);
    }
    d->running = false;

    if (status == LUA_OK) {
        QStringList values;
        for (int i = base + 2; i <= lua_gettop(L); ++i) {
            values << toLuaText(L, i);
        }
        result.ok = true;
        result.values = values.join(QStringLiteral(", "));
    } else if (status == LUA_ERRMEM) {
        result.error = d->memoryLimit > 0
            ? QStringLiteral("記憶體不足（上限 %1 MB）").arg(d->memoryLimit / (1024 * 1024))
            : QStringLiteral("記憶體不足");
    } else {
        const char* msg = lua_tostring(L, -1);
        result.error = msg ? QString::fromUtf8(msg) : QStringLiteral("（錯誤不是字串）");
    }
    result.timedOut = d->timedOut;
    result.output = QString::fromUtf8(d->output);
    if (d->outputTruncated) {
        result.output += QStringLiteral("\n…（輸出超過 1 MB，已截斷）\n");
    }
    lua_settop(L, base);

    if (d->resetPending) {
        d->resetPending = false;
        d->create();
    }
    return result;
}

void LuaEngine::reset()
{
    if (d->running) {
        d->resetPending = true;
        return;
    }
    d->create();
}

sol::state& LuaEngine::state()
{
    return *d->lua;
}

}  // namespace geobim::script
