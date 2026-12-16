// LuaEngine：正常執行、print、錯誤、逾時、沙箱、保留變數、reset、記憶體上限
#include "script/LuaEngine.h"

#include <sol/sol.hpp>

#include <QElapsedTimer>
#include <QTest>

using geobim::script::LuaEngine;

class TestLuaEngine : public QObject
{
    Q_OBJECT

private slots:
    void runReturnsValues()
    {
        LuaEngine engine;
        const auto result = engine.run("return 1 + 1, 'ok'");
        QVERIFY(result.ok);
        QCOMPARE(result.values, QStringLiteral("2, \"ok\""));
        QVERIFY(result.error.isEmpty());
        QVERIFY(!result.timedOut);
    }

    void printIsCaptured()
    {
        LuaEngine engine;
        const auto result = engine.run("print('a', 1, true, nil) print('等值線')");
        QVERIFY(result.ok);
        QCOMPARE(result.output, QStringLiteral("a\t1\ttrue\tnil\n等值線\n"));
        QVERIFY(result.values.isEmpty());
    }

    void outputIsResetEachRun()
    {
        LuaEngine engine;
        engine.run("print('first')");
        QCOMPARE(engine.run("print('second')").output, QStringLiteral("second\n"));
    }

    void hugeOutputIsTruncated()
    {
        LuaEngine engine;
        const auto result = engine.run("local s = string.rep('x', 1000) for i = 1, 2000 do print(s) end");
        QVERIFY(result.ok);
        QVERIFY(result.output.size() < 1100 * 1024);
        QVERIFY(result.output.endsWith(QStringLiteral("已截斷）\n")));
    }

    void syntaxErrorIsReported()
    {
        LuaEngine engine;
        const auto result = engine.run("return 1 +", QStringLiteral("test"));
        QVERIFY(!result.ok);
        QVERIFY2(result.error.startsWith(QStringLiteral("test:1:")), qPrintable(result.error));
        QVERIFY(result.values.isEmpty());
    }

    void runtimeErrorHasTraceback()
    {
        LuaEngine engine;
        const auto result = engine.run("local function f() error('boom') end\nprint('before')\nf()");
        QVERIFY(!result.ok);
        QVERIFY2(result.error.contains(QStringLiteral("script:1: boom")), qPrintable(result.error));
        QVERIFY(result.error.contains(QStringLiteral("stack traceback")));
        QCOMPARE(result.output, QStringLiteral("before\n"));   // 錯誤前的輸出要保留
    }

    void nonStringErrorIsReported()
    {
        LuaEngine engine;
        const auto result = engine.run("error({ code = 1 })");
        QVERIFY(!result.ok);
        QVERIFY(result.error.contains(QStringLiteral("table:")));
    }

    void infiniteLoopTimesOut()
    {
        LuaEngine engine;
        engine.setTimeout(200);
        QElapsedTimer timer;
        timer.start();
        const auto result = engine.run("while true do end");
        QVERIFY(!result.ok);
        QVERIFY(result.timedOut);
        QVERIFY2(result.error.contains(QStringLiteral("執行逾時")), qPrintable(result.error));
        QVERIFY(timer.elapsed() < 2000);

        // 逾時後環境仍可使用
        const auto next = engine.run("return 1");
        QVERIFY(next.ok);
        QVERIFY(!next.timedOut);
    }

    void pcallCannotCatchTimeout_data()
    {
        QTest::addColumn<QString>("script");
        QTest::newRow("pcall") << "while true do pcall(function() while true do end end) end";
        QTest::newRow("xpcall") << "while true do xpcall(function() while true do end end, function(e) return e end) end";
        QTest::newRow("xpcall 處理函式也是無窮迴圈")
            << "while true do xpcall(function() while true do end end, function() while true do end end) end";
        QTest::newRow("coroutine.resume")
            << "while true do coroutine.resume(coroutine.create(function() while true do end end)) end";
        QTest::newRow("coroutine.wrap") << "while true do pcall(coroutine.wrap(function() while true do end end)) end";
    }

    void pcallCannotCatchTimeout()
    {
        QFETCH(QString, script);
        LuaEngine engine;
        engine.setTimeout(200);
        QElapsedTimer timer;
        timer.start();
        const auto result = engine.run(script);
        QVERIFY(result.timedOut);
        QVERIFY(timer.elapsed() < 2000);
    }

    void pcallStillCatchesNormalErrors()
    {
        LuaEngine engine;
        const auto result = engine.run("local ok, err = pcall(error, 'x', 0) return ok, err");
        QVERIFY(result.ok);
        QCOMPARE(result.values, QStringLiteral("false, \"x\""));
    }

    void sandboxRemovesDangerousFunctions_data()
    {
        QTest::addColumn<QString>("name");
        for (const char* name : { "io", "package", "require", "dofile", "loadfile", "debug", "os.execute", "os.exit",
                                  "os.remove", "os.rename", "os.getenv", "os.tmpname" }) {
            QTest::newRow(name) << QString::fromLatin1(name);
        }
    }

    void sandboxRemovesDangerousFunctions()
    {
        QFETCH(QString, name);
        LuaEngine engine(LuaEngine::Mode::Sandboxed);
        QCOMPARE(engine.run("return " + name + " == nil").values, QStringLiteral("true"));
    }

