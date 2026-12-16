// McpServer：透過真的 HTTP 連線測試 MCP 協定（initialize、tools/list、tools/call、錯誤處理、Origin）
#include "mcp/McpServer.h"
#include "mcp/McpTools.h"
#include "script/LuaEngine.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSignalSpy>
#include <QTest>

using namespace geobim::mcp;
using geobim::script::LuaEngine;

namespace
{
struct HttpResult
{
    int status = 0;
    QByteArray body;
    QJsonObject json;   // body 是 JSON 物件時
    QJsonArray array;   // body 是 JSON 陣列時
    QNetworkReply::NetworkError error = QNetworkReply::NoError;
};
}  // namespace

class TestMcpServer : public QObject
{
    Q_OBJECT

private:
    HttpResult send(const QByteArray& verb, const QByteArray& body, const QByteArray& origin = {})
    {
        QNetworkRequest request(QUrl(m_server->url()));
        request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        request.setRawHeader("Accept", "application/json, text/event-stream");
        if (!origin.isEmpty()) {
            request.setRawHeader("Origin", origin);
        }
        QNetworkReply* reply = m_nam.sendCustomRequest(request, verb, body);
        QSignalSpy finished(reply, &QNetworkReply::finished);
        if (!finished.wait(5000)) {
            qWarning("請求逾時");
        }
        HttpResult result;
        result.status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        result.body   = reply->readAll();
        result.error  = reply->error();
        const QJsonDocument doc = QJsonDocument::fromJson(result.body);
        result.json  = doc.object();
        result.array = doc.array();
        reply->deleteLater();
        return result;
    }

    HttpResult rpc(const QString& method, const QJsonObject& params = {}, int id = 1)
    {
        const QJsonObject message{ { QStringLiteral("jsonrpc"), QStringLiteral("2.0") },
                                   { QStringLiteral("id"), id },
                                   { QStringLiteral("method"), method },
                                   { QStringLiteral("params"), params } };
        return send("POST", QJsonDocument(message).toJson());
    }

    HttpResult callTool(const QString& name, const QJsonObject& arguments)
    {
        return rpc(QStringLiteral("tools/call"),
                   { { QStringLiteral("name"), name }, { QStringLiteral("arguments"), arguments } });
    }

    static QString firstText(const HttpResult& r)
    {
        return r.json[QStringLiteral("result")][QStringLiteral("content")][0][QStringLiteral("text")].toString();
    }

private slots:
    void init()
    {
        m_engine = std::make_unique<LuaEngine>(LuaEngine::Mode::Sandboxed);
        m_engine->setTimeout(500);
        m_server = std::make_unique<McpServer>(QStringLiteral("geobim-test"), QStringLiteral("1.2.3"));
        m_server->setInstructions(QStringLiteral("測試用說明"));
        m_server->addTool(makeRunLuaTool(*m_engine, QStringLiteral("API 說明文字")));
        m_server->addTool({ QStringLiteral("image"), QStringLiteral("回傳一張圖"), {}, [](const QVariantMap&) {
                               return McpToolResult{ { McpContent::fromImage(QByteArray("PNGDATA"), QStringLiteral("image/png")) } };
                           } });
        m_server->addTool({ QStringLiteral("echo"),
                            QStringLiteral("回傳參數"),
                            { { QStringLiteral("text"), QStringLiteral("文字"), true },
                              { QStringLiteral("suffix"), QStringLiteral("可省略"), false } },
                            [](const QVariantMap& a) {
                                return McpToolResult{ { McpContent::fromText(a.value(QStringLiteral("text")).toString()
                                                                             + a.value(QStringLiteral("suffix")).toString()) } };
                            } });
        QVERIFY(m_server->start(0));
        QVERIFY(m_server->port() != 0);
    }

    void cleanup()
    {
        m_server.reset();
        m_engine.reset();
    }

