#include "ui/Theme.h"

#include <QApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDir>
#include <QRegularExpression>
#include <QIconEngine>
#include <QPainter>
#include <QPixmap>
#include <QSvgRenderer>

namespace papiro {
namespace Theme {
namespace {

Mode g_mode = Mode::Light;
QJsonObject g_fluentTokens;
bool g_tokensLoaded = false;

} // namespace

Mode mode()
{
    return g_mode;
}

void setMode(Mode mode)
{
    g_mode = mode;
}

Colors colors(Mode mode)
{
    Colors result;
    if (mode == Mode::Dark) {
        result.keyword = QColor(0x56, 0x9C, 0xD6);
        result.comment = QColor(0x6A, 0x99, 0x55);
        result.string = QColor(0xCE, 0x91, 0x78);
        result.number = QColor(0xB5, 0xCE, 0xA8);
        result.currentLine = QColor(0x2A, 0x2D, 0x2E);
        result.bracketMatch = QColor(0x3A, 0x3D, 0x41);

        // Completion colors (dark)
        result.completionBackground = QColor(0x2D, 0x2D, 0x30);
        result.completionText = QColor(0xD4, 0xD4, 0xD4);
        result.completionBorder = QColor(0x44, 0x44, 0x44);
        result.completionSelectionBackground = QColor(0x26, 0x4F, 0x78);
        result.completionSelectionText = Qt::white;
        result.completionIcon = QColor(0x9C, 0xD3, 0xE6);
        result.completionMatchHighlight = QColor(0x3A, 0x5A, 0x7A);
        result.completionMatchText = Qt::white;
        result.completionDeprecatedText = QColor(0x80, 0x80, 0x80);
        result.scrollbarHandle = QColor(0x4E, 0x4E, 0x4E);
        result.scrollbarHandleHover = QColor(0x6E, 0x6E, 0x6E);
        result.whitespace = QColor(0x3E, 0x3E, 0x42);
    } else {
        result.keyword = QColor(0x00, 0x33, 0xB3);
        result.comment = QColor(0x8A, 0x8A, 0x8A);
        result.string = QColor(0x06, 0x7D, 0x17);
        result.number = QColor(0x17, 0x50, 0xEB);
        result.currentLine = QColor(0xF5, 0xF7, 0xFA);
        result.bracketMatch = QColor(0xDF, 0xEB, 0xFF);

        // Completion colors (light)
        result.completionBackground = Qt::white;
        result.completionText = Qt::black;
        result.completionBorder = QColor(0xCC, 0xCC, 0xCC);
        result.completionSelectionBackground = QColor(0x30, 0x8C, 0xC6);
        result.completionSelectionText = Qt::white;
        result.completionIcon = QColor(0x00, 0x5C, 0x9E);
        result.completionMatchHighlight = QColor(0xD0, 0xE8, 0xF8);
        result.completionMatchText = QColor(0x00, 0x33, 0x66);
        result.completionDeprecatedText = QColor(0x9A, 0x9A, 0x9A);
        result.scrollbarHandle = QColor(0xBB, 0xBB, 0xBB);
        result.scrollbarHandleHover = QColor(0x99, 0x99, 0x99);
        result.whitespace = QColor(0xC0, 0xC0, 0xC0);
    }
    result.gutterBackground = tokenColor(mode, QStringLiteral("editor"));
    result.gutterText = tokenColor(mode, QStringLiteral("gutterText"));
    result.gutterTextActive = tokenColor(mode, QStringLiteral("gutterTextActive"));
    return result;
}

QPalette palette(Mode mode)
{
    QPalette palette;
    const QColor window = tokenColor(mode, QStringLiteral("chrome"));
    const QColor base = tokenColor(mode, QStringLiteral("editor"));
    const QColor text = tokenColor(mode, QStringLiteral("textPrimary"));
    const QColor disabled = tokenColor(mode, QStringLiteral("textDisabled"));
    const QColor highlight = tokenColor(mode, QStringLiteral("selection"));
    if (mode == Mode::Dark) {
        palette.setColor(QPalette::Window, window);
        palette.setColor(QPalette::WindowText, text);
        palette.setColor(QPalette::Base, base);
        palette.setColor(QPalette::AlternateBase, tokenColor(mode, QStringLiteral("alternate")));
        palette.setColor(QPalette::Text, text);
        palette.setColor(QPalette::Button, tokenColor(mode, QStringLiteral("raised")));
        palette.setColor(QPalette::ButtonText, text);
        palette.setColor(QPalette::BrightText, Qt::white);
        palette.setColor(QPalette::Highlight, highlight);
        palette.setColor(QPalette::HighlightedText, text);
        palette.setColor(QPalette::ToolTipBase, QColor(0x25, 0x25, 0x26));
        palette.setColor(QPalette::ToolTipText, text);
        palette.setColor(QPalette::PlaceholderText, QColor(0x9A, 0x9A, 0x9A));
        palette.setColor(QPalette::Link, QColor(0x4F, 0x9C, 0xE8));
        palette.setColor(QPalette::Disabled, QPalette::Text, disabled);
        palette.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
        palette.setColor(QPalette::Disabled, QPalette::ButtonText, disabled);
    } else {
        palette.setColor(QPalette::Window, window);
        palette.setColor(QPalette::WindowText, text);
        palette.setColor(QPalette::Base, base);
        palette.setColor(QPalette::AlternateBase, tokenColor(mode, QStringLiteral("alternate")));
        palette.setColor(QPalette::Text, text);
        palette.setColor(QPalette::Button, window);
        palette.setColor(QPalette::ButtonText, text);
        palette.setColor(QPalette::BrightText, Qt::white);
        palette.setColor(QPalette::Highlight, highlight);
        palette.setColor(QPalette::HighlightedText, text);
        palette.setColor(QPalette::ToolTipBase, QColor(0xFF, 0xFF, 0xDC));
        palette.setColor(QPalette::ToolTipText, Qt::black);
        palette.setColor(QPalette::PlaceholderText, QColor(0x80, 0x80, 0x80));
        palette.setColor(QPalette::Link, QColor(0x00, 0x00, 0xFF));
        palette.setColor(QPalette::Disabled, QPalette::Text, disabled);
        palette.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
        palette.setColor(QPalette::Disabled, QPalette::ButtonText, disabled);
    }
    return palette;
}

void apply(Mode mode)
{
    setMode(mode);
    if (auto *application = qobject_cast<QApplication *>(QCoreApplication::instance())) {
        application->setPalette(palette(mode));

        // Also apply Fluent QSS
        QString qss = fluentQSS(mode);
        if (!qss.isEmpty()) {
            application->setStyleSheet(qss);
        }
    }
}

QString fluentQSS(Mode mode)
{
    if (!g_tokensLoaded) {
        loadFluentTokens();
    }

    QFile file(":/themes/fluent.qss");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }

