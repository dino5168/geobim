#include "mcp/McpServer.h"

#include <QHttpServer>
#include <QHttpServerRequest>
#include <QHttpServerResponse>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>
#include <QTcpServer>
#include <QUrl>

#include <exception>
#include <optional>

namespace geobim::mcp
{
namespace
{

using StatusCode = QHttpServerResponse::StatusCode;

// 支援的 MCP 協定版本，第一個是預設（client 要求的版本不在清單裡時回這個）
const QStringList kProtocolVersions = {
    QStringLiteral("2025-06-18"),
    QStringLiteral("2025-03-26"),
    QStringLiteral("2024-11-05"),
};

// JSON-RPC 錯誤碼
constexpr int kParseError     = -32700;
constexpr int kInvalidRequest = -32600;
constexpr int kMethodNotFound = -32601;
constexpr int kInvalidParams  = -32602;

QJsonObject errorResponse(const QJsonValue& id, int code, const QString& message)
{
    return { { QStringLiteral("jsonrpc"), QStringLiteral("2.0") },
             { QStringLiteral("id"), id },
             { QStringLiteral("error"), QJsonObject{ { QStringLiteral("code"), code },
                                                     { QStringLiteral("message"), message } } } };
}

QJsonObject resultResponse(const QJsonValue& id, const QJsonObject& result)
{
    return { { QStringLiteral("jsonrpc"), QStringLiteral("2.0") },
             { QStringLiteral("id"), id },
             { QStringLiteral("result"), result } };
}

QHttpServerResponse jsonResponse(const QJsonDocument& doc, StatusCode status = StatusCode::Ok)
{
    return QHttpServerResponse(QByteArrayLiteral("application/json"), doc.toJson(QJsonDocument::Compact), status);
}

// 瀏覽器送出的 Origin 只接受本機，避免網頁透過 DNS rebinding 呼叫本機的 MCP
bool isLocalOrigin(QByteArrayView origin)
{
    const QString host = QUrl(QString::fromUtf8(origin)).host();
    return host == QLatin1String("localhost") || host == QLatin1String("127.0.0.1") || host == QLatin1String("::1");
}

QJsonObject toolSchema(const McpTool& tool)
{
    QJsonObject properties;
    QJsonArray required;
    for (const McpToolParam& p : tool.params) {
        properties.insert(p.name, QJsonObject{ { QStringLiteral("type"), QStringLiteral("string") },
                                               { QStringLiteral("description"), p.description } });
        if (p.required) {
            required.append(p.name);
        }
    }
    QJsonObject schema{ { QStringLiteral("type"), QStringLiteral("object") },
                        { QStringLiteral("properties"), properties } };
    if (!required.isEmpty()) {
        schema.insert(QStringLiteral("required"), required);
    }
    return schema;
}

QJsonObject toolResultJson(const McpToolResult& result)
{
    QJsonArray content;
    for (const McpContent& c : result.content) {
        if (c.type == McpContent::Type::Text) {
            content.append(QJsonObject{ { QStringLiteral("type"), QStringLiteral("text") },
                                        { QStringLiteral("text"), c.text } });
        } else {
            content.append(QJsonObject{ { QStringLiteral("type"), QStringLiteral("image") },
                                        { QStringLiteral("data"), QString::fromLatin1(c.data.toBase64()) },
                                        { QStringLiteral("mimeType"), c.mimeType } });
        }
    }
    return { { QStringLiteral("content"), content }, { QStringLiteral("isError"), result.isError } };
}

}  // namespace

struct McpServer::Impl
{
    McpServer* q = nullptr;
    QString name;
    QString version;
    QString instructions;
    QList<McpTool> tools;

    QHttpServer* http = nullptr;   // 子物件；整個生命週期只有一個
    QTcpServer* tcp   = nullptr;   // 子物件；停止時只 close，重新開始時再 listen
    bool bound   = false;
    bool running = false;
    QString error;

