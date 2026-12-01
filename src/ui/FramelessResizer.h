#pragma once

#include <QObject>
#include <QPoint>

class QWidget;

namespace papiro {

/*! Lets a frameless top-level window be resized from its edges and corners.
    It watches the window's QWindow (which sees every mouse event before the
    child widgets do), shows resize cursors near the border and hands the drag
    to the compositor with QWindow::startSystemResize(). It does nothing while
    the window is maximized or full screen. */
class FramelessResizer : public QObject {
    Q_OBJECT

public:
    explicit FramelessResizer(QWidget *window, int margin = 6);
    ~FramelessResizer() override;

    /*! Edges under \a windowPos (window coordinates); empty when the window is
        maximized/full screen or the point is not within the margin. */
    Qt::Edges edgesAt(const QPoint &windowPos) const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void attach();
    void setOverrideShape(Qt::Edges edges);

    QWidget *m_window;
    int m_margin;
    bool m_cursorOverridden = false;
};

} // namespace papiro
