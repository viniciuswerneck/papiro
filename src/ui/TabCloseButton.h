#pragma once

#include <QAbstractButton>
#include <QIcon>

class QTabBar;

namespace papiro {

/*! Per-tab button in the VS Code style: shows a dot while the document has
    unsaved changes (and the pointer is elsewhere), otherwise a close "x". It is
    only drawn for the current tab, the hovered tab, or when modified. */
class TabCloseButton : public QAbstractButton {
    Q_OBJECT

public:
    explicit TabCloseButton(QTabBar *tabBar);

    void setModified(bool modified);
    bool isModified() const { return m_modified; }

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    bool tabIsActive() const;

    QTabBar *m_tabBar;
    bool m_modified = false;
    QIcon m_icon;
    int m_iconMode = -1;
};

} // namespace papiro
