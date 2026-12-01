#include "app/Document.h"
#include "app/MainWindow.h"
#include "editor/Editor.h"
#include "ui/FindReplaceDialog.h"
#include "ui/FluentTitleBar.h"
#include "ui/FramelessResizer.h"
#include "ui/PreferencesDialog.h"
#include "ui/PrintPreviewDialog.h"
#include "ui/TabCloseButton.h"
#include "ui/Theme.h"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDir>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QFontMetrics>
#include <QLabel>
#include <QLineEdit>
#include <QMenuBar>
#include <QMenu>
#include <QProcess>
#include <QPainter>
#include <QPushButton>
#include <QStandardPaths>
#include <QStatusBar>
#include <QScopedPointer>
#include <QSettings>
#include <QSignalSpy>
#include <QTabBar>
#include <QTabWidget>
#include <QToolBar>
#include <QToolButton>
#include <QTemporaryDir>
#include <QTextCursor>
#include <QTimer>
#include <QTreeWidget>
#include <QtTest>

using namespace papiro;

class TestMainWindow : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();
    void restoresPreviousSession();
    void disabledSessionStartsEmpty();
    void findResultsPanel();
    void findInFolder();
    void macroRecordingPersists();
    void macroShortcuts();
    void preferencesDialogRoundTrip();
    void preferencesApplyToWindow();
    void themeActionPersists();
    void largeFileOpensInReadOnlyPreview();
    void markCleanClearsModifiedState();
    void printPreviewExpandsTokens();
    void toolbarIsIconOnly();
    void toolbarTooltipsShowShortcut();
    void recordIconTurnsRedWhileRecording();
    void iconsRetintOnThemeSwitch();
    void tabTextHasNoAsterisk();
    void tabButtonShowsModified();
    void tabCloseButtonCloses();
    void longTabNamesElide();
    void shortTabNameNotElided();
    void statusHidesEmptySegments();
    void statusOrder();
    void encodingButtonOpensMenu();
    void branchShownInRepo();
    void branchUnbornDetachedAndRefresh();
    void statusButtonsFitStatusBar();
    void helpMenuHasOnlyAboutPapiro();
    void keyboardShortcutsDialogOpens();
#ifdef Q_OS_LINUX
    void linuxUsesCustomTitleBarByDefault();
    void systemTitleBarPreference();
    void menuItemIsNotDragArea();
    void resizerInactiveWhenMaximized();
    void titleBarFollowsWindowTitle();
    void titleBarMovesOnlyAfterDrag();
    void titleBarMenusAreOpaque();
#endif

private:
    QTemporaryDir m_settingsDirectory;
};

void TestMainWindow::initTestCase()
{
    QVERIFY(m_settingsDirectory.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_settingsDirectory.path());
    QCoreApplication::setOrganizationName(QStringLiteral("PapiroTest"));
    QCoreApplication::setApplicationName(QStringLiteral("PapiroTest"));
}

void TestMainWindow::init()
{
    QSettings settings;
    settings.clear();
    Theme::setMode(Theme::Mode::Light);
}

void TestMainWindow::cleanup()
{
    Theme::apply(Theme::Mode::Light);
}

void TestMainWindow::restoresPreviousSession()
{
    QTemporaryDir documents;
    QVERIFY(documents.isValid());
    const QString path = documents.filePath(QStringLiteral("nota.txt"));

    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("alpha\nbeta\ngamma\n");
    file.close();

    {
        MainWindow window;
        window.show();
        window.openFile(path);

        auto *tabs = window.findChild<QTabWidget *>();
        QVERIFY(tabs);
        QCOMPARE(tabs->count(), 1);

        auto *document = qobject_cast<Document *>(tabs->currentWidget());
        QVERIFY(document);
        document->editor()->gotoLine(2, 3);

        QVERIFY(window.close());
    }

    QSettings settings;
    QCOMPARE(settings.value(QStringLiteral("session/files")).toStringList(),
             QStringList({path}));
    QCOMPARE(settings.value(QStringLiteral("session/active")).toInt(), 0);

    MainWindow restored;
    restored.show();

    auto *tabs = restored.findChild<QTabWidget *>();
    QVERIFY(tabs);
    QCOMPARE(tabs->count(), 1);

    auto *document = qobject_cast<Document *>(tabs->currentWidget());
    QVERIFY(document);
    QCOMPARE(document->filePath(), QFileInfo(path).absoluteFilePath());
    QCOMPARE(document->editor()->currentLine(), 2);
    QCOMPARE(document->editor()->currentColumn(), 3);
    QCOMPARE(document->editor()->toPlainText(), QStringLiteral("alpha\nbeta\ngamma\n"));
}

void TestMainWindow::disabledSessionStartsEmpty()
{
    QSettings settings;
    settings.setValue(QStringLiteral("session/restore"), false);

    MainWindow window;
    window.show();

    auto *tabs = window.findChild<QTabWidget *>();
    QVERIFY(tabs);
    QCOMPARE(tabs->count(), 1);

    auto *document = qobject_cast<Document *>(tabs->currentWidget());
    QVERIFY(document);
    QVERIFY(document->filePath().isEmpty());
}

void TestMainWindow::findResultsPanel()
{
    QTemporaryDir documents;
    QVERIFY(documents.isValid());
    const QString path = documents.filePath(QStringLiteral("busca.txt"));

    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("alpha beta\ngamma alpha\n");
    file.close();

    MainWindow window;
    window.show();
    window.openFile(path);

    QVERIFY(QMetaObject::invokeMethod(&window, "showFindReplace", Qt::DirectConnection));

    auto *dialog = window.findChild<FindReplaceDialog *>();
    QVERIFY(dialog);
    auto *findEdit = dialog->findChild<QLineEdit *>(QStringLiteral("FindLineEdit"));
    QVERIFY(findEdit);
    findEdit->setText(QStringLiteral("alpha"));

    auto *findAll = dialog->findChild<QPushButton *>(QStringLiteral("FindAllButton"));
    QVERIFY(findAll);
    findAll->click();

    auto *tree = window.findChild<QTreeWidget *>(QStringLiteral("SearchResultsView"));
    QVERIFY(tree);
    QCOMPARE(tree->topLevelItemCount(), 1);
    QTreeWidgetItem *root = tree->topLevelItem(0);
    QCOMPARE(root->childCount(), 2);

    QTreeWidgetItem *second = root->child(1);
    tree->itemActivated(second, 0);

    auto *tabs = window.findChild<QTabWidget *>();
    QVERIFY(tabs);
    auto *document = qobject_cast<Document *>(tabs->currentWidget());
    QVERIFY(document);
    QCOMPARE(document->editor()->currentLine(), 2);
}

