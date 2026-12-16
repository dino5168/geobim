// Lua 值轉成 Lua 寫法的文字（透過 LuaEngine::run 的 values 檢查）
#include "script/LuaEngine.h"

#include <QTest>

using geobim::script::LuaEngine;

class TestLuaFormat : public QObject
{
    Q_OBJECT

private:
    static QString valuesOf(const QString& script)
    {
        LuaEngine engine;
        const auto result = engine.run(script);
        if (!result.ok) {
            qWarning().noquote() << result.error;
        }
        return result.values;
    }

private slots:
    void scalars_data()
    {
        QTest::addColumn<QString>("script");
        QTest::addColumn<QString>("expected");

        QTest::newRow("沒有 return") << "local x = 1" << "";
        QTest::newRow("nil") << "return nil" << "nil";
        QTest::newRow("布林") << "return true, false" << "true, false";
        QTest::newRow("整數") << "return 42, -7" << "42, -7";
        QTest::newRow("浮點數") << "return 0.5, 1.0, 0.1" << "0.5, 1.0, 0.1";
        QTest::newRow("特殊浮點數") << "return math.huge, -math.huge, 0/0" << "math.huge, -math.huge, 0/0";
        // moc 無法解析 raw string，這裡用一般字串（\\ 代表 Lua 原始碼裡的一個反斜線）
        QTest::newRow("字串跳脫") << "return \"a\\\"b\\\\c\\n\\t\"" << "\"a\\\"b\\\\c\\n\\t\"";
        QTest::newRow("控制字元") << "return \"\\1\\127\"" << "\"\\001\\127\"";
        QTest::newRow("中文") << "return '等值線'" << "\"等值線\"";
        QTest::newRow("函式") << "return print" << "<function>";
        QTest::newRow("執行緒") << "return coroutine.create(function() end)" << "<thread>";
    }

    void scalars()
    {
        QFETCH(QString, script);
        QFETCH(QString, expected);
        QCOMPARE(valuesOf(script), expected);
    }

    void tables_data()
    {
        QTest::addColumn<QString>("script");
        QTest::addColumn<QString>("expected");

        QTest::newRow("空表格") << "return {}" << "{}";
        QTest::newRow("陣列") << "return { 1, 2, 3 }" << "{ 1, 2, 3 }";
        QTest::newRow("字典") << "return { visible = true }" << "{ visible = true }";
        QTest::newRow("鍵排序") << "return { b = 2, a = 1, [3] = 'x', [true] = 0 }"
                               << "{ [3] = \"x\", a = 1, b = 2, [true] = 0 }";
        QTest::newRow("陣列加字典") << "return { 1, 2, name = 'a', nested = { x = 1.5 } }"
                                  << "{ 1, 2, name = \"a\", nested = { x = 1.5 } }";
        QTest::newRow("非識別字的鍵") << "return { ['a b'] = 1, ['end'] = 2 }" << "{ [\"a b\"] = 1, [\"end\"] = 2 }";
        QTest::newRow("陣列有洞") << "return { 1, nil, 3 }" << "{ 1, [3] = 3 }";
    }

    void tables()
    {
        QFETCH(QString, script);
        QFETCH(QString, expected);
        QCOMPARE(valuesOf(script), expected);
    }

    void longTableIsMultiline()
    {
        const QString text = valuesOf(
            "return { name = '這是一個比較長的名稱', description = 'a fairly long description text',"
            " child = { 1, 2 } }");
        const QString expected = QStringLiteral(
            "{\n"
            "  child = { 1, 2 },\n"
            "  description = \"a fairly long description text\",\n"
            "  name = \"這是一個比較長的名稱\",\n"
            "}");
        QCOMPARE(text, expected);
    }

    void nestedMultilineIsIndented()
    {
        const QString text = valuesOf(
            "return { outer = { aaaaaaaaaaaaaaaaaaaa = 1, bbbbbbbbbbbbbbbbbbbb = 2, cccccccccccccccccccc = 3,"
            " dddddddddd = 4 } }");
        const QString expected = QStringLiteral(
            "{\n"
            "  outer = {\n"
            "    aaaaaaaaaaaaaaaaaaaa = 1,\n"
            "    bbbbbbbbbbbbbbbbbbbb = 2,\n"
            "    cccccccccccccccccccc = 3,\n"
            "    dddddddddd = 4,\n"
            "  },\n"
            "}");
        QCOMPARE(text, expected);
    }

    void cycleIsMarked()
    {
        QCOMPARE(valuesOf("local t = { name = 'a' }; t.self = t; return t"),
                 QStringLiteral("{ name = \"a\", self = <cycle> }"));
    }

    void deepNestingIsCut()
    {
        const QString text = valuesOf("local t = {} ; local c = t ; for i = 1, 20 do c.x = {} ; c = c.x end ; return t");
        QVERIFY(text.contains(QStringLiteral("{...}")));
    }

    void hugeTableIsTruncated()
    {
        const QString text = valuesOf("local t = {} ; for i = 1, 5000 do t[i] = i end ; return t");
        QVERIFY(text.contains(QStringLiteral("1000,")));
        QVERIFY(!text.contains(QStringLiteral("1001,")));
        QVERIFY(text.contains(QStringLiteral("...")));
    }

    void metamethodsAreNotCalled()
    {
        // __index / __pairs / __tostring 會出錯，但轉文字只用 raw 存取，不受影響
        QCOMPARE(valuesOf("return setmetatable({ a = 1 }, { __index = function() error('x') end,"
                          " __pairs = function() error('x') end, __tostring = function() error('x') end })"),
                 QStringLiteral("{ a = 1 }"));
    }
};

QTEST_GUILESS_MAIN(TestLuaFormat)
#include "tst_luaformat.moc"
