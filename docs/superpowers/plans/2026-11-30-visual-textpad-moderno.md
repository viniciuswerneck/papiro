# Visual "TextPad moderno" Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Give Papiro a compact, consistent VS Code/Sublime-style look (option C, "TextPad moderno") in dark and light themes, without new editor features.

**Architecture:** Make `fluent.json` tokens the single source of colors (substituted into `fluent.qss` and read by `Theme::colors()`/`Theme::palette()`). Add an embedded, theme-tinted SVG icon set. Then restyle toolbar, tabs, editor, status bar and docks on top of the tokens. Finally, on Linux only, switch to a frameless window whose `FluentTitleBar` holds icon, menu, title and window controls in one row.

**Tech Stack:** C++17, Qt 6.8 (Widgets, Svg, Test), CMake, Qt Linguist.

**Spec:** `docs/superpowers/specs/2026-11-30-visual-textpad-moderno-design.md`

## Global Constraints

- Windows title-bar path stays untouched: Mica, `nativeEvent`, `WM_NCHITTEST`, its layout and 40 px height. Any shared `FluentTitleBar` change goes behind `#ifndef Q_OS_WIN` / `#ifdef Q_OS_LINUX`.
- No new editor functionality: no syntax override, no indentation setting, no minimap, no activity bar.
- Both themes (dark and light) follow the same rules; nothing may look right in one and broken in the other.
- Target sizes: title+menu row ≈ 32 px (Linux), toolbar ≈ 32 px with 16 px icons in ≈ 28 px buttons, tab bar ≈ 34 px with 12–14 px horizontal padding, status bar ≈ 24 px with 8–10 px per-item padding.
- Dark layer colors follow the mockup: chrome `#181818`, editor `#1e1e1e`, divider `#2b2b2b`, accent `#3794ff`.
- Icons: Lucide (ISC), SVGs under `resources/icons/ui/`, license at `resources/icons/ui/LICENSE`.
- Every new user-visible string uses `tr()` and gets PT/EN/ES translations.
- All existing `ctest` suites keep passing (offscreen).
- Build: `export PATH="$HOME/.local/bin:$HOME/Qt/6.8.3/gcc_64/bin:$PATH" CMAKE_PREFIX_PATH="$HOME/Qt/6.8.3/gcc_64:$HOME/.local/gl"`, configure with the README's cmake line into `build/`, run tests with `ctest --test-dir build --output-on-failure`.

## Review Focus

1. **Theme switch at runtime:** switching Light↔Dark via View → Theme must re-tint every toolbar/menu icon and recolor gutter, tabs and status bar without restart (Task 2, Task 5 tests).
2. **HiDPI (scale 1.25/1.5/2):** tinted icons must render at device pixel ratio, not blurry upscaled 16 px bitmaps (Task 2 test).
3. **Many/long tab names:** 20+ tabs and 80-char file names must elide and scroll, never push the ✕ off the tab (Task 4 test).
4. **Maximized window on Linux:** no resize cursor or resize grab at the screen edge while maximized; double-click on the title bar restores (Task 8 test).
5. **Dragging from the menu row:** pressing on a menu title opens the menu and never starts a window move; pressing on empty space in the row moves the window (Task 8 test).

---

### Task 1: Tokens drive the stylesheet and editor colors

**Files:**
- Modify: `resources/themes/fluent.json`, `resources/themes/fluent.qss`, `src/ui/Theme.h`, `src/ui/Theme.cpp`
- Create: `tests/test_theme.cpp`
- Modify: `CMakeLists.txt` (new `test_theme` target: `tests/test_theme.cpp src/ui/Theme.cpp`, links `papiro_core Qt6::Widgets Qt6::Svg Qt6::Test`, offscreen env; also add `Svg` to `find_package` and `Qt6::Svg` to `Papiro` and `test_editor`/`test_diffdialog`/`test_mainwindow` link lines, since `Theme.cpp` will use it from Task 2)