    const McpTool* findTool(const QString& toolName) const
    {
        for (const McpTool& t : tools) {
            if (t.name == toolName) {
                return &t;
            }
        }
        return nullptr;
    }

    QJsonObject initialize(const QJsonObject& params) const
    {
        const QString requested = params.value(QStringLiteral("protocolVersion")).toString();
        QJsonObject result{
            { QStringLiteral("protocolVersion"),
              kProtocolVersions.contains(requested) ? requested : kProtocolVersions.first() },
            { QStringLiteral("capabilities"),
              QJsonObject{ { QStringLiteral("tools"), QJsonObject{ { QStringLiteral("listChanged"), false } } } } },
            { QStringLiteral("serverInfo"),
              QJsonObject{ { QStringLiteral("name"), name }, { QStringLiteral("version"), version } } },
        };
        if (!instructions.isEmpty()) {
            result.insert(QStringLiteral("instructions"), instructions);
        }
        return result;
    }

    QJsonObject listTools() const
    {
        QJsonArray list;
        for (const McpTool& t : tools) {
            list.append(QJsonObject{ { QStringLiteral("name"), t.name },
                                     { QStringLiteral("description"), t.description },
                                     { QStringLiteral("inputSchema"), toolSchema(t) } });
        }
        return { { QStringLiteral("tools"), list } };
    }

