// Copyright (C) Zeal Ollama contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QFile>
#include <QSignalSpy>
#include <QTest>
#include <QWebEnginePage>
#include <QWebEngineScript>
#include <QWebEngineSettings>

using namespace Qt::Literals::StringLiterals;

class PageTest : public QObject
{
    Q_OBJECT

private slots:

    void restorePage()
    {
        QWebEnginePage page;
        page.settings()->setAttribute(QWebEngineSettings::JavascriptEnabled, false);
        QSignalSpy loaded(&page, &QWebEnginePage::loadFinished);
        page.setHtml(u"<html><body><h2>Title</h2><p>Use <code>foo()</code> here.</p>"
                     "<p hidden>Hidden</p><pre><code>skip()</code></pre><p><code>bar()</code></p>"
                     "<ul><li><p>Once</p></li></ul></body></html>"_s);
        QVERIFY(loaded.wait(10000));
        QFile script(QFINDTESTDATA("../../app/resources/browser/translate.js"));
        QVERIFY(script.open(QIODevice::ReadOnly));
        QVariant result;
        const auto run = [&](const QString &js) {
            result.clear();
            page.runJavaScript(js, QWebEngineScript::ApplicationWorld, [&result](const QVariant &value) {
                result = value;
            });
            QTRY_VERIFY(result.isValid());
        };
        run(QString::fromUtf8(script.readAll()));
        QCOMPARE(result.toStringList(), QStringList({u"Title"_s, u"Use foo() here."_s, u"Once"_s}));
        run(u"document.body.innerHTML"_s);
        const QString original = result.toString();
        run(u"zealTranslation.insert(1,'你好<img>');document.querySelector('p span').innerHTML"_s);
        QCOMPARE(result.toString(), u"你好&lt;img&gt;"_s);
        run(u"zealTranslation.clear();document.body.innerHTML"_s);
        QCOMPARE(result.toString(), original);
    }
};

QTEST_MAIN(PageTest)
#include "page_test.moc"