    void listensOnLocalhost()
    {
        QVERIFY(m_server->isRunning());
        QCOMPARE(m_server->url(), QStringLiteral("http://127.0.0.1:%1/mcp").arg(m_server->port()));
    }

    void initializeReturnsServerInfo()
    {
        const auto r = rpc(QStringLiteral("initialize"),
                           { { QStringLiteral("protocolVersion"), QStringLiteral("2025-03-26") },
                             { QStringLiteral("capabilities"), QJsonObject{} },
                             { QStringLiteral("clientInfo"), QJsonObject{ { QStringLiteral("name"), QStringLiteral("test") } } } });
        QCOMPARE(r.status, 200);
        const QJsonObject result = r.json[QStringLiteral("result")].toObject();
        QCOMPARE(r.json[QStringLiteral("id")].toInt(), 1);
        QCOMPARE(result[QStringLiteral("protocolVersion")].toString(), QStringLiteral("2025-03-26"));   // 支援的版本照 client 要求
        QCOMPARE(result[QStringLiteral("serverInfo")][QStringLiteral("name")].toString(), QStringLiteral("geobim-test"));
        QCOMPARE(result[QStringLiteral("serverInfo")][QStringLiteral("version")].toString(), QStringLiteral("1.2.3"));
        QVERIFY(result[QStringLiteral("capabilities")][QStringLiteral("tools")].isObject());
        QCOMPARE(result[QStringLiteral("instructions")].toString(), QStringLiteral("測試用說明"));
    }

    void initializeWithUnknownVersionUsesLatest()
    {
        const auto r = rpc(QStringLiteral("initialize"), { { QStringLiteral("protocolVersion"), QStringLiteral("1999-01-01") } });
        QCOMPARE(r.json[QStringLiteral("result")][QStringLiteral("protocolVersion")].toString(), QStringLiteral("2025-06-18"));
    }

    void notificationGets202()
    {
        const QJsonObject message{ { QStringLiteral("jsonrpc"), QStringLiteral("2.0") },
                                   { QStringLiteral("method"), QStringLiteral("notifications/initialized") } };
        const auto r = send("POST", QJsonDocument(message).toJson());
        QCOMPARE(r.status, 202);
        QVERIFY(r.body.isEmpty());
    }

    void ping()
    {
        const auto r = rpc(QStringLiteral("ping"), {}, 7);
        QCOMPARE(r.status, 200);
        QCOMPARE(r.json[QStringLiteral("id")].toInt(), 7);
        QVERIFY(r.json[QStringLiteral("result")].isObject());
    }

    void toolsListHasSchemas()
    {
        const auto r = rpc(QStringLiteral("tools/list"));
        const QJsonArray tools = r.json[QStringLiteral("result")][QStringLiteral("tools")].toArray();
        QCOMPARE(tools.size(), 3);
        const QJsonObject runLua = tools[0].toObject();
        QCOMPARE(runLua[QStringLiteral("name")].toString(), QStringLiteral("run_lua"));
        QVERIFY(runLua[QStringLiteral("description")].toString().contains(QStringLiteral("API 說明文字")));
        const QJsonObject schema = runLua[QStringLiteral("inputSchema")].toObject();
        QCOMPARE(schema[QStringLiteral("type")].toString(), QStringLiteral("object"));
        QCOMPARE(schema[QStringLiteral("properties")][QStringLiteral("script")][QStringLiteral("type")].toString(),
                 QStringLiteral("string"));
        QCOMPARE(schema[QStringLiteral("required")].toArray(), QJsonArray{ QStringLiteral("script") });

        // 沒有參數的工具：沒有 required
        QVERIFY(!tools[1][QStringLiteral("inputSchema")].toObject().contains(QStringLiteral("required")));
    }

    void runLuaReturnsOutputAndValues()
    {
        const auto r = callTool(QStringLiteral("run_lua"),
                                { { QStringLiteral("script"), QStringLiteral("print('哈囉') return { visible = true }") } });
        QCOMPARE(r.status, 200);
        QCOMPARE(firstText(r), QStringLiteral("哈囉\n--> { visible = true }"));
        QCOMPARE(r.json[QStringLiteral("result")][QStringLiteral("isError")].toBool(), false);
    }