**Interfaces:**
- Produces:
  - `QColor Theme::tokenColor(Mode mode, const QString &name)` — reads `<mode>.color.<name>` from `fluent.json`; returns invalid `QColor` if missing.
  - `QString Theme::resolveTokens(const QString &qss, Mode mode)` — replaces every `@name` (regex `@([A-Za-z][A-Za-z0-9]*)`) with `tokenColor(mode, name).name(QColor::HexRgb)`; leaves unknown `@name` untouched.
  - New color tokens in both modes: `chrome`, `editor`, `divider`, `textPrimary`, `textSecondary`, `textDisabled`, `accent`, `hover`, `pressed`, `gutterText`, `gutterTextActive`, `danger`. Dark values: chrome `#181818`, editor `#1E1E1E`, divider `#2B2B2B`, accent `#3794FF`, textPrimary `#CCCCCC`, textSecondary `#9D9D9D`; light values builder's choice (chrome ≈ `#F3F3F3`, editor `#FFFFFF`, accent `#0078D4`).

- [ ] **Step 1: Write failing tests** in `tests/test_theme.cpp`:
  - `tokenColorReadsMode`: `QCOMPARE(Theme::tokenColor(Theme::Mode::Dark, "chrome"), QColor("#181818"))`, `QCOMPARE(Theme::tokenColor(Theme::Mode::Dark, "accent"), QColor("#3794FF"))`, `QVERIFY(!Theme::tokenColor(Theme::Mode::Dark, "nope").isValid())`.
  - `resolveTokensReplaces`: `Theme::resolveTokens("a{color:@accent;background:@chrome}", Dark)` equals `"a{color:#3794ff;background:#181818}"`; `"@nope"` stays `"@nope"`.
  - `qssHasNoUnresolvedTokens`: for both modes, `Theme::fluentQSS(mode)` does not match `QRegularExpression("@[A-Za-z]")`.
  - `editorColorsFollowTokens`: `Theme::colors(Dark).gutterBackground == Theme::tokenColor(Dark,"editor")` and same for Light; `Theme::palette(Dark).color(QPalette::Base) == tokenColor(Dark,"editor")`.
- [ ] **Step 2: Run** `ctest --test-dir build -R theme --output-on-failure` → FAIL (symbols missing).
- [ ] **Step 3: Implement** `tokenColor` and `resolveTokens` in `Theme.cpp`; call `resolveTokens` inside `fluentQSS` after the dark-prefix resolution; make `colors()` and `palette()` read the layer colors (editor/gutter/window/base/text/highlight) from tokens, keeping syntax colors as they are.
- [ ] **Step 4: Convert `fluent.qss`** so every hard-coded layer/text/accent color becomes an `@token`. Light base rules and `[theme="dark"]` overrides can then collapse into one rule set where they only differed by color (keep the dark-prefix mechanism working for anything left).
- [ ] **Step 5: Run** full `ctest --test-dir build --output-on-failure` → all PASS.
- [ ] **Step 6: Commit** `refactor(theme): drive stylesheet and editor colors from fluent tokens`.

### Task 2: Embedded theme-tinted icon set

**Files:**
- Create: `resources/icons/ui/*.svg`, `resources/icons/ui/LICENSE`
- Modify: `CMakeLists.txt` (`qt_add_resources(Papiro "ui_icons" PREFIX "/icons/ui" BASE "resources/icons/ui" FILES ...)`; same resource added to `test_theme`), `src/ui/Theme.h`, `src/ui/Theme.cpp`, `tests/test_theme.cpp`

**Interfaces:**
- Consumes: `Theme::tokenColor`.
- Produces: `QIcon Theme::icon(const QString &name)` — loads `:/icons/ui/<name>.svg`, replaces `currentColor` with `textSecondary` (Normal/Off), `textPrimary` (Active), `textDisabled` (Disabled) of the current mode, renders via `QSvgRenderer` into pixmaps at sizes 16 and 20 × each screen's device pixel ratio (use a `QIconEngine` subclass, or add pixmaps for DPR 1, 1.5, 2); returns null `QIcon` if the file is missing. `QIcon Theme::icon(const QString &name, const QColor &color)` overload for fixed-color states (macro recording red).
- Icon names (Lucide file names, keep as-is): `file-plus`, `folder-open`, `save`, `undo-2`, `redo-2`, `search`, `replace`, `circle` (record), `square` (stop), `play`, `x`, `git-branch`, `scissors`, `copy`, `clipboard-paste`.

