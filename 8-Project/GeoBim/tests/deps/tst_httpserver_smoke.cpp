// 煙霧測試：Qt HttpServer 能在 127.0.0.1 監聽，並回應 POST 請求
#include <QHttpServer>
#include <QHttpServerRequest>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTest>

class TestHttpServerSmoke : public QObject
{
    Q_OBJECT

private slots:
    void postEcho()
    {
        QHttpServer server;
        server.route("/mcp", QHttpServerRequest::Method::Post,
                     [](const QHttpServerRequest& request) {
                         return QString::fromUtf8("echo:" + request.body());
                     });

        auto* tcp = new QTcpServer(&server);
        QVERIFY(tcp->listen(QHostAddress::LocalHost, 0));   // port 0：系統分配空的 port
        QVERIFY(server.bind(tcp));

        QNetworkAccessManager nam;
        QNetworkRequest request(QUrl(QStringLiteral("http://127.0.0.1:%1/mcp").arg(tcp->serverPort())));
        request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("text/plain"));
        QNetworkReply* reply = nam.post(request, QByteArray("ping"));

        QSignalSpy finished(reply, &QNetworkReply::finished);
        QVERIFY(finished.wait(5000));
        QCOMPARE(reply->error(), QNetworkReply::NoError);
        QCOMPARE(reply->readAll(), QByteArray("echo:ping"));
        reply->deleteLater();
    }
};

QTEST_GUILESS_MAIN(TestHttpServerSmoke)
#include "tst_httpserver_smoke.moc"