    void runLuaKeepsVariables()
    {
        callTool(QStringLiteral("run_lua"), { { QStringLiteral("script"), QStringLiteral("x = 41") } });
        const auto r = callTool(QStringLiteral("run_lua"), { { QStringLiteral("script"), QStringLiteral("return x + 1") } });
        QCOMPARE(firstText(r), QStringLiteral("--> 42"));
    }

    void runLuaErrorIsToolError()
    {
        const auto r = callTool(QStringLiteral("run_lua"), { { QStringLiteral("script"), QStringLiteral("error('boom')") } });
        QCOMPARE(r.status, 200);   // 工具失敗不是協定錯誤
        QVERIFY(!r.json.contains(QStringLiteral("error")));
        QCOMPARE(r.json[QStringLiteral("result")][QStringLiteral("isError")].toBool(), true);
        QVERIFY2(firstText(r).startsWith(QStringLiteral("錯誤：run_lua:1: boom")), qPrintable(firstText(r)));
    }

    void runLuaIsSandboxed()
    {
        const auto r = callTool(QStringLiteral("run_lua"), { { QStringLiteral("script"), QStringLiteral("return io, os.execute") } });
        QCOMPARE(firstText(r), QStringLiteral("--> nil, nil"));
    }

    void runLuaTimeoutKeepsServerAlive()
    {
        const auto r = callTool(QStringLiteral("run_lua"), { { QStringLiteral("script"), QStringLiteral("while true do end") } });
        QCOMPARE(r.json[QStringLiteral("result")][QStringLiteral("isError")].toBool(), true);
        QVERIFY(firstText(r).contains(QStringLiteral("執行逾時")));
        QCOMPARE(rpc(QStringLiteral("ping")).status, 200);
    }

    void imageContentIsBase64()
    {
        const auto r = callTool(QStringLiteral("image"), {});
        const QJsonObject content = r.json[QStringLiteral("result")][QStringLiteral("content")][0].toObject();
        QCOMPARE(content[QStringLiteral("type")].toString(), QStringLiteral("image"));
        QCOMPARE(content[QStringLiteral("mimeType")].toString(), QStringLiteral("image/png"));
        QCOMPARE(QByteArray::fromBase64(content[QStringLiteral("data")].toString().toLatin1()), QByteArray("PNGDATA"));
    }

    void optionalParamCanBeOmitted()
    {
        QCOMPARE(firstText(callTool(QStringLiteral("echo"), { { QStringLiteral("text"), QStringLiteral("a") } })), QStringLiteral("a"));
        QCOMPARE(firstText(callTool(QStringLiteral("echo"), { { QStringLiteral("text"), QStringLiteral("a") },
                                                              { QStringLiteral("suffix"), QStringLiteral("b") } })),
                 QStringLiteral("ab"));
    }

    void invalidParamsAreProtocolErrors_data()
    {
        QTest::addColumn<QJsonObject>("arguments");
        QTest::newRow("缺少必要參數") << QJsonObject{};
        QTest::newRow("型別錯誤") << QJsonObject{ { QStringLiteral("text"), 3 } };
        QTest::newRow("選用參數型別錯誤") << QJsonObject{ { QStringLiteral("text"), QStringLiteral("a") }, { QStringLiteral("suffix"), true } };
    }

    void invalidParamsAreProtocolErrors()
    {
        QFETCH(QJsonObject, arguments);
        const auto r = callTool(QStringLiteral("echo"), arguments);
        QCOMPARE(r.json[QStringLiteral("error")][QStringLiteral("code")].toInt(), -32602);
    }

    void unknownToolIsError()
    {
        const auto r = callTool(QStringLiteral("nope"), {});
        QCOMPARE(r.json[QStringLiteral("error")][QStringLiteral("code")].toInt(), -32602);
    }

