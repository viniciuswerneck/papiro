#pragma once

#include <QColor>
#include <QPalette>
#include <QString>
#include <QJsonObject>

namespace papiro {
namespace Theme {

enum class Mode {
    Light,
    Dark,
};

/*! Colors used by the editor surface and the syntax highlighter. */
struct Colors {
    QColor keyword;
    QColor comment;
    QColor string;
    QColor number;
    QColor currentLine;
    QColor bracketMatch;
    QColor gutterBackground;
    QColor gutterText;
    QColor gutterTextActive;

    // Completion widget colors
    QColor completionBackground;
    QColor completionText;
    QColor completionBorder;
    QColor completionSelectionBackground;
    QColor completionSelectionText;
    QColor completionIcon;
    QColor completionMatchHighlight;
    QColor completionMatchText;
    QColor completionDeprecatedText;
    QColor scrollbarHandle;
    QColor scrollbarHandleHover;

    // Whitespace display
    QColor whitespace;
};

Mode mode();
void setMode(Mode mode);

Colors colors(Mode mode);
inline Colors colors()
{
    return colors(mode());
}

QPalette palette(Mode mode);

/*! Applies the palette to the running QApplication and stores the mode. */
void apply(Mode mode);

/*! Returns the Fluent QSS stylesheet for the given mode. */
QString fluentQSS(Mode mode);

/*! Color token `<mode>.color.<name>` from fluent.json; invalid if missing. */
QColor tokenColor(Mode mode, const QString &name);

/*! Replaces every `@name` in \a qss with the mode's token color (#rrggbb).
 *  Unknown names are left untouched. */
QString resolveTokens(const QString &qss, Mode mode);

/*! Loads fluent tokens from JSON resource. */
bool loadFluentTokens();

QString key(Mode mode);
Mode fromKey(const QString &key, Mode fallback = Mode::Light);

} // namespace Theme
} // namespace papiro