- [ ] **Step 1: Get the SVGs.** Download from the `lucide-static` npm package (pinned version, e.g. `npm pack lucide-static@0.460.0` into a scratch dir), copy only the listed files plus its `LICENSE`. **Ask the user before downloading** (state package name, version and size).
- [ ] **Step 2: Write failing tests** in `tests/test_theme.cpp`:
  - `iconLoads`: `QVERIFY(!Theme::icon("save").isNull())`; `QVERIFY(Theme::icon("does-not-exist").isNull())`.
  - `iconTintFollowsTheme`: set Dark, take `Theme::icon("square").pixmap(16).toImage()`, find any pixel with alpha > 200 and assert its RGB is within 8 of `tokenColor(Dark,"textSecondary")`; repeat for Light.
  - `iconHiDpi`: `Theme::icon("save").pixmap(QSize(16,16), 2.0).deviceIndependentSize()` == 16×16 and `pixmap.width() == 32`.
- [ ] **Step 3: Run** `ctest --test-dir build -R theme` → FAIL.
- [ ] **Step 4: Implement** `Theme::icon` as specified.
- [ ] **Step 5: Run** `ctest --test-dir build -R theme` → PASS.
- [ ] **Step 6: Commit** `feat(theme): embedded Lucide icon set tinted by theme tokens`.

### Task 3: Compact icon-only toolbar

**Files:**
- Modify: `src/app/MainWindow.cpp` (`createActions` ~238–480, toolbar block ~768–785, `applyFluentStyle` ~3412), `src/app/MainWindow.h`, `resources/themes/fluent.qss` (`QToolBar`, `QToolButton`), `tests/test_mainwindow.cpp`

**Interfaces:**
- Consumes: `Theme::icon(name)`, `Theme::icon(name, color)`, token `danger`.
- Produces: `void MainWindow::refreshIcons()` — (re)assigns every action icon from `Theme::icon`; called at startup and after every theme change. Toolbar actions get `objectName`s: `actionNew`, `actionOpen`, `actionSave`, `actionUndo`, `actionRedo`, `actionFind`, `actionReplace`, `actionRecordMacro`, `actionStopMacro`, `actionPlayMacro`.

- [ ] **Step 1: Write failing tests** in `tests/test_mainwindow.cpp`:
  - `toolbarIsIconOnly`: toolbar `MainToolbar` has `toolButtonStyle() == Qt::ToolButtonIconOnly`, `iconSize() == QSize(16,16)`, and its non-separator actions' objectNames are exactly the 10 above in that order.
  - `toolbarTooltipsShowShortcut`: `actionSave` button tooltip contains `QKeySequence(QKeySequence::Save).toString(QKeySequence::NativeText)`.
  - `recordIconTurnsRedWhileRecording`: trigger `actionRecordMacro`; its icon pixmap has an opaque pixel within 8 of `tokenColor(mode,"danger")`; trigger `actionStopMacro`; icon no longer red; `actionStopMacro` disabled when not recording.
  - `iconsRetintOnThemeSwitch`: trigger the dark theme action; `actionSave` icon's opaque pixel matches dark `textSecondary`.
- [ ] **Step 2: Run** `ctest --test-dir build -R mainwindow` → FAIL.
- [ ] **Step 3: Implement**: drop `themedIcon`/`QIcon::fromTheme`/`standardIcon` for these actions; add the Replace action to the toolbar; tooltips `"%1 (%2)"` with stripped `&` text and native shortcut; `Qt::ToolButtonIconOnly`, 16 px icons; QSS: flat buttons ≈ 28 px, hover/pressed from `@hover`/`@pressed`, thin separators `@divider`, toolbar background `@chrome`, bottom border `@divider`.
- [ ] **Step 4: Run** `ctest --test-dir build --output-on-failure` → PASS.
- [ ] **Step 5: Commit** `feat(ui): compact icon-only toolbar with macro state icons`.

