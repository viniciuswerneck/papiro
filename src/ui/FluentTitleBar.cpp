#include "ui/FluentTitleBar.h"

#include "ui/Theme.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QMouseEvent>
#include <QStyle>
#include <QApplication>
#include <QWindow>
#include <QMenuBar>
#include <QWidgetAction>
#include <QPainter>
#include <QPixmap>
#include <QResizeEvent>

#ifdef Q_OS_WIN
#include <windows.h>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")
#endif

namespace papiro {

FluentTitleBar::FluentTitleBar(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("FluentTitleBar"));
#ifdef Q_OS_WIN
    setFixedHeight(40);
#else
    setFixedHeight(32);
#endif
    setAttribute(Qt::WA_StyledBackground, true);
#ifndef Q_OS_WIN
    // fluent.qss styles the one-row title bar through this property, so the
    // Windows (Mica) title bar keeps its own look.
    setProperty("oneRow", true);
#endif

    setupUI();
    setupWindowControls();

#ifdef Q_OS_WIN
    enableMicaBackdrop();
#endif
}

void FluentTitleBar::setupUI()
{
#ifdef Q_OS_WIN
    const int controlHeight = 40;
#else
    const int controlHeight = 32;
#endif
    auto *layout = new QHBoxLayout(this);
#ifdef Q_OS_WIN
    layout->setContentsMargins(12, 0, 8, 0);
    layout->setSpacing(8);
#else
    layout->setContentsMargins(8, 0, 0, 0);
    layout->setSpacing(4);
#endif

    // Window icon
    m_iconLabel = new QLabel(this);
    m_iconLabel->setObjectName(QStringLiteral("TitleBarIcon"));
    m_iconLabel->setFixedSize(16, 16);
    m_iconLabel->setScaledContents(true);

    // Window title
    m_titleLabel = new QLabel(this);
    m_titleLabel->setObjectName(QStringLiteral("TitleLabel"));
#ifdef Q_OS_WIN
    m_titleLabel->setFont(QFont("Segoe UI Variable", 12, QFont::Medium));
    m_titleLabel->setStyleSheet("color: #1B1B1B;");
#else
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_titleLabel->setMinimumWidth(0);
    m_titleLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
#endif

    // Menu bar container
    m_menuBarContainer = new QWidget(this);
    m_menuBarContainer->setObjectName(QStringLiteral("TitleBarMenuContainer"));
#ifdef Q_OS_WIN
    m_menuBarContainer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    layout->addWidget(m_iconLabel);
    layout->addWidget(m_titleLabel);
    layout->addWidget(m_menuBarContainer, 1);
#else
    // One row: icon, menu, centered title, window buttons.
    m_menuBarContainer->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    layout->addWidget(m_iconLabel);
    layout->addWidget(m_menuBarContainer);
    layout->addWidget(m_titleLabel, 1);
#endif

    // Window control buttons
    auto *controlsLayout = new QHBoxLayout();
    controlsLayout->setContentsMargins(0, 0, 0, 0);
    controlsLayout->setSpacing(0);

    // Minimize
    m_minimizeButton = new QToolButton(this);
    m_minimizeButton->setObjectName(QStringLiteral("MinimizeButton"));
    m_minimizeButton->setFixedSize(46, controlHeight);
    m_minimizeButton->setToolTip(tr("Minimize"));
    m_minimizeButton->setIcon(style()->standardIcon(QStyle::SP_TitleBarMinButton));
    m_minimizeButton->setIconSize(QSize(10, 10));
    connect(m_minimizeButton, &QToolButton::clicked, this, &FluentTitleBar::minimizeRequested);
    controlsLayout->addWidget(m_minimizeButton);

    // Maximize/Restore
    m_maximizeButton = new QToolButton(this);
    m_maximizeButton->setObjectName(QStringLiteral("MaximizeButton"));
    m_maximizeButton->setFixedSize(46, controlHeight);
    m_maximizeButton->setToolTip(tr("Maximize"));
    m_maximizeButton->setIcon(style()->standardIcon(QStyle::SP_TitleBarMaxButton));
    m_maximizeButton->setIconSize(QSize(10, 10));
    connect(m_maximizeButton, &QToolButton::clicked, this, &FluentTitleBar::maximizeRequested);
    controlsLayout->addWidget(m_maximizeButton);

    // Close
    m_closeButton = new QToolButton(this);
    m_closeButton->setObjectName(QStringLiteral("CloseButton"));
    m_closeButton->setFixedSize(46, controlHeight);
    m_closeButton->setToolTip(tr("Close"));
    m_closeButton->setIcon(style()->standardIcon(QStyle::SP_TitleBarCloseButton));
    m_closeButton->setIconSize(QSize(10, 10));
    connect(m_closeButton, &QToolButton::clicked, this, &FluentTitleBar::closeRequested);
    controlsLayout->addWidget(m_closeButton);

    layout->addLayout(controlsLayout);

#ifndef Q_OS_WIN
    for (QToolButton *button : {m_minimizeButton, m_maximizeButton, m_closeButton}) {
        button->setFocusPolicy(Qt::NoFocus);
        button->setAutoRaise(true);
    }
    refreshIcons();
#endif
}

