// Copyright (C) Zeal Ollama contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QUrl>
#include <QVariant>

class QWebEngineView;

namespace Zeal::Translation {
class OllamaClient;
} // namespace Zeal::Translation

namespace Zeal::Browser {
class PageTranslator final : public QObject
{
public:
    explicit PageTranslator(QWebEngineView *view);
    QString actionText() const;
    void toggle();

private:
    void reset();
    void next();
    void fail(const QString &message);

    QWebEngineView *m_view;
    Translation::OllamaClient *m_client;
    QUrl m_endpoint;
    QString m_model;
    QVariantList m_paragraphs;
    qsizetype m_index = 0;
    quint64 m_generation = 0;
    bool m_active = false;
};
} // namespace Zeal::Browser