void TestMainWindow::findInFolder()
{
    QTemporaryDir documents;
    QVERIFY(documents.isValid());
    QDir root(documents.path());
    QVERIFY(root.mkpath(QStringLiteral("sub")));

    const QString firstPath = root.filePath(QStringLiteral("a.txt"));
    QFile first(firstPath);
    QVERIFY(first.open(QIODevice::WriteOnly));
    first.write("alpha\nbeta alpha\n");
    first.close();

    const QString nestedPath = root.filePath(QStringLiteral("sub/b.txt"));
    QFile nested(nestedPath);
    QVERIFY(nested.open(QIODevice::WriteOnly));
    nested.write("alpha again\n");
    nested.close();

    MainWindow window;
    window.show();
    QVERIFY(QMetaObject::invokeMethod(&window, "showFindReplace", Qt::DirectConnection));

    auto *dialog = window.findChild<FindReplaceDialog *>();
    QVERIFY(dialog);
    auto *findEdit = dialog->findChild<QLineEdit *>(QStringLiteral("FindLineEdit"));
    QVERIFY(findEdit);
    findEdit->setText(QStringLiteral("alpha"));
    dialog->setSearchFolder(documents.path());

    auto *findInFolder = dialog->findChild<QPushButton *>(
        QStringLiteral("FindInFolderButton"));
    QVERIFY(findInFolder);
    findInFolder->click();

    auto *tree = window.findChild<QTreeWidget *>(QStringLiteral("SearchResultsView"));
    QVERIFY(tree);
    QCOMPARE(tree->topLevelItemCount(), 2);

    int totalMatches = 0;
    QTreeWidgetItem *nestedRoot = nullptr;
    for (int i = 0; i < tree->topLevelItemCount(); ++i) {
        QTreeWidgetItem *item = tree->topLevelItem(i);
        totalMatches += item->childCount();
        if (item->text(0).contains(QStringLiteral("b.txt")))
            nestedRoot = item;
    }
    QCOMPARE(totalMatches, 3);
    QVERIFY(nestedRoot);
    QCOMPARE(nestedRoot->childCount(), 1);

    tree->itemActivated(nestedRoot->child(0), 0);

    auto *tabs = window.findChild<QTabWidget *>();
    QVERIFY(tabs);
    auto *document = qobject_cast<Document *>(tabs->currentWidget());
    QVERIFY(document);
    QCOMPARE(document->filePath(), QFileInfo(nestedPath).absoluteFilePath());
    QCOMPARE(document->editor()->currentLine(), 1);
    QCOMPARE(document->editor()->currentColumn(), 1);
}

void TestMainWindow::macroRecordingPersists()
{
    const QString macroDirectory = MacroManager::defaultDirectory();
    QDir(macroDirectory).removeRecursively();

    MainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    auto *tabs = window.findChild<QTabWidget *>();
    QVERIFY(tabs);
    auto *document = qobject_cast<Document *>(tabs->currentWidget());
    QVERIFY(document);
    document->editor()->setFocus();

    QVERIFY(QMetaObject::invokeMethod(&window, "startMacroRecording", Qt::DirectConnection));
    QTest::keyClicks(document->editor(), QStringLiteral("abc"));
    QVERIFY(QMetaObject::invokeMethod(&window, "stopMacroRecording", Qt::DirectConnection));

    const QStringList files = QDir(macroDirectory).entryList({"*.tpm"}, QDir::Files);
    QCOMPARE(files.size(), 1);

    QString error;
    QScopedPointer<Macro> macro(
        Macro::loadFromFile(QDir(macroDirectory).filePath(files.first()), &error));
    QVERIFY2(macro, qPrintable(error));
    QVERIFY(!macro->actions().isEmpty());

    QVERIFY(QMetaObject::invokeMethod(&window, "saveMacroToSlot", Qt::DirectConnection,
                                      Q_ARG(int, 0)));

    QFile manifest(QDir(macroDirectory).filePath(QStringLiteral("slots.json")));
    QVERIFY(manifest.open(QIODevice::ReadOnly));
    QVERIFY(manifest.readAll().contains("\"slot\": 0"));

    QDir(macroDirectory).removeRecursively();
}

void TestMainWindow::macroShortcuts()
{
    const QString macroDirectory = MacroManager::defaultDirectory();
    QDir(macroDirectory).removeRecursively();

    MainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.activateWindow();
    QApplication::setActiveWindow(&window);

    auto *tabs = window.findChild<QTabWidget *>();
    QVERIFY(tabs);
    auto *document = qobject_cast<Document *>(tabs->currentWidget());
    QVERIFY(document);
    Editor *editor = document->editor();
    editor->setFocus();
    QTest::qWait(20);

    QAction *recordAction = nullptr;
    QAction *stopAction = nullptr;
    QAction *playAction = nullptr;
    for (QAction *action : window.findChildren<QAction *>()) {
        if (action->shortcut() == QKeySequence(Qt::CTRL | Qt::Key_F9))
            recordAction = action;
        else if (action->shortcut() == QKeySequence(Qt::CTRL | Qt::Key_F10))
            stopAction = action;
        else if (action->shortcut() == QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F9))
            playAction = action;
    }
    QVERIFY(recordAction);
    QVERIFY(stopAction);
    QVERIFY(playAction);

    QTest::keyClick(editor, Qt::Key_F9, Qt::ControlModifier);
    QTRY_VERIFY_WITH_TIMEOUT(!recordAction->isEnabled(), 2000);

    QTest::keyClicks(editor, QStringLiteral("abc"));
    QTest::keyClick(editor, Qt::Key_F10, Qt::ControlModifier);
    QTRY_VERIFY_WITH_TIMEOUT(recordAction->isEnabled(), 2000);

    editor->selectAll();
    QTest::keyClick(editor, Qt::Key_Delete);
    QVERIFY(editor->toPlainText().isEmpty());

    QTest::keyClick(editor, Qt::Key_F9, Qt::ControlModifier | Qt::ShiftModifier);
    QTRY_COMPARE_WITH_TIMEOUT(editor->toPlainText(), QStringLiteral("abc"), 2000);

    QVERIFY(QMetaObject::invokeMethod(&window, "saveMacroToSlot", Qt::DirectConnection,
                                      Q_ARG(int, 0)));
    editor->selectAll();
    QTest::keyClick(editor, Qt::Key_Delete);
    QVERIFY(editor->toPlainText().isEmpty());

    QTest::keyClick(editor, Qt::Key_1, Qt::ControlModifier | Qt::ShiftModifier);
    QTRY_COMPARE_WITH_TIMEOUT(editor->toPlainText(), QStringLiteral("abc"), 2000);

    QDir(macroDirectory).removeRecursively();
}