void FluentTitleBar::setupWindowControls()
{
#ifndef Q_OS_WIN
    // Styled by fluent.qss (FluentTitleBar rules) from theme tokens.
    return;
#endif
    // Style the buttons with Fluent design
    QString buttonStyle = R"(
        QToolButton#MinimizeButton,
        QToolButton#MaximizeButton {
            background-color: transparent;
            border: none;
            border-radius: 0;
            padding: 0;
        }
        QToolButton#MinimizeButton:hover,
        QToolButton#MaximizeButton:hover {
            background-color: #E8E8E8;
        }
        QToolButton#MinimizeButton:pressed,
        QToolButton#MaximizeButton:pressed {
            background-color: #DCDCDC;
        }
        QToolButton#CloseButton {
            background-color: transparent;
            border: none;
            border-radius: 0;
            padding: 0;
        }
        QToolButton#CloseButton:hover {
            background-color: #E81123;
            color: white;
        }
        QToolButton#CloseButton:pressed {
            background-color: #C4001A;
            color: white;
        }
    )";

    m_minimizeButton->setStyleSheet(buttonStyle);
    m_maximizeButton->setStyleSheet(buttonStyle);
    m_closeButton->setStyleSheet(buttonStyle);
}

void FluentTitleBar::setWindowTitle(const QString &title)
{
#ifdef Q_OS_WIN
    m_titleLabel->setText(title);
#else
    m_fullTitle = title;
    m_titleLabel->setToolTip(title);
    updateTitleText();
#endif
}

void FluentTitleBar::updateTitleText()
{
    m_titleLabel->setText(m_titleLabel->fontMetrics().elidedText(
        m_fullTitle, Qt::ElideMiddle, qMax(0, m_titleLabel->width() - 16)));
}

void FluentTitleBar::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
#ifndef Q_OS_WIN
    updateTitleText();
#endif
}

void FluentTitleBar::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
#ifndef Q_OS_WIN
    if (event->type() == QEvent::ActivationChange && m_titleLabel) {
        // Dim the title while the window is in the background (QSS uses the
        // "active" property).
        m_titleLabel->setProperty("active", isActiveWindow());
        m_titleLabel->style()->unpolish(m_titleLabel);
        m_titleLabel->style()->polish(m_titleLabel);
    }
#endif
}

bool FluentTitleBar::startWindowMove()
{
    QWindow *handle = window()->windowHandle();
    return handle && handle->startSystemMove();
}

bool FluentTitleBar::isDragArea(const QPoint &pos) const
{
    if (!rect().contains(pos))
        return false;
    for (const QToolButton *button : {m_minimizeButton, m_maximizeButton, m_closeButton}) {
        if (button->isVisible() && button->geometry().contains(pos))
            return false;
    }
    if (m_menuBar && m_menuBar->isVisible()) {
        const QPoint inMenu = m_menuBar->mapFrom(this, pos);
        if (m_menuBar->rect().contains(inMenu) && m_menuBar->actionAt(inMenu))
            return false;
    }
    return true;
}

namespace {

enum class Glyph { Minimize, Maximize, Restore, Close };

QPixmap glyphPixmap(Glyph glyph, const QColor &color, qreal dpr)
{
    const int size = 10;
    QPixmap pixmap(QSize(size, size) * dpr);
    pixmap.setDevicePixelRatio(dpr);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    QPen pen(color, 1.0);
    pen.setCapStyle(Qt::FlatCap);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    switch (glyph) {
    case Glyph::Minimize:
        painter.drawLine(QPointF(0, 5.5), QPointF(10, 5.5));
        break;
    case Glyph::Maximize:
        painter.drawRect(QRectF(0.5, 0.5, 9, 9));
        break;
    case Glyph::Restore:
        painter.drawRect(QRectF(0.5, 2.5, 7, 7));
        painter.drawPolyline(QPolygonF({QPointF(2.5, 2.5), QPointF(2.5, 0.5), QPointF(9.5, 0.5),
                                        QPointF(9.5, 7.5), QPointF(7.5, 7.5)}));
        break;
    case Glyph::Close:
        painter.drawLine(QPointF(0.5, 0.5), QPointF(9.5, 9.5));
        painter.drawLine(QPointF(9.5, 0.5), QPointF(0.5, 9.5));
        break;
    }
    return pixmap;
}

QIcon glyphIcon(Glyph glyph, const QColor &normal, const QColor &active)
{
    QIcon icon;
    for (qreal dpr : {1.0, 1.25, 1.5, 2.0, 3.0}) {
        icon.addPixmap(glyphPixmap(glyph, normal, dpr), QIcon::Normal);
        icon.addPixmap(glyphPixmap(glyph, active, dpr), QIcon::Active);
    }
    return icon;
}

} // namespace