### Task 4: VS Code-style tabs with modified dot

**Files:**
- Create: `src/ui/TabCloseButton.h`, `src/ui/TabCloseButton.cpp` (add to `PAPIRO_APP_SOURCES`)
- Modify: `src/app/MainWindow.cpp` (`refreshTabTitle` ~973, `addDocument`, tab setup ~128, `applyFluentStyle`), `resources/themes/fluent.qss` (`QTabWidget::pane`, `QTabBar*`), `tests/test_mainwindow.cpp`

**Interfaces:**
- Consumes: `Theme::icon("x")`.
- Produces: `class TabCloseButton : public QAbstractButton` with `void setModified(bool)`, `bool isModified() const`; paints ● (8 px circle, `textSecondary`) when modified and not hovered, otherwise the `x` icon; visible when its tab is current, hovered or modified. `MainWindow` installs it with `tabBar()->setTabButton(i, QTabBar::RightSide, btn)` and connects `clicked` to the existing close-tab slot for that document.

- [ ] **Step 1: Write failing tests**:
  - `tabTextHasNoAsterisk`: new document, type a char; `tabText(0)` has no `*`; window title still ends with/contains `*` as today.
  - `tabButtonShowsModified`: the `TabCloseButton` for tab 0 reports `isModified()` after typing, false after save/mark-clean.
  - `tabCloseButtonCloses`: clicking it on an unmodified doc closes the tab.
  - `longTabNamesElide` (Review Focus 3): open 20 docs with an 80-char display name; for every visible tab, `tabBar()->tabRect(i)` contains the button's geometry, and `tabRect(i).width() <= 240`.
- [ ] **Step 2: Run** → FAIL.
- [ ] **Step 3: Implement** the button and wiring; `refreshTabTitle` stops adding ` *` and calls `setModified`; QSS: no pane border, tab height ≈ 34 px, padding 12–14 px, `max-width` ≈ 240 px, inactive tabs `@chrome` + `@textSecondary` + right border `@divider`, selected tab `@editor` + `@textPrimary` + `border-top: 2px solid @accent`, no rounded corners; remove the old `QTabBar::close-button` image rule.
- [ ] **Step 4: Run** full ctest → PASS.
- [ ] **Step 5: Commit** `feat(ui): VS Code-style tabs with modified indicator`.

### Task 5: Frameless editor and matching gutter

**Files:**
- Modify: `resources/themes/fluent.qss` (`QPlainTextEdit` rules ~490–530, dark overrides ~958), `src/editor/Editor.cpp` (gutter paint), `tests/test_editor.cpp`

**Interfaces:**
- Consumes: `Theme::colors()` (gutterBackground == editor token from Task 1), new `Colors::gutterTextActive` field (from token `gutterTextActive`; add to `Theme::Colors`).

- [ ] **Step 1: Write failing tests** in `tests/test_editor.cpp`:
  - `editorHasNoFrameStyle`: with `Theme::apply(Dark)`, an `Editor` shown offscreen has `frameWidth() == 0` and the `contentsMargins()` are all 0.
  - `currentLineNumberUsesActiveColor`: grab the gutter area pixmap for a 3-line doc with cursor on line 2; line-2 digits contain a pixel near `gutterTextActive`, line-1 digits don't.
- [ ] **Step 2: Run** `ctest --test-dir build -R editor` → FAIL.
- [ ] **Step 3: Implement**: scope the bordered `QPlainTextEdit` rules to dialogs (e.g. `QDialog QPlainTextEdit`) and give the editor `border: none; background: @editor`; gutter paints current line number with `gutterTextActive`.
- [ ] **Step 4: Run** full ctest → PASS.
- [ ] **Step 5: Commit** `feat(ui): borderless editor with matching gutter`.

### Task 6: Status bar

**Files:**
- Modify: `src/app/MainWindow.cpp` (`createStatusBar` ~785–808, `updateStatus` ~1179), `src/app/MainWindow.h`, `resources/themes/fluent.qss` (`QStatusBar`), `tests/test_mainwindow.cpp`

