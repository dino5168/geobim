#pragma once

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QString>
#include <QVariantMap>

#include <functional>
#include <memory>

class QHttpServer;
class QHttpServerRequest;
class QHttpServerResponse;
class QTcpServer;

namespace geobim::mcp
{

// 工具回傳的一段內容：文字或圖片
struct McpContent
{
    enum class Type
    {
        Text,
        Image,
    };

    Type type = Type::Text;
    QString text;          // Text
    QByteArray data;       // Image：原始位元組（送出時轉 base64）
    QString mimeType;      // Image：例如 image/png

    static McpContent fromText(QString text) { return { Type::Text, std::move(text), {}, {} }; }
    static McpContent fromImage(QByteArray data, QString mimeType)
    {
        return { Type::Image, {}, std::move(data), std::move(mimeType) };
    }
};

struct McpToolResult
{
    QList<McpContent> content;
    bool isError = false;   // 工具執行失敗（例如 Lua 錯誤）；協定本身沒有錯
};

// 工具參數：都是字串
struct McpToolParam
{
    QString name;
    QString description;
    bool required = true;
};

struct McpTool
{
    QString name;
    QString description;
    QList<McpToolParam> params;
    std::function<McpToolResult(const QVariantMap& arguments)> handler;
};

// MCP 伺服器（Streamable HTTP，只有 POST /mcp，回應 application/json，不用 SSE）。
// - 只監聽 127.0.0.1；有 Origin 標頭時只接受 localhost / 127.0.0.1 / [::1]
// - 支援 initialize、ping、tools/list、tools/call 與通知；工具由 addTool 註冊
// - 請求在 Qt 事件迴圈（建立它的執行緒，通常是 UI 執行緒）處理，工具可以直接操作 UI
// JSON 只在 McpServer.cpp 內處理，工具收到的參數是 QVariantMap。
class McpServer : public QObject
{
    Q_OBJECT

public:
    static constexpr quint16 kDefaultPort = 8765;
    static constexpr const char* kPath = "/mcp";

    McpServer(QString serverName, QString serverVersion, QObject* parent = nullptr);
    ~McpServer() override;

    // initialize 回應裡給 AI 的使用說明
    void setInstructions(QString instructions);

    void addTool(McpTool tool);

    // 開始監聽 127.0.0.1:port（0 表示由系統分配）。已在執行時先停止再重新監聽
    bool start(quint16 port);
    // 停止接受請求。已建立的連線之後送來的請求回 503
    void stop();

    bool isRunning() const;
    quint16 port() const;            // 執行中的 port；停止時為 0
    QString url() const;             // 例如 http://127.0.0.1:8765/mcp
    QString errorString() const;     // start 失敗的原因

signals:
    void runningChanged(bool running);
    // 每次處理完一個 JSON-RPC 請求（method 例如 "tools/call"；tools/call 時 detail 是工具名稱）
    void requestHandled(const QString& method, const QString& detail);

private:
    QHttpServerResponse handlePost(const QHttpServerRequest& request);

    struct Impl;
    std::unique_ptr<Impl> d;
};

}  // namespace geobim::mcp