void TestMainWindow::preferencesDialogRoundTrip()
{
    Preferences current;
    current.editorFont = QFont(QStringLiteral("Monospace"), 12);
    current.theme = Theme::Mode::Light;
    current.restoreSession = true;
    current.wordWrap = false;
    current.lineNumbers = true;
    current.spellCheck = true;
    current.searchMatchCase = false;
    current.searchWholeWord = false;
    current.searchRegex = false;
    current.searchWrap = true;

    PreferencesDialog dialog(current);

    auto *fontLabel = dialog.findChild<QLabel *>(QStringLiteral("PreferencesFontLabel"));
    QVERIFY(fontLabel);
    QVERIFY(fontLabel->text().contains(QStringLiteral("Monospace")));

    auto *theme = dialog.findChild<QComboBox *>(QStringLiteral("PreferencesThemeCombo"));
    auto *language = dialog.findChild<QComboBox *>(QStringLiteral("PreferencesLanguageCombo"));
    auto *restore = dialog.findChild<QCheckBox *>(QStringLiteral("PreferencesRestoreSession"));
    auto *wordWrap = dialog.findChild<QCheckBox *>(QStringLiteral("PreferencesWordWrap"));
    auto *matchCase = dialog.findChild<QCheckBox *>(QStringLiteral("PreferencesMatchCase"));
    auto *wholeWord = dialog.findChild<QCheckBox *>(QStringLiteral("PreferencesWholeWord"));
    auto *systemTitleBar = dialog.findChild<QCheckBox *>(QStringLiteral("PreferencesSystemTitleBar"));
    QVERIFY(systemTitleBar);
    QVERIFY(!systemTitleBar->isChecked());
    systemTitleBar->setChecked(true);
    QVERIFY(theme);
    QVERIFY(language);
    QVERIFY(restore);
    QVERIFY(wordWrap);
    QVERIFY(matchCase);
    QVERIFY(wholeWord);

    QCOMPARE(language->currentData().toString(), QString());
    theme->setCurrentIndex(theme->findData(QStringLiteral("dark")));
    language->setCurrentIndex(language->findData(QStringLiteral("es")));
    restore->setChecked(false);
    wordWrap->setChecked(true);
    matchCase->setChecked(true);
    wholeWord->setChecked(true);

    const Preferences result = dialog.preferences();
    QCOMPARE(result.theme, Theme::Mode::Dark);
    QCOMPARE(result.language, QStringLiteral("es"));
    QVERIFY(!result.restoreSession);
    QVERIFY(result.wordWrap);
    QVERIFY(result.searchMatchCase);
    QVERIFY(result.searchWholeWord);
    QCOMPARE(result.editorFont.family(), QStringLiteral("Monospace"));
    QVERIFY(result.useSystemTitleBar);
}

void TestMainWindow::preferencesApplyToWindow()
{
    {
        MainWindow window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        QVERIFY(QMetaObject::invokeMethod(&window, "showFindReplace", Qt::DirectConnection));
        auto *findDialog = window.findChild<FindReplaceDialog *>();
        QVERIFY(findDialog);

        bool dialogSeen = false;
        QTimer::singleShot(0, [&] {
            auto *dialog = window.findChild<PreferencesDialog *>();
            dialogSeen = dialog != nullptr;
            if (!dialog)
                return;

            auto *theme = dialog->findChild<QComboBox *>(
                QStringLiteral("PreferencesThemeCombo"));
            auto *restore = dialog->findChild<QCheckBox *>(
                QStringLiteral("PreferencesRestoreSession"));
            auto *matchCase = dialog->findChild<QCheckBox *>(
                QStringLiteral("PreferencesMatchCase"));
            auto *wholeWord = dialog->findChild<QCheckBox *>(
                QStringLiteral("PreferencesWholeWord"));
            auto *wrap = dialog->findChild<QCheckBox *>(QStringLiteral("PreferencesWrap"));
            QVERIFY(theme);
            QVERIFY(restore);
            QVERIFY(matchCase);
            QVERIFY(wholeWord);
            QVERIFY(wrap);

            theme->setCurrentIndex(theme->findData(QStringLiteral("dark")));
            restore->setChecked(false);
            matchCase->setChecked(true);
            wholeWord->setChecked(true);
            wrap->setChecked(false);
            dialog->accept();
        });

        QVERIFY(QMetaObject::invokeMethod(&window, "openPreferences", Qt::DirectConnection));
        QVERIFY(dialogSeen);

        QCOMPARE(Theme::mode(), Theme::Mode::Dark);
        QSettings settings;
        QCOMPARE(settings.value(QStringLiteral("ui/theme")).toString(), QStringLiteral("dark"));
        QVERIFY(settings.value(QStringLiteral("search/matchCase")).toBool());
        QVERIFY(settings.value(QStringLiteral("search/wholeWord")).toBool());
        QVERIFY(!settings.value(QStringLiteral("search/wrap"), true).toBool());
        QVERIFY(!settings.value(QStringLiteral("session/restore"), true).toBool());

        auto *dialogMatchCase = findDialog->findChild<QCheckBox *>(
            QStringLiteral("FindMatchCaseCheck"));
        auto *dialogWholeWord = findDialog->findChild<QCheckBox *>(
            QStringLiteral("FindWholeWordCheck"));
        auto *dialogWrap = findDialog->findChild<QCheckBox *>(QStringLiteral("FindWrapCheck"));
        QVERIFY(dialogMatchCase);
        QVERIFY(dialogWholeWord);
        QVERIFY(dialogWrap);
        QVERIFY(dialogMatchCase->isChecked());
        QVERIFY(dialogWholeWord->isChecked());
        QVERIFY(!dialogWrap->isChecked());
    }

    QSettings settings;
    settings.remove(QStringLiteral("search"));
    settings.setValue(QStringLiteral("ui/theme"), QStringLiteral("light"));
    settings.setValue(QStringLiteral("session/restore"), true);
    Theme::apply(Theme::Mode::Light);
}

void TestMainWindow::themeActionPersists()
{
    MainWindow window;
    window.show();

    QAction *darkAction = nullptr;
    QAction *lightAction = nullptr;
    for (QAction *action : window.findChildren<QAction *>()) {
        const QString key = action->data().toString();
        if (key == QStringLiteral("dark"))
            darkAction = action;
        else if (key == QStringLiteral("light"))
            lightAction = action;
    }
    QVERIFY(darkAction);
    QVERIFY(lightAction);
    QVERIFY(lightAction->isChecked());

    darkAction->trigger();
    QCOMPARE(Theme::mode(), Theme::Mode::Dark);
    QVERIFY(darkAction->isChecked());
    QCOMPARE(qApp->palette().color(QPalette::Base),
             Theme::palette(Theme::Mode::Dark).color(QPalette::Base));

    QSettings settings;
    QCOMPARE(settings.value(QStringLiteral("ui/theme")).toString(), QStringLiteral("dark"));

    lightAction->trigger();
    QCOMPARE(Theme::mode(), Theme::Mode::Light);
    QCOMPARE(settings.value(QStringLiteral("ui/theme")).toString(), QStringLiteral("light"));
}