**Interfaces:**
- Consumes: `m_encodingMenu`, `m_eolMenu` (existing), `GitRepo(path).isValid()` / `currentBranch().name`, `Theme::icon("git-branch")`.
- Produces: members `QLabel *m_branchLabel`, `QToolButton *m_encodingButton`, `QToolButton *m_eolButton` (replacing `m_encodingLabel`/`m_eolLabel`); `void MainWindow::updateBranch()` — computes the branch only when the current document or its path changes, caching by directory in `QHash<QString, QString> m_branchCache`; never called from `updateStatus`.

- [ ] **Step 1: Write failing tests**:
  - `statusHidesEmptySegments`: new untitled doc → `m_selectionLabel`, `m_branchLabel`, `m_lspStatusLabel` are hidden (`!isVisible()`); select 5 chars → selection label visible with text `tr("%n selected", "", 5)`.
  - `statusOrder`: permanent widgets left-to-right are position, encoding button, EOL button, syntax label, LSP label.
  - `encodingButtonOpensMenu`: `m_encodingButton->menu() == m_encodingMenu`, `popupMode() == QToolButton::InstantPopup`; same for EOL.
  - `branchShownInRepo`: open a file inside a temp dir where `git init -b testbranch` was run (skip test if `git` missing) → branch label visible with text `testbranch`.
- [ ] **Step 2: Run** → FAIL.
- [ ] **Step 3: Implement**: left = branch (icon + name), selection; right = `Ln %1, Col %2`, encoding button, EOL button, syntax label (`@accent` color via objectName `syntaxLabel`), LSP label; hide empty ones; flat buttons; QSS: height ≈ 24 px, background `@chrome`, top border `@divider`, `QStatusBar::item { border: none }`, items padded 8–10 px. Selection text becomes `%n selected` (translatable plural).
- [ ] **Step 4: Run** full ctest → PASS.
- [ ] **Step 5: Commit** `feat(ui): compact status bar with branch and clickable encoding/EOL`.

### Task 7: Dock panels and inputs

**Files:**
- Modify: `resources/themes/fluent.qss` (`QDockWidget`, `QDockWidget::title`, `QTreeView`, `QListView`, `QLineEdit`, `QComboBox` inside docks), `src/ui/FileExplorerWidget.cpp`, `src/ui/ClipLibraryWidget.cpp` (only to set `setFrameShape(QFrame::NoFrame)` on views and object names if QSS needs them)

