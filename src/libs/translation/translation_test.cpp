// Copyright (C) Zeal Ollama contributors
// SPDX-License-Identifier: GPL-3.0-or-later
#include "ollamaclient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkProxy>
#include <QScopeGuard>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTest>
#include <QUuid>

using namespace Qt::Literals::StringLiterals;
using Zeal::Translation::OllamaClient;

class TranslationTest : public QObject
{
    Q_OBJECT

private slots:

    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }

    void requestAndCache_data()
    {
        QTest::addColumn<QString>("suffix");
        QTest::addColumn<QByteArray>("target");
        QTest::newRow("root") << QString() << QByteArray("/api/chat");
        QTest::newRow("trailing slash") << u"/"_s << QByteArray("/api/chat");
        QTest::newRow("subpath") << u"/local/ollama//"_s << QByteArray("/local/ollama/api/chat");
    }

    void requestAndCache()
    {
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        QFETCH(QString, suffix);
        QFETCH(QByteArray, target);
        QUrl url(u"http://127.0.0.1:%1%2"_s.arg(server.serverPort()).arg(suffix));
        OllamaClient client;
        QString result, error;
        const auto done = [&](const QString &value, const QString &message) {
            result = value;
            error = message;
        };
        const auto text = QUuid::createUuid().toString();
        client.translate(url, u"test"_s, text, done);
        QTRY_VERIFY(server.hasPendingConnections());
        auto *socket = server.nextPendingConnection();
        QTRY_VERIFY(socket->bytesAvailable() > 0);
        const QByteArray request = socket->readAll();
        const QByteArray expected = "POST " + target + " HTTP";
        QVERIFY2(request.startsWith(expected), request.constData());
        QVERIFY(request.contains(text.toUtf8()));
        QVERIFY(request.contains("\"stream\":false"));
        const QJsonObject message{{u"content"_s, u"{\"translation\":\"容器大小\"}"_s}};
        const QByteArray body = QJsonDocument(QJsonObject{{u"message"_s, message}}).toJson();
        socket->write("HTTP/1.1 200 OK\r\nContent-Length: " + QByteArray::number(body.size())
                      + "\r\nConnection: close\r\n\r\n" + body);
        socket->disconnectFromHost();
        QTRY_COMPARE(result, u"容器大小"_s);
        server.close();
        result.clear();
        OllamaClient another;
        another.translate(url, u"test"_s, text, done);
        QTRY_COMPARE(result, u"容器大小"_s);
        another.translate(url, u"other"_s, text, done);
        QTRY_VERIFY(!error.isEmpty());
        QVERIFY(result.isEmpty());
    }

    void translateGemmaViaSocks5()
    {
        QTcpServer proxy;
        QVERIFY(proxy.listen(QHostAddress::LocalHost));
        const QNetworkProxy original = QNetworkProxy::applicationProxy();
        const auto restore = qScopeGuard([original] {
            QNetworkProxy::setApplicationProxy(original);
        });
        OllamaClient client;
        QNetworkProxy::setApplicationProxy(
            QNetworkProxy(QNetworkProxy::Socks5Proxy, u"127.0.0.1"_s, proxy.serverPort()));
        const QString text = QUuid::createUuid().toString();
        QString result, error;
        client.translate(QUrl(u"http://192.0.2.1:11434"_s),
                         u"translategemma:4b"_s,
                         text,
                         [&](const QString &value, const QString &message) {
            result = value;
            error = message;
        });

        QTRY_VERIFY(proxy.hasPendingConnections());
        auto *socket = proxy.nextPendingConnection();
        QTRY_VERIFY(socket->bytesAvailable() >= 3);
        const QByteArray greeting = socket->readAll();
        QCOMPARE(greeting.at(0), char(5));
        socket->write(QByteArray::fromHex("0500"));
        QTRY_VERIFY(socket->bytesAvailable() >= 10);
        const auto connectRequest = socket->readAll();
        QVERIFY(connectRequest.startsWith(QByteArray::fromHex("050100")));
        socket->write(QByteArray::fromHex("050000017f0000011f90"));
        QTRY_VERIFY(socket->peek(socket->bytesAvailable()).contains(text.toUtf8()));
        const QByteArray request = socket->readAll();
        QVERIFY(request.startsWith("POST /api/chat HTTP"));
        const auto json = QJsonDocument::fromJson(request.mid(request.indexOf("\r\n\r\n") + 4)).object();
        QCOMPARE(json.value(u"model"_s).toString(), u"translategemma:4b"_s);
        QVERIFY(!json.contains(u"format"_s));
        QVERIFY(!json.contains(u"think"_s));
        const QJsonArray messages = json.value(u"messages"_s).toArray();
        QCOMPARE(messages.size(), 1);
        QCOMPARE(messages.at(0).toObject().value(u"role"_s).toString(), u"user"_s);
        QVERIFY(messages.at(0).toObject().value(u"content"_s).toString().endsWith(text));
        const QByteArray body = R"({"message":{"content":"测试译文"},"done":true})";
        socket->write("HTTP/1.1 200 OK\r\nContent-Length: " + QByteArray::number(body.size())
                      + "\r\nConnection: close\r\n\r\n" + body);
        socket->disconnectFromHost();
        QTRY_VERIFY(!result.isEmpty() || !error.isEmpty());
        QVERIFY2(error.isEmpty(), qPrintable(error));
        QCOMPARE(result, u"测试译文"_s);
    }

    void malformedResponse()
    {
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        const QUrl url(u"http://127.0.0.1:%1"_s.arg(server.serverPort()));
        OllamaClient client;
        QString error;
        const QString text = QUuid::createUuid().toString();
        for (const QByteArray &body : {QByteArray("not json"), QByteArray("{\"error\":\"missing model\"}")}) {
            error.clear();
            client.translate(url, u"test"_s, text, [&error](const QString &value, const QString &message) {
                QVERIFY(value.isEmpty());
                error = message;
            });
            QTRY_VERIFY(server.hasPendingConnections());
            auto *socket = server.nextPendingConnection();
            QTRY_VERIFY(socket->bytesAvailable() > 0);
            socket->readAll();
            socket->write("HTTP/1.1 200 OK\r\nContent-Length: " + QByteArray::number(body.size())
                          + "\r\nConnection: close\r\n\r\n" + body);
            socket->disconnectFromHost();
            QTRY_VERIFY(!error.isEmpty());
        }
        QCOMPARE(error, u"missing model"_s);
    }

    void validationAndTimeout()
    {
        OllamaClient client;
        int calls = 0;
        const auto done = [&](const QString &value, const QString &error) {
            QVERIFY(value.isEmpty());
            QVERIFY(!error.isEmpty());
            ++calls;
        };
        client.translate(QUrl(u"file:///tmp"_s), u"test"_s, u"sample"_s, done);
        QCOMPARE(calls, 1);
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        QUrl url(u"http://127.0.0.1:%1"_s.arg(server.serverPort()));
        client.translate(url, u"test"_s, u"timeout"_s, done, 100);
        QTRY_COMPARE(calls, 2);
        client.translate(url, u"test"_s, u"cancel"_s, done, 50);
        client.cancel();
        QTest::qWait(100);
        QCOMPARE(calls, 2);
    }
};

QTEST_GUILESS_MAIN(TranslationTest)
#include "translation_test.moc"
