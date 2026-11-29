/*
  Q Light Controller Plus - Unit test
  mcp_server_security_test.cpp

  Copyright (c) QLC+ contributors

  Licensed under the Apache License, Version 2.0 (the "License");
*/

#include "mcp_server_security_test.h"
#include "mcpserver.h"
#include "doc.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPair>
#include <QSignalSpy>
#include <QTcpServer>
#include <QtTest>
#include <nlohmann/json.hpp>

using Json = nlohmann::json;

void McpServerSecurity_Test::rejectsUntrustedHostAndOrigin()
{
    QTcpServer port;
    QVERIFY(port.listen(QHostAddress::LocalHost, 0));
    const quint16 number = port.serverPort();
    port.close();

    Doc doc(nullptr);
    McpServer server(&doc, nullptr);
    server.startHttp(number);
    const auto stop = qScopeGuard([&]() { server.stopHttp(); });
    QNetworkAccessManager network;
    const Json initialize{
        {"jsonrpc", "2.0"}, {"id", 1}, {"method", "initialize"},
        {"params", {{"protocolVersion", "2025-03-26"},
                    {"capabilities", Json::object()},
                    {"clientInfo", {{"name", "host-guard-test"}, {"version", "1"}}}}}
    };
    const QByteArray payload = QByteArray::fromStdString(initialize.dump());
    const auto statusFor = [&](const QByteArray &host, const QByteArray &origin) {
        QNetworkRequest request(QUrl(QStringLiteral("http://127.0.0.1:%1/mcp").arg(number)));
        request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        request.setRawHeader("Accept", "application/json, text/event-stream");
        request.setRawHeader("Host", host);
        if (!origin.isEmpty())
            request.setRawHeader("Origin", origin);
        QNetworkReply *reply = network.post(request, payload);
        QSignalSpy finished(reply, &QNetworkReply::finished);
        if (!reply->isFinished())
            finished.wait(5000);
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray session = reply->rawHeader("Mcp-Session-Id");
        reply->deleteLater();
        return qMakePair(status, session);
    };

    const QPair<int, QByteArray> rebound = statusFor(
        QStringLiteral("attacker.example:%1").arg(number).toUtf8(),
        QStringLiteral("http://attacker.example:%1").arg(number).toUtf8());
    QCOMPARE(rebound.first, 421);
    QVERIFY(rebound.second.isEmpty());

    const QPair<int, QByteArray> foreignOrigin = statusFor(
        QStringLiteral("127.0.0.1:%1").arg(number).toUtf8(),
        QStringLiteral("http://attacker.example:%1").arg(number).toUtf8());
    QCOMPARE(foreignOrigin.first, 403);
    QVERIFY(foreignOrigin.second.isEmpty());

    const QPair<int, QByteArray> local = statusFor(
        QStringLiteral("127.0.0.1:%1").arg(number).toUtf8(), QByteArray());
    QCOMPARE(local.first, 200);
    QVERIFY(!local.second.isEmpty());
}

QTEST_GUILESS_MAIN(McpServerSecurity_Test)
