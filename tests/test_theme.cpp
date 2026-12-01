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

    void iconLoads()
    {
        QVERIFY(!Theme::icon("save").isNull());
        QVERIFY(Theme::icon("does-not-exist").isNull());
    }

    void iconTintFollowsTheme()
    {
        const auto old = Theme::mode();
        for (auto mode : {Theme::Mode::Dark, Theme::Mode::Light}) {
            Theme::setMode(mode);
            const QImage img = Theme::icon("square").pixmap(16).toImage();
            const QColor want = Theme::tokenColor(mode, "textSecondary");
            bool found = false;
            for (int y = 0; y < img.height() && !found; ++y) {
                for (int x = 0; x < img.width(); ++x) {
                    const QColor c = img.pixelColor(x, y);
                    if (c.alpha() > 200) {
                        found = true;
                        QVERIFY(qAbs(c.red() - want.red()) <= 8);
                        QVERIFY(qAbs(c.green() - want.green()) <= 8);
                        QVERIFY(qAbs(c.blue() - want.blue()) <= 8);
                        break;
                    }
                }
            }
            QVERIFY(found);
        }
        Theme::setMode(old);
    }

    void iconHiDpi()
    {
        const QPixmap pm = Theme::icon("save").pixmap(QSize(16, 16), 2.0);
        QCOMPARE(pm.deviceIndependentSize().toSize(), QSize(16, 16));
        QCOMPARE(pm.width(), 32);
    }
};

QTEST_MAIN(ThemeTest)
#include "test_theme.moc"
