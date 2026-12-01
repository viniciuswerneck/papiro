#include "ui/FramelessResizer.h"

#include <QCursor>
#include <QGuiApplication>
#include <QMouseEvent>
#include <QWidget>
#include <QWindow>

namespace papiro {

FramelessResizer::FramelessResizer(QWidget *window, int margin)
    : QObject(window)
    , m_window(window)
    , m_margin(margin)
{
    // The QWindow only exists once the widget is created; watch the widget
    // until then so the filter can be moved over on WinIdChange/Show.
    m_window->installEventFilter(this);
    attach();
}

FramelessResizer::~FramelessResizer()
{
    setOverrideShape({});
}

void FramelessResizer::attach()
{
    if (QWindow *handle = m_window->windowHandle()) {
        handle->removeEventFilter(this);
        handle->installEventFilter(this);
    }
}

Qt::Edges FramelessResizer::edgesAt(const QPoint &pos) const
{
    if (m_window->isMaximized() || m_window->isFullScreen())
        return {};
    Qt::Edges edges;
    if (pos.x() < m_margin)
        edges |= Qt::LeftEdge;
    else if (pos.x() >= m_window->width() - m_margin)
        edges |= Qt::RightEdge;
    if (pos.y() < m_margin)
        edges |= Qt::TopEdge;
    else if (pos.y() >= m_window->height() - m_margin)
        edges |= Qt::BottomEdge;
    return edges;
}

void FramelessResizer::setOverrideShape(Qt::Edges edges)
{
    Qt::CursorShape shape = Qt::ArrowCursor;
    if (edges == (Qt::TopEdge | Qt::LeftEdge) || edges == (Qt::BottomEdge | Qt::RightEdge))
        shape = Qt::SizeFDiagCursor;
    else if (edges == (Qt::TopEdge | Qt::RightEdge) || edges == (Qt::BottomEdge | Qt::LeftEdge))
        shape = Qt::SizeBDiagCursor;
    else if (edges & (Qt::LeftEdge | Qt::RightEdge))
        shape = Qt::SizeHorCursor;
    else if (edges & (Qt::TopEdge | Qt::BottomEdge))
        shape = Qt::SizeVerCursor;

    if (!edges) {
        if (m_cursorOverridden) {
            QGuiApplication::restoreOverrideCursor();
            m_cursorOverridden = false;
        }
        return;
    }
    if (m_cursorOverridden)
        QGuiApplication::changeOverrideCursor(QCursor(shape));
    else
        QGuiApplication::setOverrideCursor(QCursor(shape));
    m_cursorOverridden = true;
}

bool FramelessResizer::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_window) {
        if (event->type() == QEvent::WinIdChange || event->type() == QEvent::Show)
            attach();
        return false;
    }

    switch (event->type()) {
    case QEvent::MouseMove: {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->buttons() == Qt::NoButton)
            setOverrideShape(edgesAt(mouse->position().toPoint()));
        break;
    }
    case QEvent::MouseButtonPress: {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() != Qt::LeftButton)
            break;
        const Qt::Edges edges = edgesAt(mouse->position().toPoint());
        if (edges && m_window->windowHandle() && m_window->windowHandle()->startSystemResize(edges))
            return true;
        break;
    }
    case QEvent::Leave:
        setOverrideShape({});
        break;
    case QEvent::WindowStateChange:
        if (m_window->isMaximized() || m_window->isFullScreen())
            setOverrideShape({});
        break;
    default:
        break;
    }
    return false;
}

} // namespace papiro