    QString qss = file.readAll();
    file.close();

    // The QSS file ships the light theme as base rules and the dark theme as
    // `[theme="dark"] ...` overrides. Property selectors only match a widget or
    // one of its widget ancestors, and QApplication is a QObject (not a
    // QWidget), so those rules would never match. Resolve them here instead:
    // drop the prefix and let the dark overrides follow the base rules, where
    // they win by order (same specificity).
    if (mode == Mode::Dark) {
        static const QString darkPrefix = QStringLiteral("[theme=\"dark\"] ");
        qss.replace(darkPrefix, QString());
    }

    qss = resolveTokens(qss, mode);

    qApp->setProperty("theme", key(mode));

    return qss;
}

bool loadFluentTokens()
{
    if (g_tokensLoaded) {
        return true;
    }

    QFile file(":/themes/fluent.json");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(data, &error);
    if (error.error != QJsonParseError::NoError) {
        return false;
    }

    if (doc.isObject()) {
        g_fluentTokens = doc.object();
        g_tokensLoaded = true;
        return true;
    }

    return false;
}

QColor tokenColor(Mode mode, const QString &name)
{
    if (!g_tokensLoaded) {
        loadFluentTokens();
    }

    const QJsonValue value = g_fluentTokens.value(key(mode))
                                 .toObject()
                                 .value(QStringLiteral("color"))
                                 .toObject()
                                 .value(name);
    if (!value.isString()) {
        return QColor();
    }
    return QColor(value.toString());
}

namespace {

class SvgIconEngine : public QIconEngine
{
public:
    SvgIconEngine(QByteArray svg, QColor normal, QColor active, QColor disabled)
        : m_svg(std::move(svg)), m_normal(normal), m_active(active), m_disabled(disabled)
    {
    }