- [ ] **Step 1: Implement**: dock title uppercase small (11–12 px, `@textSecondary`, background `@chrome`, no double border); views without frame, background `@chrome`; dock search/filter inputs ≈ 28 px using `@editor`/`@divider`/`@accent` focus.
- [ ] **Step 2: Verify visually**: run the app with File Explorer and Clip Library open, dark and light; capture screenshots (`xvfb-run` + `xwd`, or the user's screenshot) and compare with the mockup. No nested boxes, headers consistent.
- [ ] **Step 3: Run** full ctest → PASS.
- [ ] **Step 4: Commit** `feat(ui): restyle dock panels and inputs`.

### Task 8: Linux one-row title bar (frameless) + system title bar preference

**Files:**
- Modify: `src/ui/FluentTitleBar.h/.cpp`, `src/app/MainWindow.cpp` (`setupFluentTitleBar` ~3442, settings load/save), `src/app/MainWindow.h`, `src/ui/PreferencesDialog.h/.cpp` (Appearance page), `resources/themes/fluent.qss` (`FluentTitleBar` rules), `tests/test_mainwindow.cpp`
- Create: `src/ui/FramelessResizer.h/.cpp` (add to `PAPIRO_APP_SOURCES`) — event filter on the main window

**Interfaces:**
- Consumes: `Theme::icon("x")` etc. for window buttons (or existing glyphs), tokens `chrome`, `hover`, `danger`.
- Produces:
  - `Preferences::useSystemTitleBar` (bool, default `false`), persisted as QSettings key `appearance/useSystemTitleBar`, applied at next start (Preferences shows hint text `tr("Takes effect after restarting Papiro.")`).
  - `FluentTitleBar` Linux layout: icon · menu bar · stretch · centered elided title (`@textSecondary`) · stretch · minimize/maximize/close; `setFixedHeight(32)` under `#ifndef Q_OS_WIN`; window title label dims when `!window()->isActiveWindow()`.
  - `bool FluentTitleBar::isDragArea(const QPoint &pos) const` — true unless `pos` is over the menu bar's active item area (`menuBar->actionAt(mapped) != nullptr`) or a window button.
  - `class FramelessResizer : public QObject` — `explicit FramelessResizer(QWidget *window, int margin = 6)`; on mouse press within `margin` of an edge/corner calls `window->windowHandle()->startSystemResize(edges)`; sets resize cursors on hover; does nothing while `window->isMaximized()` or `isFullScreen()`.
- Linux behavior: when `!useSystemTitleBar`, `MainWindow` sets `Qt::FramelessWindowHint`, `setMenuWidget(m_fluentTitleBar)` with the menu bar inside, installs `FramelessResizer`; title-bar press on drag area → `windowHandle()->startSystemMove()`; double-click on drag area toggles maximize. When `useSystemTitleBar`, keep today's behavior (native frame, menu bar row).

- [ ] **Step 1: Write failing tests** (`#ifdef Q_OS_LINUX` guarded):
  - `linuxUsesCustomTitleBarByDefault`: `window.menuWidget()` is a `FluentTitleBar`, contains the `QMenuBar`, `window.windowFlags() & Qt::FramelessWindowHint`, title bar height 32.
  - `systemTitleBarPreference`: set `appearance/useSystemTitleBar=true`, construct window → `menuWidget()` is the `QMenuBar`, no frameless flag.
  - `menuItemIsNotDragArea` (Review Focus 5): `isDragArea(center of the "File" item rect)` false; `isDragArea(point in the stretch between menu and title)` true.
  - `resizerInactiveWhenMaximized` (Review Focus 4): `FramelessResizer::edgesAt(QPoint(1,1))` (make it a public helper returning `Qt::Edges`) returns `Top|Left` normally and empty after `showMaximized()`.
  - `preferencesDialogRoundTrip` extended: `useSystemTitleBar` survives the round trip.
- [ ] **Step 2: Run** → FAIL.
- [ ] **Step 3: Implement** as specified (QSS: close button hover background `@danger` with white glyph, minimize/maximize hover `@hover`, title bar background `@chrome`); Windows code paths unchanged (diff of `#ifdef Q_OS_WIN` blocks must be empty).
- [ ] **Step 4: Run** full ctest → PASS.
- [ ] **Step 5: Manual check on GNOME Wayland (ask the user to run it):** drag by title area, resize from 4 edges and 4 corners, double-click maximize/restore, snap to left/right, minimize, Alt+Tab shows Papiro with icon, menus open on click, toggling the preference + restart brings back the native frame.
- [ ] **Step 6: Commit** `feat(ui): one-row frameless title bar on Linux with system title bar option`.

### Task 9: Translations, docs and final verification

**Files:**
- Modify: `translations/papiro_pt.ts`, `papiro_en.ts`, `papiro_es.ts`, `README.md`/`README.pt.md`/`README.es.md` (Themes section: icon set, title bar option), `CHANGELOG.md`

- [ ] **Step 1:** Run `lupdate -no-obsolete src -ts translations/papiro_pt.ts translations/papiro_en.ts translations/papiro_es.ts`; fill every new/changed `<translation>` (status `%n selected` plurals, tooltip strings, preference label and hint).
- [ ] **Step 2:** Update READMEs (all three languages) and CHANGELOG ("Unreleased": new look, Lucide icons with credit, Linux title bar + option).
- [ ] **Step 3:** Full build + `ctest --test-dir build --output-on-failure` → all PASS.
- [ ] **Step 4:** Before/after screenshots dark and light: 1 file, 5 files with one modified, one dock open. Show them to the user next to the mockup.
- [ ] **Step 5: Commit** `docs: translations, README and changelog for visual refresh`.
