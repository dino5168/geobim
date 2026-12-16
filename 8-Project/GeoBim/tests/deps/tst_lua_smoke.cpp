// 煙霧測試：Lua 5.4 + sol2 能編譯、執行，C++ 與 Lua 能互相呼叫
#define SOL_ALL_SAFETIES_ON 1
#include <sol/sol.hpp>

#include <QTest>

class TestLuaSmoke : public QObject
{
    Q_OBJECT

private slots:
    void versionIsLua54()
    {
        sol::state lua;
        lua.open_libraries(sol::lib::base);
        const std::string version = lua["_VERSION"];
        QCOMPARE(QString::fromStdString(version), QStringLiteral("Lua 5.4"));
    }

    void callCppFromLua()
    {
        sol::state lua;
        lua.set_function("add", [](int a, int b) { return a + b; });
        const int result = lua.script("return add(2, 3) * 10");
        QCOMPARE(result, 50);
    }

    void tableToCpp()
    {
        sol::state lua;
        sol::table t = lua.script("return { visible = true, name = '等值線' }");
        QCOMPARE(t.get<bool>("visible"), true);
        QCOMPARE(QString::fromStdString(t.get<std::string>("name")), QStringLiteral("等值線"));
    }

    void syntaxErrorIsReported()
    {
        sol::state lua;
        const auto result = lua.safe_script("return 1 +", sol::script_pass_on_error);
        QVERIFY(!result.valid());
        const sol::error err = result;
        QVERIFY(QString::fromUtf8(err.what()).contains(QStringLiteral("unexpected symbol")));
    }
};

QTEST_GUILESS_MAIN(TestLuaSmoke)
#include "tst_lua_smoke.moc"