    // 處理一個 JSON-RPC 訊息；通知與 client 的回應不需要回覆，回傳 nullopt
    std::optional<QJsonObject> handleMessage(const QJsonValue& message)
    {
        if (!message.isObject()) {
            return errorResponse(QJsonValue::Null, kInvalidRequest, QStringLiteral("Invalid Request"));
        }
        const QJsonObject obj   = message.toObject();
        const bool isRequest    = obj.contains(QStringLiteral("id"));
        const QJsonValue id     = isRequest ? obj.value(QStringLiteral("id")) : QJsonValue(QJsonValue::Null);
        const QJsonValue method = obj.value(QStringLiteral("method"));

        if (obj.value(QStringLiteral("jsonrpc")).toString() != QLatin1String("2.0")) {
            return errorResponse(id, kInvalidRequest, QStringLiteral("Invalid Request: jsonrpc 必須是 \"2.0\""));
        }
        if (method.isUndefined()) {
            return std::nullopt;   // client 對伺服器請求的回應（我們不會送請求），忽略
        }
        if (!method.isString()) {
            return errorResponse(id, kInvalidRequest, QStringLiteral("Invalid Request: method 必須是字串"));
        }
        if (!isRequest) {
            return std::nullopt;   // 通知（例如 notifications/initialized）
        }

        const QString name       = method.toString();
        const QJsonObject params = obj.value(QStringLiteral("params")).toObject();
        QString detail;
        QJsonObject result;

        if (name == QLatin1String("initialize")) {
            result = initialize(params);
        } else if (name == QLatin1String("ping")) {
            result = {};
        } else if (name == QLatin1String("tools/list")) {
            result = listTools();
        } else if (name == QLatin1String("tools/call")) {
            detail                = params.value(QStringLiteral("name")).toString();
            const McpTool* tool   = findTool(detail);
            if (!tool) {
                return errorResponse(id, kInvalidParams, QStringLiteral("Unknown tool: %1").arg(detail));
            }
            const QJsonObject args = params.value(QStringLiteral("arguments")).toObject();
            for (const McpToolParam& p : tool->params) {
                const QJsonValue value = args.value(p.name);
                if ((p.required && value.isUndefined()) || (!value.isUndefined() && !value.isString())) {
                    return errorResponse(id, kInvalidParams,
                                         QStringLiteral("Invalid params: 參數 %1 必須是字串").arg(p.name));
                }
            }
            McpToolResult toolResult;
            try {
                toolResult = tool->handler(args.toVariantMap());
            } catch (const std::exception& e) {
                toolResult = { { McpContent::fromText(QStringLiteral("工具執行失敗：%1").arg(QString::fromUtf8(e.what()))) },
                               true };
            }
            result = toolResultJson(toolResult);
        } else {
            return errorResponse(id, kMethodNotFound, QStringLiteral("Method not found: %1").arg(name));
        }

        emit q->requestHandled(name, detail);
        return resultResponse(id, result);
    }
};

McpServer::McpServer(QString serverName, QString serverVersion, QObject* parent)
    : QObject(parent)
    , d(std::make_unique<Impl>())
{
    d->q       = this;
    d->name    = std::move(serverName);
    d->version = std::move(serverVersion);

    d->http = new QHttpServer(this);
    d->http->route(QString::fromLatin1(kPath), QHttpServerRequest::Method::Post,
                   [this](const QHttpServerRequest& request) { return handlePost(request); });
    // 不提供 SSE 串流，也沒有 session 可以刪除
    d->http->route(QString::fromLatin1(kPath), QHttpServerRequest::Method::Get | QHttpServerRequest::Method::Delete,
                   [] { return QHttpServerResponse(StatusCode::MethodNotAllowed); });
}

McpServer::~McpServer() = default;

void McpServer::setInstructions(QString instructions)
{
    d->instructions = std::move(instructions);
}

void McpServer::addTool(McpTool tool)
{
    d->tools.append(std::move(tool));
}

bool McpServer::start(quint16 port)
{
    stop();
    d->error.clear();
    if (!d->tcp) {
        d->tcp = new QTcpServer(this);
    }
    if (!d->tcp->listen(QHostAddress::LocalHost, port)) {
        d->error = d->tcp->errorString();
        return false;
    }
    if (!d->bound) {
        if (!d->http->bind(d->tcp)) {
            d->error = QStringLiteral("無法啟動 HTTP 伺服器");
            d->tcp->close();
            return false;
        }
        d->bound = true;
    }
    d->running = true;
    emit runningChanged(true);
    return true;
}

void McpServer::stop()
{
    if (!d->running) {
        return;
    }
    d->tcp->close();
    d->running = false;
    emit runningChanged(false);
}

bool McpServer::isRunning() const
{
    return d->running;
}

quint16 McpServer::port() const
{
    return d->running ? d->tcp->serverPort() : 0;
}

QString McpServer::url() const
{
    return QStringLiteral("http://127.0.0.1:%1%2").arg(port()).arg(QString::fromLatin1(kPath));
}

QString McpServer::errorString() const
{
    return d->error;
}

QHttpServerResponse McpServer::handlePost(const QHttpServerRequest& request)
{
    if (!d->running) {
        return QHttpServerResponse(StatusCode::ServiceUnavailable);
    }
    const QByteArrayView origin = request.headers().value("Origin");
    if (!origin.isEmpty() && !isLocalOrigin(origin)) {
        return jsonResponse(QJsonDocument(errorResponse(QJsonValue::Null, kInvalidRequest,
                                                        QStringLiteral("Forbidden origin"))),
                            StatusCode::Forbidden);
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(request.body(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        return jsonResponse(QJsonDocument(errorResponse(QJsonValue::Null, kParseError,
                                                        QStringLiteral("Parse error: %1").arg(parseError.errorString()))),
                            StatusCode::BadRequest);
    }

    if (doc.isArray()) {   // 舊版協定（2025-03-26）允許批次
        QJsonArray responses;
        for (const QJsonValue& message : doc.array()) {
            if (const auto response = d->handleMessage(message)) {
                responses.append(*response);
            }
        }
        return responses.isEmpty() ? QHttpServerResponse(StatusCode::Accepted) : jsonResponse(QJsonDocument(responses));
    }
    if (doc.isObject()) {
        if (const auto response = d->handleMessage(doc.object())) {
            return jsonResponse(QJsonDocument(*response));
        }
        return QHttpServerResponse(StatusCode::Accepted);
    }
    return jsonResponse(QJsonDocument(errorResponse(QJsonValue::Null, kInvalidRequest, QStringLiteral("Invalid Request"))),
                        StatusCode::BadRequest);
}

}  // namespace geobim::mcp
