// Copyright (C) Zeal Ollama contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "pagetranslator.h"

#include <core/application.h>
#include <core/settings.h>

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMessageBox>
#include <QPointer>
#include <QWebEngineScript>
#include <QWebEngineView>

#include <translation/ollamaclient.h>

namespace Zeal::Browser {
namespace {
using namespace Qt::Literals::StringLiterals;
constexpr auto World = QWebEngineScript::ApplicationWorld;
} // namespace

PageTranslator::PageTranslator(QWebEngineView *view)
    : QObject(view)
    , m_view(view)
    , m_client(new Translation::OllamaClient(this))
{
    connect(view, &QWebEngineView::loadStarted, this, &PageTranslator::reset);
}

QString PageTranslator::actionText() const
{
    if (!m_active) {
        return tr("Translate Page with Ollama");
    }
    return m_index < m_paragraphs.size() ? tr("Cancel Translation (%1/%2)").arg(m_index).arg(m_paragraphs.size())
                                         : tr("Show Original Page");
}

void PageTranslator::reset()
{
    ++m_generation;
    m_client->cancel();
    m_active = false;
    m_paragraphs.clear();
    m_index = 0;
}

void PageTranslator::toggle()
{
    if (m_active) {
        reset();
        m_view->page()->runJavaScript(u"globalThis.zealTranslation?.clear()"_s, World);
        return;
    }
    const auto *settings = Core::Application::instance()->settings();
    m_endpoint = QUrl(settings->ollamaUrl);
    m_model = settings->ollamaModel;
    m_active = true;
    QFile script(u":/browser/translate.js"_s);
    if (!script.open(QIODevice::ReadOnly)) {
        fail(tr("Could not load the translation script."));
        return;
    }
    m_view->page()->runJavaScript(QString::fromUtf8(script.readAll()),
                                  World,
                                  [self = QPointer<PageTranslator>(this),
                                   generation = m_generation](const QVariant &result) {
        if (!self || self->m_generation != generation) {
            return;
        }
        self->m_paragraphs = result.toList();
        if (self->m_paragraphs.isEmpty()) {
            self->fail(tr("No translatable paragraphs found."));
            return;
        }
        self->next();
    });
}

void PageTranslator::fail(const QString &message)
{
    toggle();
    auto *box = new QMessageBox(QMessageBox::Warning, tr("Page translation"), message, QMessageBox::Ok, m_view);
    box->setTextFormat(Qt::PlainText);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->open();
}

void PageTranslator::next()
{
    if (m_index == m_paragraphs.size()) {
        return;
    }
    m_client->translate(m_endpoint,
                        m_model,
                        m_paragraphs.at(m_index).toString(),
                        [this](const QString &result, const QString &error) {
        if (!error.isEmpty()) {
            fail(error);
            return;
        }
        const QJsonArray args{static_cast<int>(m_index), result};
        const auto json = QString::fromUtf8(QJsonDocument(args).toJson(QJsonDocument::Compact));
        m_view->page()->runJavaScript(u"globalThis.zealTranslation?.insert(...%1)"_s.arg(json), World);
        ++m_index;
        next();
    });
}
} // namespace Zeal::Browser
