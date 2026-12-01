#include "ui/TabCloseButton.h"

#include "ui/Theme.h"

#include <QCursor>
#include <QEnterEvent>
#include <QPainter>
#include <QTabBar>

namespace papiro {

TabCloseButton::TabCloseButton(QTabBar *tabBar)
    : QAbstractButton(tabBar)
    , m_tabBar(tabBar)
{
    setFocusPolicy(Qt::NoFocus);
    setCursor(Qt::ArrowCursor);
    setAttribute(Qt::WA_Hover);
    setFixedSize(sizeHint());
    m_tabBar->installEventFilter(this);
}

void TabCloseButton::setModified(bool modified)
{
    if (m_modified == modified)
        return;
    m_modified = modified;
    update();
}

QSize TabCloseButton::sizeHint() const
{
    return QSize(18, 18);
}

bool TabCloseButton::tabIsActive() const
{
    const int index = m_tabBar->tabAt(m_tabBar->mapFromGlobal(QCursor::pos()));
    const int own = m_tabBar->tabAt(geometry().center());
    return own >= 0 && (own == m_tabBar->currentIndex() || own == index);
}

bool TabCloseButton::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_tabBar) {
        switch (event->type()) {
        case QEvent::MouseMove:
        case QEvent::Leave:
        case QEvent::HoverMove:
        case QEvent::HoverLeave:
            update();
            break;
        default:
            break;
        }
    }
    return QAbstractButton::eventFilter(watched, event);
}

void TabCloseButton::enterEvent(QEnterEvent *event)
{
    QAbstractButton::enterEvent(event);
    update();
}

void TabCloseButton::leaveEvent(QEvent *event)
{
    QAbstractButton::leaveEvent(event);
    update();
}

void TabCloseButton::paintEvent(QPaintEvent *)
{
    const bool hovered = underMouse();
    if (!m_modified && !hovered && !tabIsActive())
        return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    if (hovered) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(Theme::tokenColor(Theme::mode(), QStringLiteral("hover")));
        painter.drawRoundedRect(rect(), 4, 4);
    }

    if (m_modified && !hovered) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(Theme::tokenColor(Theme::mode(), QStringLiteral("textSecondary")));
        const QRectF dot(0, 0, 8, 8);
        painter.drawEllipse(dot.translated((width() - 8) / 2.0, (height() - 8) / 2.0));
        return;
    }

    // Icons are tinted at creation, so refresh whenever the theme mode changed.
    const int mode = static_cast<int>(Theme::mode());
    if (m_iconMode != mode) {
        m_icon = Theme::icon(QStringLiteral("x"));
        m_iconMode = mode;
    }
    m_icon.paint(&painter, QRect((width() - 14) / 2, (height() - 14) / 2, 14, 14));
}

} // namespace papiro