    void sandboxBlocksOsExecute()
    {
        LuaEngine engine;
        const auto result = engine.run("os.execute('echo hi')");
        QVERIFY(!result.ok);
        QVERIFY2(result.error.contains(QStringLiteral("execute")), qPrintable(result.error));
    }

    void sandboxKeepsSafeFunctions()
    {
        LuaEngine engine;
        const auto result = engine.run(
            "return type(os.clock()), type(os.time()), string.upper('a'), math.floor(1.5), #table.pack(1, 2),"
            " utf8.len('等值線'), type(load('return 1'))");
        QVERIFY2(result.ok, qPrintable(result.error));
        QCOMPARE(result.values, QStringLiteral("\"number\", \"number\", \"A\", 1, 2, 3, \"function\""));
    }

    void sandboxLoadRejectsBytecode()
    {
        LuaEngine engine;
        const auto result = engine.run("local f, err = load(string.dump(function() end)) return f, err");
        QVERIFY(result.ok);
        QVERIFY2(result.values.startsWith(QStringLiteral("nil, ")), qPrintable(result.values));
        QVERIFY(result.values.contains(QStringLiteral("binary")));
    }

    void trustedModeHasStandardLibraries()
    {
        LuaEngine engine(LuaEngine::Mode::Trusted);
        const auto result = engine.run(
            "return io ~= nil, require ~= nil, os.execute ~= nil, debug ~= nil, os.exit == nil");
        QVERIFY2(result.ok, qPrintable(result.error));
        QCOMPARE(result.values, QStringLiteral("true, true, true, true, true"));
    }

    void trustedModeStillTimesOut()
    {
        LuaEngine engine(LuaEngine::Mode::Trusted);
        engine.setTimeout(200);
        QVERIFY(engine.run("while true do end").timedOut);
    }

    void zeroTimeoutMeansNoLimit()
    {
        LuaEngine engine;
        engine.setTimeout(0);
        const auto result = engine.run("local n = 0 for i = 1, 3e6 do n = n + i end return n");
        QVERIFY(result.ok);
        QCOMPARE(result.values, QStringLiteral("4500001500000"));
    }

    void variablesPersistBetweenRuns()
    {
        LuaEngine engine;
        QVERIFY(engine.run("x = 41").ok);
        QCOMPARE(engine.run("return x + 1").values, QStringLiteral("42"));
    }

    void resetClearsVariables()
    {
        LuaEngine engine;
        engine.run("x = 41");
        engine.reset();
        QCOMPARE(engine.run("return x").values, QStringLiteral("nil"));
        // 沙箱在 reset 後仍然有效
        QCOMPARE(engine.run("return io == nil").values, QStringLiteral("true"));
    }

    void resetDuringRunIsDeferred()
    {
        LuaEngine engine;
        engine.state().set_function("requestReset", [&engine] { engine.reset(); });
        const auto result = engine.run("x = 1 requestReset() return x");
        QVERIFY(result.ok);
        QCOMPARE(result.values, QStringLiteral("1"));   // 這次 run 還在舊環境
        QCOMPARE(engine.run("return x").values, QStringLiteral("nil"));
    }

    void initializerRunsAgainAfterReset()
    {
        LuaEngine engine;
        int calls = 0;
        engine.setInitializer([&calls](sol::state& lua) {
            ++calls;
            lua.set_function("answer", [] { return 42; });
        });
        QCOMPARE(calls, 1);
        QCOMPARE(engine.run("return answer()").values, QStringLiteral("42"));
        engine.reset();
        QCOMPARE(calls, 2);
        QCOMPARE(engine.run("return answer()").values, QStringLiteral("42"));
    }

    void cppExceptionBecomesLuaError()
    {
        LuaEngine engine;
        engine.state().set_function("fail", []() -> int { throw std::runtime_error("C++ 錯誤"); });
        const auto result = engine.run("return fail()");
        QVERIFY(!result.ok);
        QVERIFY2(result.error.contains(QStringLiteral("C++ 錯誤")), qPrintable(result.error));
    }

    void memoryLimitStopsScript()
    {
        LuaEngine engine;
        engine.setMemoryLimit(8u * 1024u * 1024u);
        const auto result = engine.run("local t = {} for i = 1, 1e8 do t[i] = i end");
        QVERIFY(!result.ok);
        QVERIFY2(result.error.contains(QStringLiteral("記憶體不足")), qPrintable(result.error));

        // 記憶體釋放後還能繼續用
        engine.run("collectgarbage()");
        QVERIFY(engine.run("return 1").ok);
        QVERIFY(engine.memoryUsed() < 8u * 1024u * 1024u);
    }

    void memoryLimitStopsStringRep()
    {
        LuaEngine engine;
        engine.setMemoryLimit(8u * 1024u * 1024u);
        const auto result = engine.run("return #string.rep('x', 64 * 1024 * 1024)");
        QVERIFY(!result.ok);
        QVERIFY(result.error.contains(QStringLiteral("記憶體不足")) || result.error.contains(QStringLiteral("not enough memory")));
    }
};

QTEST_GUILESS_MAIN(TestLuaEngine)
#include "tst_luaengine.moc"