    void unknownMethodIsError()
    {
        const auto r = rpc(QStringLiteral("resources/list"));
        QCOMPARE(r.status, 200);
        QCOMPARE(r.json[QStringLiteral("error")][QStringLiteral("code")].toInt(), -32601);
    }

    void malformedJsonIsParseError()
    {
        const auto r = send("POST", "{ not json");
        QCOMPARE(r.status, 400);
        QCOMPARE(r.json[QStringLiteral("error")][QStringLiteral("code")].toInt(), -32700);
        QVERIFY(r.json[QStringLiteral("id")].isNull());
    }

    void missingJsonRpcVersionIsInvalidRequest()
    {
        const auto r = send("POST", "{\"id\":1,\"method\":\"ping\"}");
        QCOMPARE(r.json[QStringLiteral("error")][QStringLiteral("code")].toInt(), -32600);
    }

    void batchIsSupported()
    {
        const auto r = send("POST", "[{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"ping\"},"
                                    "{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"},"
                                    "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"ping\"}]");
        QCOMPARE(r.status, 200);
        QCOMPARE(r.array.size(), 2);   // 通知沒有回應
    }

    void localOriginIsAccepted_data()
    {
        QTest::addColumn<QByteArray>("origin");
        QTest::newRow("localhost") << QByteArray("http://localhost:3000");
        QTest::newRow("127.0.0.1") << QByteArray("http://127.0.0.1");
        QTest::newRow("::1") << QByteArray("http://[::1]:8080");
    }

    void localOriginIsAccepted()
    {
        QFETCH(QByteArray, origin);
        QCOMPARE(send("POST", "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"ping\"}", origin).status, 200);
    }

    void foreignOriginIsForbidden_data()
    {
        QTest::addColumn<QByteArray>("origin");
        QTest::newRow("其他網站") << QByteArray("https://evil.example.com");
        QTest::newRow("偽裝成 localhost 的網域") << QByteArray("http://localhost.evil.example.com");
        QTest::newRow("null") << QByteArray("null");
    }

    void foreignOriginIsForbidden()
    {
        QFETCH(QByteArray, origin);
        QCOMPARE(send("POST", "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"ping\"}", origin).status, 403);
    }

    void getIsNotAllowed()
    {
        QCOMPARE(send("GET", {}).status, 405);
    }

    void stopAndRestart()
    {
        QSignalSpy running(m_server.get(), &McpServer::runningChanged);
        const QString oldUrl = m_server->url();
        m_server->stop();
        QVERIFY(!m_server->isRunning());
        QCOMPARE(m_server->port(), quint16(0));
        QCOMPARE(running.size(), 1);

        QVERIFY(m_server->start(0));
        QCOMPARE(running.size(), 2);
        QCOMPARE(rpc(QStringLiteral("ping")).status, 200);
        Q_UNUSED(oldUrl);
    }

    void portInUseFails()
    {
        McpServer other(QStringLiteral("other"), QStringLiteral("1"));
        QVERIFY(!other.start(m_server->port()));
        QVERIFY(!other.errorString().isEmpty());
        QVERIFY(!other.isRunning());
    }

    void requestHandledSignal()
    {
        QSignalSpy handled(m_server.get(), &McpServer::requestHandled);
        callTool(QStringLiteral("run_lua"), { { QStringLiteral("script"), QStringLiteral("return 1") } });
        QCOMPARE(handled.size(), 1);
        QCOMPARE(handled[0][0].toString(), QStringLiteral("tools/call"));
        QCOMPARE(handled[0][1].toString(), QStringLiteral("run_lua"));
    }

private:
    QNetworkAccessManager m_nam;
    std::unique_ptr<LuaEngine> m_engine;
    std::unique_ptr<McpServer> m_server;
};

QTEST_GUILESS_MAIN(TestMcpServer)
#include "tst_mcpserver.moc"
