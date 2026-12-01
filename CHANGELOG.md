# Changelog

## [0.5.1] - 2026-12-01
### Fixed
- Help → Keyboard Shortcuts crashed the application
- Windows release build: the Qt Installer Framework step never ran, so no Windows installer or portable ZIP was published since 0.4.2

### Removed
- "About Qt" from the Help menu (About Papiro still shows the Qt version)

## [0.5.0] - 2026-12-01
### Changed
- New compact "modern TextPad" look in both themes, with all layer colors driven by the `fluent.json` tokens
- Icon-only toolbar (16 px icons, tooltips with shortcuts); the macro record icon turns red while recording
- VS Code-style tabs: flat, accent line on the active tab, ● instead of `*` for unsaved changes, long names shortened in the middle (full path in the tooltip)
- Borderless editor with a gutter on the same layer; the current line number is highlighted
- Status bar: Git branch, selection count, `Ln, Col`, clickable encoding and line-ending menus, syntax and LSP state; empty items are hidden
- Dock panels: small uppercase headers, frameless views, compact filter inputs

### Added
- Linux: one-row frameless title bar (icon, menu, title, window buttons), resizable from every edge and corner; Preferences → Appearance → "Use the system title bar" restores the native frame after a restart
- Icons from [Lucide](https://lucide.dev) (ISC license), embedded and tinted by the theme; license installed as `share/doc/papiro/LICENSE.lucide`

### Fixed
- Git branch/status for files in a subdirectory of a repository came from the repository Papiro was started in
- Tab names were elided too early (e.g. "TabCloseButton....") even with room to spare

## [0.4.2] - 2026-11-09
### Fixed
- Dark theme: the tab close button (X) was invisible because the SVG `currentColor` rendered as black; the dark theme now uses a white icon variant
- App icon mismatch between the Ubuntu app grid and the dock/taskbar: all PNG sizes and the Windows `.ico` were regenerated from the current SVG
- The window/dock now uses the same embedded icon artwork as the launcher entry

## [0.4.1] - 2026-10-25
### Added
- Tab close buttons (X) with custom icon
- Full keyboard shortcuts dialog translations (PT/ES/EN)
- App icons installed to hicolor theme (16-256px + SVG)

### Fixed
- Linux packaging: icon installation to `/usr/share/icons/hicolor/`

## [0.4.0] - 2026-10-24
### Added
- Fluent Design interface: design tokens (`resources/themes/fluent.json`) plus stylesheet (`fluent.qss`)
- Custom Fluent title bar with Mica integration on Windows
- Language selector in Preferences → Appearance (System default / English / Português / Español)
- "System default" entry in View → Language so the app can follow the OS locale again

### Fixed
- Menu bar items were clipped on Linux when the stylesheet forced a fixed menu bar height
- Dark theme overrides never applied (the `theme` property was set on QApplication, not on a widget)
- Combo box popups opened showing a single item plus scroll arrows
- Low-contrast selected item text in dark theme combo popups

## [0.3.0] - 2026-10-24
### Added
- Advanced print preview with configurable headers/footers
- Java/JDK integration: detection, compile and run helpers
- Real virtual-space cursor with join/split lines
- Full TextPad feature parity pass (sort lines shortcut, error links, tab drag-and-drop, split view sync)
- Real diff hunks with change navigation and syntax highlighting
- Large-file mode and "mark clean" support
- Brazilian Portuguese and Spanish README translations

### Fixed
- Diff hunk boundaries, print pagination and virtual-cursor behavior
- Custom macro shortcuts

## [0.2.0] - 2026-10-23
### Added
- LSP core integration with completion and hover widgets
- Git integration: diff viewer and inline blame
- Keyboard Shortcuts dialog (`Ctrl+Alt+K`)

### Fixed
- Block selection context menu now preserves the selection
- Editor gutter rendering and blame gutter width
- Classic open/save icons on all platforms
- `replaceAll` respects normal and block selections

## [0.1.0] - 2026-10-23
### Added
- Initial public release
- Syntax highlighting for C++, Python, JS, HTML, CSS, Java, JSON, Markdown, Text
- Multi-line strings/comments support
- Auto-indent and auto-close brackets
- Macro recording/replay with 9 slots
- Clip library with categories/tags
- Spell checking (Hunspell: pt_BR, en_US, es_ES)
- Dark/Light themes
- i18n: Portuguese, English, Spanish
- File explorer, workspaces, external tools
- Find in files, block selection, folding
- Printing, session restore
