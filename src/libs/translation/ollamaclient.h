// Copyright (C) Zeal Ollama contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QNetworkAccessManager>
#include <QPointer>

#include <functional>

namespace Zeal::Translation {

class OllamaClient final : public QObject
{
public:
    using Callback = std::function<void(const QString &result, const QString &error)>;
    explicit OllamaClient(QObject *parent = nullptr);
    void translate(QUrl endpoint, const QString &model, const QString &text, Callback done, int timeoutMs = 120000);
    void cancel();

private:
    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_pending;
    quint64 m_generation = 0;
};
} // namespace Zeal::Translation
