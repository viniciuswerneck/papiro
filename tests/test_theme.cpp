#include "ui/Theme.h"

#include <QRegularExpression>
#include <QtTest>

using namespace papiro;

class ThemeTest : public QObject
{
    Q_OBJECT

private slots:
    void tokenColorReadsMode()
    {
        QCOMPARE(Theme::tokenColor(Theme::Mode::Dark, "chrome"), QColor("#181818"));
        QCOMPARE(Theme::tokenColor(Theme::Mode::Dark, "accent"), QColor("#3794FF"));
        QVERIFY(!Theme::tokenColor(Theme::Mode::Dark, "nope").isValid());
    }

    void resolveTokensReplaces()
    {
        QCOMPARE(Theme::resolveTokens("a{color:@accent;background:@chrome}", Theme::Mode::Dark),
                 QString("a{color:#3794ff;background:#181818}"));
        QCOMPARE(Theme::resolveTokens("@nope", Theme::Mode::Dark), QString("@nope"));
    }

    void qssHasNoUnresolvedTokens()
    {
        for (auto mode : {Theme::Mode::Light, Theme::Mode::Dark}) {
            const QString qss = Theme::fluentQSS(mode);
            QVERIFY(!qss.isEmpty());
            QVERIFY(!qss.contains(QRegularExpression("@[A-Za-z]")));
        }
    }

    void editorColorsFollowTokens()
    {
        for (auto mode : {Theme::Mode::Light, Theme::Mode::Dark}) {
            const QColor editor = Theme::tokenColor(mode, "editor");
            QVERIFY(editor.isValid());
            QCOMPARE(Theme::colors(mode).gutterBackground, editor);
            QCOMPARE(Theme::palette(mode).color(QPalette::Base), editor);
            const QColor selection = Theme::tokenColor(mode, "selection");
            QVERIFY(selection.isValid());
            QCOMPARE(Theme::palette(mode).color(QPalette::Highlight), selection);
        }
    }
};

QTEST_MAIN(ThemeTest)
#include "test_theme.moc"