void FluentTitleBar::refreshIcons()
{
#ifndef Q_OS_WIN
    const Theme::Mode mode = Theme::mode();
    const QColor normal = Theme::tokenColor(mode, QStringLiteral("textPrimary"));
    const bool maximized = window() && window()->isMaximized();
    m_minimizeButton->setIcon(glyphIcon(Glyph::Minimize, normal, normal));
    m_maximizeButton->setIcon(glyphIcon(maximized ? Glyph::Restore : Glyph::Maximize, normal, normal));
    m_closeButton->setIcon(glyphIcon(Glyph::Close, normal, QColor(Qt::white)));
#endif
}

void FluentTitleBar::setWindowIcon(const QIcon &icon)
{
    if (!icon.isNull()) {
        m_iconLabel->setPixmap(icon.pixmap(16, 16));
        m_iconLabel->setVisible(true);
    } else {
        m_iconLabel->setVisible(false);
    }
}

void FluentTitleBar::setMenuBar(QMenuBar *menuBar)
{
    if (!menuBar) return;
    m_menuBar = menuBar;

    // Clear existing layout
    QLayout *oldLayout = m_menuBarContainer->layout();
    if (oldLayout) {
        QLayoutItem *item;
        while ((item = oldLayout->takeAt(0)) != nullptr) {
            delete item->widget();
            delete item;
        }
        delete oldLayout;
    }

    auto *layout = new QHBoxLayout(m_menuBarContainer);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(menuBar);
    menuBar->setParent(m_menuBarContainer);
    menuBar->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
}

void FluentTitleBar::updateMaximizeButton()
{
    QWidget *window = this->window();
    if (!window) return;

    m_isMaximized = window->isMaximized();
#ifdef Q_OS_WIN
    if (m_isMaximized) {
        m_maximizeButton->setIcon(style()->standardIcon(QStyle::SP_TitleBarNormalButton));
        m_maximizeButton->setToolTip(tr("Restore"));
    } else {
        m_maximizeButton->setIcon(style()->standardIcon(QStyle::SP_TitleBarMaxButton));
        m_maximizeButton->setToolTip(tr("Maximize"));
    }
#else
    m_maximizeButton->setToolTip(m_isMaximized ? tr("Restore") : tr("Maximize"));
    refreshIcons();
#endif
}

void FluentTitleBar::hideWindowControls()
{
    if (m_minimizeButton) m_minimizeButton->hide();
    if (m_maximizeButton) m_maximizeButton->hide();
    if (m_closeButton) m_closeButton->hide();
}

void FluentTitleBar::enableMicaBackdrop()
{
#ifdef Q_OS_WIN
    HWND hwnd = reinterpret_cast<HWND>(window()->winId());
    if (!hwnd) return;

    // Check if Mica is available (Windows 11 build 22000+)
    OSVERSIONINFOEXW osvi = {0};
    osvi.dwOSVersionInfoSize = sizeof(osvi);
    osvi.dwMajorVersion = 10;
    osvi.dwBuildNumber = 22000;

    DWORDLONG conditionMask = VerSetConditionMask(0, VER_MAJORVERSION, VER_GREATER_EQUAL);
    conditionMask = VerSetConditionMask(conditionMask, VER_BUILDNUMBER, VER_GREATER_EQUAL);

    if (VerifyVersionInfoW(&osvi, VER_MAJORVERSION | VER_BUILDNUMBER, conditionMask)) {
        // Enable Mica backdrop. DWMWA_SYSTEMBACKDROP_TYPE (38) and DWMSBT_MICA
        // (2) are only declared when targeting Windows 11 (NTDDI_WIN10_NI);
        // Qt builds for Windows 10, so use the documented values directly.
        constexpr DWORD kDwmwaSystemBackdropType = 38;
        constexpr int kDwmsbtMica = 2;
        int backdropType = kDwmsbtMica;
        HRESULT hr = DwmSetWindowAttribute(
            hwnd,
            kDwmwaSystemBackdropType,
            &backdropType,
            sizeof(backdropType)
        );

        if (SUCCEEDED(hr)) {
            m_micaEnabled = true;
            // Make titlebar transparent for Mica
            setAttribute(Qt::WA_TranslucentBackground);
            setStyleSheet("background: transparent;");
        }
    }

    // Also extend frame into client area for custom titlebar
    if (m_micaEnabled) {
        MARGINS margins = {-1, -1, -1, -1};
        DwmExtendFrameIntoClientArea(hwnd, &margins);
    }
#endif
}