void TestMainWindow::largeFileOpensInReadOnlyPreview()
{
    qputenv("PAPIRO_LARGE_FILE_THRESHOLD_MB", "1");
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    const QString bigPath = directory.filePath(QStringLiteral("grande.txt"));
    {
        QFile file(bigPath);
        QVERIFY(file.open(QIODevice::WriteOnly));
        const QByteArray chunk(1024 * 1024, 'x');
        for (int i = 0; i < 9; ++i)
            QCOMPARE(file.write(chunk), chunk.size());
    }

    Document document;
    QString error;
    QVERIFY2(document.loadFile(bigPath, &error), qPrintable(error));
    QVERIFY(document.isLargeFile());
    QVERIFY(document.editor()->isReadOnly());
    QVERIFY(document.truncatedBytes() > 0);
    QCOMPARE(document.largeFileSize(), QFileInfo(bigPath).size());
    QVERIFY(!document.editor()->document()->isEmpty());

    // Saving a truncated preview must not overwrite anything.
    const QString copyPath = directory.filePath(QStringLiteral("copia.txt"));
    QVERIFY(!document.saveFile(copyPath, &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!QFileInfo::exists(copyPath));

    // A small file restores the normal editable mode.
    const QString smallPath = directory.filePath(QStringLiteral("pequeno.txt"));
    {
        QFile file(smallPath);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("linha 1\nlinha 2\n");
    }
    QVERIFY2(document.loadFile(smallPath, &error), qPrintable(error));
    QVERIFY(!document.isLargeFile());
    QVERIFY(!document.editor()->isReadOnly());
    QCOMPARE(document.truncatedBytes(), qint64(0));

    qunsetenv("PAPIRO_LARGE_FILE_THRESHOLD_MB");
}

void TestMainWindow::markCleanClearsModifiedState()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("limpo.txt"));
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("conteudo\n");
    }

    MainWindow window;
    window.show();
    window.openFile(path);

    auto *tabs = window.findChild<QTabWidget *>();
    QVERIFY(tabs);
    auto *document = qobject_cast<Document *>(tabs->currentWidget());
    QVERIFY(document);

    document->editor()->moveCursor(QTextCursor::End);
    document->editor()->insertPlainText("alterado");
    QVERIFY(document->isModified());

    QAction *markClean = nullptr;
    for (QAction *action : window.findChildren<QAction *>()) {
        if (action->text().contains(QStringLiteral("Mark Document"))) {
            markClean = action;
            break;
        }
    }
    QVERIFY(markClean);
    QVERIFY(markClean->isEnabled());
    markClean->trigger();
    QVERIFY(!document->isModified());

    QVERIFY(window.close());
}

void TestMainWindow::printPreviewExpandsTokens()
{
    const QDateTime when(QDate(2026, 10, 24), QTime(15, 30));
    const QString expanded = PrintPreviewDialog::expandTokens(
        QStringLiteral("${filename}|${page}/${totalPages}|${date}|${unknown}"),
        QStringLiteral("a.txt"), QStringLiteral("/tmp/a.txt"),
        QStringLiteral("Title"), when, 2, 7);
    QCOMPARE(expanded, QStringLiteral("a.txt|2/7|2026-10-24|${unknown}"));
}

namespace {

QAction *findAction(QWidget *window, const QString &name)
{
    return window->findChild<QAction *>(name);
}

// True when the icon has an opaque pixel within `tolerance` of `color`.
bool iconHasColor(const QIcon &icon, const QColor &color, int tolerance = 8)
{
    const QImage image = icon.pixmap(16, 16).toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor pixel = image.pixelColor(x, y);
            if (pixel.alpha() < 250)
                continue;
            if (qAbs(pixel.red() - color.red()) <= tolerance
                && qAbs(pixel.green() - color.green()) <= tolerance
                && qAbs(pixel.blue() - color.blue()) <= tolerance)
                return true;
        }
    }
    return false;
}

QAction *themeAction(QWidget *window, const QString &key)
{
    for (QAction *action : window->findChildren<QAction *>()) {
        if (action->data().toString() == key)
            return action;
    }
    return nullptr;
}

} // namespace

void TestMainWindow::toolbarIsIconOnly()
{
    MainWindow window;
    auto *toolbar = window.findChild<QToolBar *>(QStringLiteral("MainToolbar"));
    QVERIFY(toolbar);
    QCOMPARE(toolbar->toolButtonStyle(), Qt::ToolButtonIconOnly);
    QCOMPARE(toolbar->iconSize(), QSize(16, 16));

    QStringList names;
    for (QAction *action : toolbar->actions()) {
        if (!action->isSeparator())
            names << action->objectName();
    }
    const QStringList expected{"actionNew",  "actionOpen",        "actionSave",
                               "actionUndo", "actionRedo",        "actionFind",
                               "actionReplace", "actionRecordMacro", "actionStopMacro",
                               "actionPlayMacro"};
    QCOMPARE(names, expected);
}

void TestMainWindow::toolbarTooltipsShowShortcut()
{
    MainWindow window;
    auto *toolbar = window.findChild<QToolBar *>(QStringLiteral("MainToolbar"));
    QVERIFY(toolbar);
    QAction *save = findAction(&window, QStringLiteral("actionSave"));
    QVERIFY(save);
    auto *button = qobject_cast<QToolButton *>(toolbar->widgetForAction(save));
    QVERIFY(button);
    QVERIFY(button->toolTip().contains(
        QKeySequence(QKeySequence::Save).toString(QKeySequence::NativeText)));
    QVERIFY(!button->toolTip().contains(QLatin1Char('&')));
}