    void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State state) override
    {
        const qreal dpr = painter->device() ? painter->device()->devicePixelRatio() : 1.0;
        painter->drawPixmap(rect, pixmap(rect.size() * dpr, mode, state));
    }

    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State) override
    {
        if (size.isEmpty()) {
            return QPixmap();
        }
        QColor color = m_normal;
        if (mode == QIcon::Disabled) {
            color = m_disabled;
        } else if (mode == QIcon::Active || mode == QIcon::Selected) {
            color = m_active;
        }
        QByteArray data = m_svg;
        data.replace("currentColor", color.name(QColor::HexRgb).toUtf8());
        QSvgRenderer renderer(data);
        QPixmap pm(size);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        renderer.render(&p, QRectF(QPointF(0, 0), QSizeF(size)));
        return pm;
    }

    QIconEngine *clone() const override { return new SvgIconEngine(*this); }

private:
    QByteArray m_svg;
    QColor m_normal, m_active, m_disabled;
};

QIcon makeIcon(const QString &name, const QColor *fixed)
{
    QFile f(QStringLiteral(":/icons/ui/%1.svg").arg(name));
    if (!f.open(QIODevice::ReadOnly)) {
        return QIcon();
    }
    const Mode m = mode();
    const QColor normal = fixed ? *fixed : tokenColor(m, QStringLiteral("textSecondary"));
    const QColor active = fixed ? *fixed : tokenColor(m, QStringLiteral("textPrimary"));
    const QColor disabled = fixed ? *fixed : tokenColor(m, QStringLiteral("textDisabled"));
    return QIcon(new SvgIconEngine(f.readAll(), normal, active, disabled));
}

} // namespace

QIcon icon(const QString &name)
{
    return makeIcon(name, nullptr);
}

QIcon icon(const QString &name, const QColor &color)
{
    return makeIcon(name, &color);
}

QString resolveTokens(const QString &qss, Mode mode)
{
    static const QRegularExpression tokenPattern(QStringLiteral("@([A-Za-z][A-Za-z0-9]*)"));

    QString result;
    result.reserve(qss.size());
    qsizetype last = 0;
    auto it = tokenPattern.globalMatch(qss);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        const QColor color = tokenColor(mode, match.captured(1));
        if (!color.isValid()) {
            continue;
        }
        result += QStringView(qss).mid(last, match.capturedStart() - last);
        result += color.name(QColor::HexRgb);
        last = match.capturedEnd();
    }
    result += QStringView(qss).mid(last);
    return result;
}

QString key(Mode mode)
{
    return mode == Mode::Dark ? QStringLiteral("dark") : QStringLiteral("light");
}

Mode fromKey(const QString &key, Mode fallback)
{
    if (key.compare(QStringLiteral("dark"), Qt::CaseInsensitive) == 0)
        return Mode::Dark;
    if (key.compare(QStringLiteral("light"), Qt::CaseInsensitive) == 0)
        return Mode::Light;
    return fallback;
}

} // namespace Theme
} // namespace papiro