bool FluentTitleBar::nativeEvent(const QByteArray &eventType, void *message, qintptr *result)
{
#ifdef Q_OS_WIN
    MSG *msg = static_cast<MSG *>(message);

    switch (msg->message) {
        case WM_NCCALCSIZE: {
            // Remove standard frame
            if (msg->wParam) {
                NCCALCSIZE_PARAMS *params = reinterpret_cast<NCCALCSIZE_PARAMS *>(msg->lParam);
                params->rgrc[0].top += 0; // Keep our titlebar height
                *result = WVR_REDRAW;
                return true;
            }
            break;
        }
        case WM_NCHITTEST: {
            // Handle hit testing for custom titlebar
            QPoint globalPos(msg->lParam & 0xFFFF, (msg->lParam >> 16) & 0xFFFF);
            QPoint localPos = mapFromGlobal(globalPos);

            // Check if click is on window controls
            if (m_closeButton->geometry().contains(localPos) ||
                m_maximizeButton->geometry().contains(localPos) ||
                m_minimizeButton->geometry().contains(localPos)) {
                *result = HTCLIENT; // Let buttons handle their own clicks
                return true;
            }

            // Title bar area for dragging
            if (localPos.y() >= 0 && localPos.y() <= height() &&
                localPos.x() >= 0 && localPos.x() <= width()) {
                *result = HTCAPTION;
                return true;
            }
            break;
        }
    }
#endif
    return QWidget::nativeEvent(eventType, message, result);
}

#ifdef Q_OS_WIN
void FluentTitleBar::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        QWidget *window = this->window();
        if (window && !window->isMaximized()) {
            m_dragStartPos = event->globalPosition().toPoint() - window->frameGeometry().topLeft();
            m_isDragging = true;
        }
    }
    QWidget::mousePressEvent(event);
}

void FluentTitleBar::mouseMoveEvent(QMouseEvent *event)
{
    if (m_isDragging && (event->buttons() & Qt::LeftButton)) {
        QWidget *window = this->window();
        if (window && !window->isMaximized()) {
            window->move(event->globalPosition().toPoint() - m_dragStartPos);
        }
    }
    QWidget::mouseMoveEvent(event);
}

void FluentTitleBar::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_isDragging = false;
    }
    QWidget::mouseReleaseEvent(event);
}

void FluentTitleBar::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        QWidget *window = this->window();
        if (window) {
            if (window->isMaximized()) {
                window->showNormal();
            } else {
                window->showMaximized();
            }
            updateMaximizeButton();
        }
    }
    QWidget::mouseDoubleClickEvent(event);
}
#else
void FluentTitleBar::mousePressEvent(QMouseEvent *event)
{
    // Only remember the press: the move starts once the pointer actually
    // drags (as GTK does). Starting the compositor move on every press would
    // swallow the second click of a double-click.
    m_pressOnDragArea = event->button() == Qt::LeftButton && isDragArea(event->position().toPoint());
    m_pressPos = event->position().toPoint();
    if (m_pressOnDragArea) {
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void FluentTitleBar::mouseMoveEvent(QMouseEvent *event)
{
    if (m_pressOnDragArea && (event->buttons() & Qt::LeftButton)
        && (event->position().toPoint() - m_pressPos).manhattanLength() >= QApplication::startDragDistance()) {
        m_pressOnDragArea = false;
        startWindowMove();
        event->accept();
        return;
    }
    QWidget::mouseMoveEvent(event);
}

void FluentTitleBar::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        m_pressOnDragArea = false;
    QWidget::mouseReleaseEvent(event);
}

void FluentTitleBar::mouseDoubleClickEvent(QMouseEvent *event)
{
    m_pressOnDragArea = false;
    if (event->button() == Qt::LeftButton && isDragArea(event->position().toPoint())) {
        emit maximizeRequested();
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}
#endif

} // namespace papiro