void TestMainWindow::recordIconTurnsRedWhileRecording()
{
    MainWindow window;
    QAction *record = findAction(&window, QStringLiteral("actionRecordMacro"));
    QAction *stop = findAction(&window, QStringLiteral("actionStopMacro"));
    QVERIFY(record);
    QVERIFY(stop);
    QVERIFY(!stop->isEnabled());

    const QColor danger = Theme::tokenColor(Theme::mode(), QStringLiteral("danger"));
    QVERIFY(!iconHasColor(record->icon(), danger));

    record->trigger();
    QVERIFY(iconHasColor(record->icon(), danger));
    QVERIFY(stop->isEnabled());

    // Red state survives a theme switch while recording.
    themeAction(&window, QStringLiteral("dark"))->trigger();
    QVERIFY(iconHasColor(record->icon(), Theme::tokenColor(Theme::Mode::Dark, QStringLiteral("danger"))));
    themeAction(&window, QStringLiteral("light"))->trigger();

    stop->trigger();
    QVERIFY(!iconHasColor(record->icon(), danger));
    QVERIFY(!stop->isEnabled());
    QDir(MacroManager::defaultDirectory()).removeRecursively();
}

void TestMainWindow::iconsRetintOnThemeSwitch()
{
    MainWindow window;
    QAction *save = findAction(&window, QStringLiteral("actionSave"));
    QVERIFY(save);
    themeAction(&window, QStringLiteral("dark"))->trigger();
    QVERIFY(iconHasColor(save->icon(), Theme::tokenColor(Theme::Mode::Dark, QStringLiteral("textSecondary"))));
    themeAction(&window, QStringLiteral("light"))->trigger();
    QVERIFY(iconHasColor(save->icon(), Theme::tokenColor(Theme::Mode::Light, QStringLiteral("textSecondary"))));
}

void TestMainWindow::tabTextHasNoAsterisk()
{
    MainWindow window;
    window.show();
    window.newDocument();
    auto *tabs = window.findChild<QTabWidget *>();
    QVERIFY(tabs);
    auto *document = qobject_cast<Document *>(tabs->currentWidget());
    QVERIFY(document);
    document->editor()->insertPlainText("x");
    QVERIFY(document->isModified());
    QVERIFY(!tabs->tabText(tabs->currentIndex()).contains(QLatin1Char('*')));
    QVERIFY(window.windowTitle().contains(QLatin1Char('*')));
}

void TestMainWindow::tabButtonShowsModified()
{
    MainWindow window;
    window.show();
    window.newDocument();
    auto *tabs = window.findChild<QTabWidget *>();
    QVERIFY(tabs);
    const int index = tabs->currentIndex();
    auto *document = qobject_cast<Document *>(tabs->currentWidget());
    auto *button = qobject_cast<TabCloseButton *>(tabs->tabBar()->tabButton(index, QTabBar::RightSide));
    QVERIFY(button);
    QVERIFY(!button->isModified());
    document->editor()->insertPlainText("x");
    QVERIFY(button->isModified());
    document->setModified(false);
    QVERIFY(!button->isModified());
}

void TestMainWindow::tabCloseButtonCloses()
{
    MainWindow window;
    window.show();
    auto *tabs = window.findChild<QTabWidget *>();
    QVERIFY(tabs);
    window.newDocument();
    window.newDocument();
    const int before = tabs->count();
    auto *button = qobject_cast<TabCloseButton *>(tabs->tabBar()->tabButton(0, QTabBar::RightSide));
    QVERIFY(button);
    button->click();
    QCOMPARE(tabs->count(), before - 1);
}

void TestMainWindow::longTabNamesElide()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    MainWindow window;
    window.resize(1000, 600);
    window.show();
    auto *tabs = window.findChild<QTabWidget *>();
    QVERIFY(tabs);
    for (int i = 0; i < 20; ++i) {
        const QString name = QString::number(i).rightJustified(2, QLatin1Char('0'))
                             + QString(78, QLatin1Char('a')) + QStringLiteral(".txt");
        const QString path = directory.filePath(name);
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("x\n");
        file.close();
        window.openFile(path);
    }
    QCOMPARE(tabs->count(), 20);
    QTabBar *bar = tabs->tabBar();
    int checked = 0;
    for (int i = 0; i < bar->count(); ++i) {
        const QRect rect = bar->tabRect(i);
        QVERIFY(rect.width() <= 240);
        auto *button = bar->tabButton(i, QTabBar::RightSide);
        QVERIFY(button);
        if (!bar->rect().intersects(rect))
            continue;
        QVERIFY2(rect.contains(button->geometry()),
                 qPrintable(QStringLiteral("tab %1 rect %2,%3 %4x%5 button %6,%7 %8x%9")
                                .arg(i).arg(rect.x()).arg(rect.y()).arg(rect.width()).arg(rect.height())
                                .arg(button->x()).arg(button->y()).arg(button->width()).arg(button->height())));
        ++checked;
    }
    QVERIFY(checked > 0);
}

void TestMainWindow::statusHidesEmptySegments()
{
    MainWindow window;
    window.show();
    window.newDocument();
    auto *selection = window.findChild<QLabel *>(QStringLiteral("statusSelection"));
    auto *branch = window.findChild<QLabel *>(QStringLiteral("statusBranch"));
    auto *lsp = window.findChild<QLabel *>(QStringLiteral("statusLsp"));
    QVERIFY(selection);
    QVERIFY(branch);
    QVERIFY(lsp);
    QVERIFY(!selection->isVisible());
    QVERIFY(!branch->isVisible());
    QVERIFY(!lsp->isVisible());

    auto *tabs = window.findChild<QTabWidget *>();
    auto *document = qobject_cast<Document *>(tabs->currentWidget());
    QVERIFY(document);
    Editor *editor = document->editor();
    editor->setPlainText(QStringLiteral("hello world"));
    QTextCursor cursor = editor->textCursor();
    cursor.setPosition(0);
    cursor.setPosition(5, QTextCursor::KeepAnchor);
    editor->setTextCursor(cursor);
    QVERIFY(selection->isVisible());
    QCOMPARE(selection->text(), MainWindow::tr("%n selected", "", 5));
}

void TestMainWindow::statusOrder()
{
    MainWindow window;
    window.show();
    window.newDocument();
    const QStringList names = {QStringLiteral("statusPosition"), QStringLiteral("statusEncoding"),
                               QStringLiteral("statusEol"), QStringLiteral("statusSyntax"),
                               QStringLiteral("statusLsp")};
    int previousX = -1;
    QStatusBar *bar = window.statusBar();
    for (const QString &name : names) {
        auto *widget = bar->findChild<QWidget *>(name);
        QVERIFY2(widget, qPrintable(name));
        if (!widget->isVisible())
            continue;
        const int x = widget->mapTo(bar, QPoint(0, 0)).x();
        QVERIFY2(x > previousX, qPrintable(name));
        previousX = x;
    }
    auto *position = bar->findChild<QWidget *>(QStringLiteral("statusPosition"));
    auto *branch = bar->findChild<QWidget *>(QStringLiteral("statusBranch"));
    QVERIFY(position->mapTo(bar, QPoint(0, 0)).x() > bar->width() / 2);
    QVERIFY(branch);
}

