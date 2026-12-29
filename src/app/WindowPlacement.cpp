#include "app/WindowPlacement.h"

#include <algorithm>

#include <QGuiApplication>
#include <QScreen>
#include <QWindow>

namespace gladtranslate {

namespace {

constexpr int kTitleBandHeight = 32;

QRect frameAround(const QRect &client, const QMargins &frame)
{
    return client.adjusted(-frame.left(), -frame.top(), frame.right(), frame.bottom());
}

QRect clientInside(const QRect &frame, const QMargins &margins)
{
    return frame.adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom());
}

QSize fittedSize(const QSize &requested, const QMargins &frame, const QRect &available)
{
    if (requested.isEmpty())
        return requested;
    const int width = available.width() - frame.left() - frame.right();
    const int height = available.height() - frame.top() - frame.bottom();
    return QSize((std::max)(1, (std::min)(requested.width(), width)), (std::max)(1, (std::min)(requested.height(), height)));
}

qint64 distanceTo(const QPoint &point, const QRect &rect)
{
    const qint64 dx = (std::max)(0, (std::max)(rect.left() - point.x(), point.x() - rect.right()));
    const qint64 dy = (std::max)(0, (std::max)(rect.top() - point.y(), point.y() - rect.bottom()));
    return dx * dx + dy * dy;
}

QPoint centeredIn(const QSize &size, const QRect &area)
{
    return QPoint(area.left() + (area.width() - size.width()) / 2, area.top() + (area.height() - size.height()) / 2);
}

const WindowPlacement::Screen *screenFor(const QRect &frame, const QList<WindowPlacement::Screen> &screens)
{
    const QRect band(frame.left(), frame.top(), frame.width(), kTitleBandHeight);
    for (const WindowPlacement::Screen &screen : screens) {
        if (band.intersects(screen.available))
            return &screen;
    }

    const WindowPlacement::Screen *nearest = nullptr;
    qint64 best = 0;
    for (const WindowPlacement::Screen &screen : screens) {
        const qint64 distance = distanceTo(frame.center(), screen.available);
        if (!nearest || distance < best) {
            nearest = &screen;
            best = distance;
        }
    }
    return nearest;
}

QList<WindowPlacement::Screen> currentScreens()
{
    QList<WindowPlacement::Screen> screens;
    const QScreen *primary = QGuiApplication::primaryScreen();
    const QList<QScreen *> guiScreens = QGuiApplication::screens();
    for (const QScreen *screen : guiScreens) {
        screens.append({screen->geometry(), screen->availableGeometry(), screen == primary});
    }
    return screens;
}

}  // namespace

WindowPlacement::WindowPlacement(QObject *parent) : QObject(parent) {}

QMargins WindowPlacement::frameMargins(const QObject *object)
{
    const QWindow *window = qobject_cast<const QWindow *>(object);
    if (!window)
        return QMargins();

    const QRect frame = window->frameGeometry();
    const QRect client = window->geometry();
    if (!frame.isValid() || !client.isValid())
        return QMargins();

    return QMargins(client.left() - frame.left(), client.top() - frame.top(), frame.right() - client.right(), frame.bottom() - client.bottom());
}

QRect WindowPlacement::firstStartOn(const QSize &requested, const QMargins &frame, const QList<Screen> &screens)
{
    if (screens.isEmpty())
        return QRect(QPoint(0, 0), requested);

    const Screen *screen = &screens.first();
    for (const Screen &candidate : screens) {
        if (candidate.primary) {
            screen = &candidate;
            break;
        }
    }

    const QSize size = fittedSize(requested, frame, screen->available);
    const QRect fitted = frameAround(QRect(QPoint(0, 0), size), frame);
    const QPoint topLeft = centeredIn(fitted.size(), screen->available);
    return clientInside(QRect(topLeft, fitted.size()), frame);
}

QRect WindowPlacement::restoreOn(const QRect &requested, const QMargins &frame, const QList<Screen> &screens)
{
    if (screens.isEmpty())
        return requested;

    const QRect frameRect = frameAround(requested, frame);
    const Screen *screen = screenFor(frameRect, screens);
    const QSize size = fittedSize(requested.size(), frame, screen->available);

    if (reachableOn(requested, frame, screens))
        return QRect(requested.topLeft(), size);

    const QRect fitted = frameAround(QRect(QPoint(0, 0), size), frame);
    const QPoint topLeft = centeredIn(fitted.size(), screen->available);
    return clientInside(QRect(topLeft, fitted.size()), frame);
}

bool WindowPlacement::reachableOn(const QRect &client, const QMargins &frame, const QList<Screen> &screens)
{
    const QRect frameRect = frameAround(client, frame);
    const QRect band(frameRect.left(), frameRect.top(), frameRect.width(), (std::min)(kTitleBandHeight, frameRect.height()));

    for (const Screen &screen : screens) {
        if (frameRect.top() < screen.available.top())
            continue;
        if (band.intersects(screen.available))
            return true;
    }
    return false;
}

QRect WindowPlacement::firstStart(QObject *window, int width, int height) const
{
    return firstStartOn(QSize(width, height), frameMargins(window), currentScreens());
}

QRect WindowPlacement::restore(QObject *window, int x, int y, int width, int height) const
{
    return restoreOn(QRect(x, y, width, height), frameMargins(window), currentScreens());
}

bool WindowPlacement::isReachable(QObject *window) const
{
    const QWindow *native = qobject_cast<const QWindow *>(window);
    if (!native)
        return true;

    const QList<Screen> screens = currentScreens();
    if (screens.isEmpty())
        return true;

    return reachableOn(native->geometry(), frameMargins(native), screens);
}

}  // namespace gladtranslate