void TestMainWindow::encodingButtonOpensMenu()
{
    MainWindow window;
    window.show();
    window.newDocument();
    auto *encoding = window.findChild<QToolButton *>(QStringLiteral("statusEncoding"));
    auto *eol = window.findChild<QToolButton *>(QStringLiteral("statusEol"));
    QVERIFY(encoding);
    QVERIFY(eol);
    QVERIFY(encoding->menu());
    QVERIFY(eol->menu());
    QCOMPARE(encoding->popupMode(), QToolButton::InstantPopup);
    QCOMPARE(eol->popupMode(), QToolButton::InstantPopup);
    QVERIFY(!encoding->text().isEmpty());
    QVERIFY(!eol->text().isEmpty());
    // Same menus as Document > Encoding / Line Endings.
    bool foundEncoding = false;
    bool foundEol = false;
    for (QMenu *menu : window.findChildren<QMenu *>()) {
        foundEncoding |= menu == encoding->menu() && menu->title() == MainWindow::tr("&Encoding");
        foundEol |= menu == eol->menu() && menu->title() == MainWindow::tr("Line &Endings");
    }
    QVERIFY(foundEncoding);
    QVERIFY(foundEol);
}

void TestMainWindow::branchShownInRepo()
{
    const QString git = QStandardPaths::findExecutable(QStringLiteral("git"));
    if (git.isEmpty())
        QSKIP("git not available");
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    auto run = [&](const QStringList &args) {
        QProcess process;
        process.setWorkingDirectory(directory.path());
        process.start(git, args);
        return process.waitForFinished(10000) && process.exitCode() == 0;
    };
    QVERIFY(run({QStringLiteral("init"), QStringLiteral("-q"), QStringLiteral("-b"), QStringLiteral("testbranch")}));
    QVERIFY(run({QStringLiteral("-c"), QStringLiteral("user.name=t"), QStringLiteral("-c"),
                 QStringLiteral("user.email=t@t"), QStringLiteral("commit"), QStringLiteral("-q"),
                 QStringLiteral("--allow-empty"), QStringLiteral("-m"), QStringLiteral("init")}));
    const QString path = directory.filePath(QStringLiteral("a.txt"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("x\n");
    file.close();

    MainWindow window;
    window.show();
    window.openFile(path);
    auto *branch = window.findChild<QLabel *>(QStringLiteral("statusBranch"));
    QVERIFY(branch);
    QTRY_VERIFY(branch->isVisible());
    QCOMPARE(branch->text(), QStringLiteral("testbranch"));

    window.newDocument();
    QVERIFY(!branch->isVisible());

    // A file in a subdirectory of the repository shows the same branch.
    QVERIFY(QDir(directory.path()).mkpath(QStringLiteral("sub/dir")));
    const QString nested = directory.filePath(QStringLiteral("sub/dir/b.txt"));
    QFile nestedFile(nested);
    QVERIFY(nestedFile.open(QIODevice::WriteOnly));
    nestedFile.write("y\n");
    nestedFile.close();
    window.openFile(nested);
    QTRY_VERIFY(branch->isVisible());
    QCOMPARE(branch->text(), QStringLiteral("testbranch"));

    // A file outside any repository shows no branch, even when Papiro itself
    // runs from inside another repository.
    QTemporaryDir outside;
    QVERIFY(outside.isValid());
    const QString outsidePath = QDir(outside.path()).filePath(QStringLiteral("c.txt"));
    QFile outsideFile(outsidePath);
    QVERIFY(outsideFile.open(QIODevice::WriteOnly));
    outsideFile.write("z\n");
    outsideFile.close();
    const QString previous = QDir::currentPath();
    QDir::setCurrent(directory.path());
    window.openFile(outsidePath);
    QDir::setCurrent(previous);
    QVERIFY(!branch->isVisible());
}

void TestMainWindow::shortTabNameNotElided()
{
    // Qt's own tab eliding cuts text a few pixels early with style-sheet
    // padding and a tab button, so short names must never be elided by Qt:
    // MainWindow shortens long names itself (middle elision) instead.
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString shortName = QStringLiteral("TabCloseButton.cpp");
    const QString longName = QString(76, QLatin1Char('a')) + QStringLiteral(".txt");
    for (const QString &name : {shortName, longName}) {
        QFile file(directory.filePath(name));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("x\n");
    }
    MainWindow window;
    window.resize(1000, 600);
    window.show();
    window.openFile(directory.filePath(shortName));
    window.openFile(directory.filePath(longName));
    auto *tabs = window.findChild<QTabWidget *>();
    QVERIFY(tabs);
    QTabBar *bar = tabs->tabBar();
    QCOMPARE(bar->elideMode(), Qt::ElideNone);
    QFont tabFont = bar->font();
    tabFont.setPixelSize(13);
    const int shortWidth = QFontMetrics(tabFont).horizontalAdvance(shortName);
    if (shortWidth > 190) {
        // Headless platforms without real fonts (e.g. offscreen on a Windows
        // CI runner) measure text with a much wider fallback font.
        QSKIP(qPrintable(QStringLiteral("platform font measures \"%1\" at %2 px").arg(shortName).arg(shortWidth)));
    }
    QCOMPARE(bar->tabText(0), shortName);
    const QString shortened = bar->tabText(1);
    QVERIFY(shortened.contains(QChar(0x2026)));
    QVERIFY(shortened.endsWith(QStringLiteral(".txt")));
    QCOMPARE(bar->tabToolTip(1), QDir::toNativeSeparators(directory.filePath(longName)));
}

#ifdef Q_OS_LINUX
static FluentTitleBar *titleBarOf(MainWindow &window)
{
    // setMenuWidget() deletes the previous menu widget later; flush that so a
    // menu bar wrongly scheduled for deletion is really gone.
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    return qobject_cast<FluentTitleBar *>(window.menuWidget());
}

void TestMainWindow::linuxUsesCustomTitleBarByDefault()
{
    MainWindow window;
    window.resize(1000, 600);
    window.show();
    FluentTitleBar *titleBar = titleBarOf(window);
    QVERIFY(titleBar);
    auto *menuBar = titleBar->findChild<QMenuBar *>();
    QVERIFY(menuBar);
    QVERIFY(menuBar->actions().size() >= 8);
    QVERIFY(window.windowFlags() & Qt::FramelessWindowHint);
    QCOMPARE(titleBar->height(), 32);

    // The bar is painted with the chrome layer color (same as the toolbar),
    // including the menu area.
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const QImage image = titleBar->grab().toImage();
    const QColor chrome = Theme::tokenColor(Theme::mode(), QStringLiteral("chrome"));
    const QRect fileRect = menuBar->actionGeometry(menuBar->actions().first());
    const QPoint inMenuGap = menuBar->mapTo(titleBar, QPoint(fileRect.left() + 1, fileRect.top() + 1));
    for (const QPoint &point : {QPoint(2, 2), inMenuGap}) {
        const QColor pixel = image.pixelColor(point * image.devicePixelRatio());
        QVERIFY2(qAbs(pixel.red() - chrome.red()) <= 2 && qAbs(pixel.green() - chrome.green()) <= 2
                     && qAbs(pixel.blue() - chrome.blue()) <= 2,
                 qPrintable(QStringLiteral("%1,%2: %3 vs %4").arg(point.x()).arg(point.y())
                                .arg(pixel.name(), chrome.name())));
    }
}

void TestMainWindow::systemTitleBarPreference()
{
    QSettings().setValue(QStringLiteral("appearance/useSystemTitleBar"), true);
    MainWindow window;
    window.show();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    auto *menuBar = qobject_cast<QMenuBar *>(window.menuWidget());
    QVERIFY(menuBar);
    QVERIFY(menuBar->actions().size() >= 8);
    QVERIFY(!(window.windowFlags() & Qt::FramelessWindowHint));
}

void TestMainWindow::menuItemIsNotDragArea()
{
    MainWindow window;
    window.resize(1200, 600);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    FluentTitleBar *titleBar = titleBarOf(window);
    QVERIFY(titleBar);
    auto *menuBar = titleBar->findChild<QMenuBar *>();
    QVERIFY(menuBar);
    const QList<QAction *> actions = menuBar->actions();
    const QRect fileRect = menuBar->actionGeometry(actions.first());
    const QPoint onFile = menuBar->mapTo(titleBar, fileRect.center());
    QVERIFY(!titleBar->isDragArea(onFile));

    const QRect lastRect = menuBar->actionGeometry(actions.last());
    const int menuEnd = menuBar->mapTo(titleBar, lastRect.topRight()).x();
    auto *title = titleBar->findChild<QLabel *>(QStringLiteral("TitleLabel"));
    QVERIFY(title);
    const int titleStart = title->mapTo(titleBar, QPoint(0, 0)).x();
    const int textLeft = titleStart + (title->width() - title->fontMetrics().horizontalAdvance(title->text())) / 2;
    QVERIFY2(textLeft - menuEnd > 8, qPrintable(QStringLiteral("%1 %2").arg(menuEnd).arg(textLeft)));
    QVERIFY(titleBar->isDragArea(QPoint((menuEnd + textLeft) / 2, titleBar->height() / 2)));

    auto *close = titleBar->findChild<QToolButton *>(QStringLiteral("CloseButton"));
    QVERIFY(close);
    QVERIFY(!titleBar->isDragArea(close->mapTo(titleBar, close->rect().center())));
}

void TestMainWindow::resizerInactiveWhenMaximized()
{
    QWidget window;
    window.setWindowFlag(Qt::FramelessWindowHint);
    window.resize(400, 300);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    FramelessResizer resizer(&window);
    QCOMPARE(resizer.edgesAt(QPoint(1, 1)), Qt::Edges(Qt::TopEdge | Qt::LeftEdge));
    QCOMPARE(resizer.edgesAt(QPoint(398, 150)), Qt::Edges(Qt::RightEdge));
    QCOMPARE(resizer.edgesAt(QPoint(200, 150)), Qt::Edges());
    window.showMaximized();
    QTRY_VERIFY(window.isMaximized());
    QCOMPARE(resizer.edgesAt(QPoint(1, 1)), Qt::Edges());
}

void TestMainWindow::titleBarFollowsWindowTitle()
{
    MainWindow window;
    window.show();
    FluentTitleBar *titleBar = titleBarOf(window);
    QVERIFY(titleBar);
    auto *title = titleBar->findChild<QLabel *>(QStringLiteral("TitleLabel"));
    QVERIFY(title);
    window.newDocument();
    auto *tabs = window.findChild<QTabWidget *>();
    auto *document = qobject_cast<Document *>(tabs->currentWidget());
    QVERIFY(title->toolTip().contains(document->displayName()));
    QVERIFY(!title->toolTip().contains(QStringLiteral("[*]")));
    document->editor()->insertPlainText(QStringLiteral("x"));
    QVERIFY(title->toolTip().contains(QLatin1Char('*')));
}
#endif

void TestMainWindow::branchUnbornDetachedAndRefresh()
{
    const QString git = QStandardPaths::findExecutable(QStringLiteral("git"));
    if (git.isEmpty())
        QSKIP("git not available");
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    auto run = [&](const QStringList &args) {
        QProcess process;
        process.setWorkingDirectory(directory.path());
        process.start(git, QStringList{QStringLiteral("-c"), QStringLiteral("user.name=t"),
                                       QStringLiteral("-c"), QStringLiteral("user.email=t@t")} + args);
        return process.waitForFinished(10000) && process.exitCode() == 0;
    };
    // Unborn branch: no commits yet.
    QVERIFY(run({QStringLiteral("init"), QStringLiteral("-q"), QStringLiteral("-b"), QStringLiteral("fresh")}));
    const QString path = directory.filePath(QStringLiteral("a.txt"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("x\n");
    file.close();

    MainWindow window;
    window.show();
    window.openFile(path);
    auto *branch = window.findChild<QLabel *>(QStringLiteral("statusBranch"));
    QVERIFY(branch);
    QTRY_COMPARE(branch->text(), QStringLiteral("fresh"));
    QVERIFY(branch->isVisible());

    // Branch switched outside Papiro: picked up when the window is activated again.
    QVERIFY(run({QStringLiteral("commit"), QStringLiteral("-q"), QStringLiteral("--allow-empty"),
                 QStringLiteral("-m"), QStringLiteral("one")}));
    QVERIFY(run({QStringLiteral("checkout"), QStringLiteral("-q"), QStringLiteral("-b"), QStringLiteral("other")}));
    QEvent activation(QEvent::ActivationChange);
    QApplication::sendEvent(&window, &activation);
    QTRY_COMPARE(branch->text(), QStringLiteral("other"));

    // Detached HEAD shows the short commit, never a parse fragment like "(HEAD".
    QVERIFY(run({QStringLiteral("checkout"), QStringLiteral("-q"), QStringLiteral("--detach")}));
    QProcess revParse;
    revParse.setWorkingDirectory(directory.path());
    revParse.start(git, {QStringLiteral("rev-parse"), QStringLiteral("--short"), QStringLiteral("HEAD")});
    QVERIFY(revParse.waitForFinished(10000));
    const QString shortHash = QString::fromUtf8(revParse.readAllStandardOutput()).trimmed();
    QApplication::sendEvent(&window, &activation);
    QTRY_VERIFY(branch->text().contains(shortHash));
    QVERIFY(!branch->text().contains(QStringLiteral("(HEAD")));
}

void TestMainWindow::statusButtonsFitStatusBar()
{
    MainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.newDocument();
    QStatusBar *bar = window.statusBar();
    auto *position = bar->findChild<QWidget *>(QStringLiteral("statusPosition"));
    QVERIFY(position);
    for (const QString &name : {QStringLiteral("statusEncoding"), QStringLiteral("statusEol")}) {
        auto *button = bar->findChild<QToolButton *>(name);
        QVERIFY(button);
        const QRect inBar(button->mapTo(bar, QPoint(0, 0)), button->size());
        QVERIFY2(inBar.top() >= 0 && inBar.bottom() < bar->height(),
                 qPrintable(QStringLiteral("%1 %2..%3 in %4").arg(name).arg(inBar.top()).arg(inBar.bottom()).arg(bar->height())));
        // Text baselines line up with the position label.
        const int buttonCenter = inBar.center().y();
        const int labelCenter = position->mapTo(bar, position->rect().center()).y();
        QVERIFY2(qAbs(buttonCenter - labelCenter) <= 1,
                 qPrintable(QStringLiteral("%1 center %2 vs %3").arg(name).arg(buttonCenter).arg(labelCenter)));
    }
}

#ifdef Q_OS_LINUX
namespace {
class MoveCountingTitleBar : public FluentTitleBar {
public:
    using FluentTitleBar::FluentTitleBar;
    int moves = 0;
protected:
    bool startWindowMove() override { ++moves; return true; }
};
} // namespace

void TestMainWindow::titleBarMovesOnlyAfterDrag()
{
    QWidget window;
    window.resize(600, 200);
    auto *titleBar = new MoveCountingTitleBar(&window);
    titleBar->setGeometry(0, 0, 600, 32);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const QPoint start(300, 16);
    QVERIFY(titleBar->isDragArea(start));

    // A click (or the presses of a double-click) must not hand the pointer to
    // the compositor, or the double-click never arrives.
    QTest::mousePress(titleBar, Qt::LeftButton, {}, start);
    QCOMPARE(titleBar->moves, 0);
    QTest::mouseRelease(titleBar, Qt::LeftButton, {}, start);
    QSignalSpy maximize(titleBar, &FluentTitleBar::maximizeRequested);
    QTest::mouseDClick(titleBar, Qt::LeftButton, {}, start);
    QCOMPARE(maximize.count(), 1);
    QCOMPARE(titleBar->moves, 0);

    // Dragging past the start distance starts the system move once.
    QTest::mousePress(titleBar, Qt::LeftButton, {}, start);
    QMouseEvent move(QEvent::MouseMove, QPointF(start + QPoint(QApplication::startDragDistance() + 2, 0)),
                     titleBar->mapToGlobal(QPointF(start + QPoint(QApplication::startDragDistance() + 2, 0))),
                     Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(titleBar, &move);
    QCOMPARE(titleBar->moves, 1);
    QApplication::sendEvent(titleBar, &move);
    QCOMPARE(titleBar->moves, 1);
}
#endif

#ifdef Q_OS_LINUX
void TestMainWindow::titleBarMenusAreOpaque()
{
    // Menus are children of the menu bar, which lives inside the title bar;
    // title-bar styling must not make their popups transparent.
    for (Theme::Mode mode : {Theme::Mode::Light, Theme::Mode::Dark}) {
        Theme::setMode(mode);
        MainWindow window;
        QCOMPARE(Theme::mode(), mode);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        FluentTitleBar *titleBar = titleBarOf(window);
        QVERIFY(titleBar);
        auto *menuBar = titleBar->findChild<QMenuBar *>();
        QVERIFY(menuBar);
        QMenu *menu = menuBar->actions().first()->menu();
        QVERIFY(menu);
        const QColor expected = Theme::tokenColor(mode, mode == Theme::Mode::Dark ? QStringLiteral("chrome")
                                                                                   : QStringLiteral("editor"));
        // Ask the style what it paints: grab the popup onto a magenta canvas.
        menu->popup(window.mapToGlobal(QPoint(10, 40)));
        QVERIFY(QTest::qWaitForWindowExposed(menu));
        QImage canvas(menu->size(), QImage::Format_ARGB32);
        canvas.fill(Qt::magenta);
        {
            QPainter painter(&canvas);
            menu->render(&painter, QPoint(), QRegion(), QWidget::DrawChildren | QWidget::DrawWindowBackground);
        }
        const QColor pixel = canvas.pixelColor(menu->width() / 2, menu->height() - 12);
        menu->hide();
        QVERIFY2(qAbs(pixel.red() - expected.red()) <= 2 && qAbs(pixel.green() - expected.green()) <= 2
                     && qAbs(pixel.blue() - expected.blue()) <= 2,
                 qPrintable(QStringLiteral("%1 menu background %2, expected %3")
                                .arg(Theme::key(mode), pixel.name(), expected.name())));
    }
}
#endif

void TestMainWindow::helpMenuHasOnlyAboutPapiro()
{
    MainWindow window;
    QMenu *help = nullptr;
    for (QMenu *menu : window.findChildren<QMenu *>()) {
        if (menu->title() == MainWindow::tr("&Help"))
            help = menu;
    }
    QVERIFY(help);
    bool aboutPapiro = false;
    for (QAction *action : help->actions()) {
        QVERIFY2(!action->text().contains(QStringLiteral("Qt")), qPrintable(action->text()));
        aboutPapiro |= action->text() == MainWindow::tr("&About Papiro");
    }
    QVERIFY(aboutPapiro);
}

void TestMainWindow::keyboardShortcutsDialogOpens()
{
    for (Theme::Mode mode : {Theme::Mode::Light, Theme::Mode::Dark}) {
        Theme::setMode(mode);
        MainWindow window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        bool shown = false;
        QTimer::singleShot(0, &window, [&] {
            for (QWidget *widget : QApplication::topLevelWidgets()) {
                if (auto *dialog = qobject_cast<QDialog *>(widget); dialog && dialog->isVisible()) {
                    shown = true;
                    dialog->reject();
                }
            }
        });
        QVERIFY(QMetaObject::invokeMethod(&window, "showKeyboardShortcuts", Qt::DirectConnection));
        QVERIFY(shown);
    }
}

QTEST_MAIN(TestMainWindow)

#include "test_mainwindow.moc"
