#include "terminals.h"
#include "theme.h"
#include "window.h"

#include <LayerShellQt/Window>

#include <QApplication>
#include <QDir>
#include <QProcess>
#include <QScreen>
#include <QTimer>
#include <QWindow>

namespace {
constexpr int reopenDelay = 300;

// Legt die Zentrale als Schreibtisch hinter alle Fenster, die Leiste bleibt frei.
void placeAsDesktop(QWidget &widget)
{
    widget.winId();
    auto *layer = LayerShellQt::Window::get(widget.windowHandle());
    if (!layer) {
        widget.showFullScreen();
        return;
    }
    using Layer = LayerShellQt::Window;
    layer->setLayer(Layer::LayerBottom);
    layer->setAnchors(Layer::Anchors(Layer::AnchorTop | Layer::AnchorBottom | Layer::AnchorLeft | Layer::AnchorRight));
    layer->setKeyboardInteractivity(Layer::KeyboardInteractivityOnDemand);
    layer->setExclusiveZone(0);
    layer->setScope(QStringLiteral("leonos-zentrale"));
    widget.show();
}

void present(QWidget &widget)
{
    if (QGuiApplication::platformName() == QLatin1String("wayland")) {
        placeAsDesktop(widget);
    } else {
        widget.showFullScreen();
    }
}

// Ohne Bildschirm hält Qt einen namenlosen Platzhalter bereit.
bool hasScreen()
{
    const QScreen *screen = QGuiApplication::primaryScreen();
    return screen && !screen->name().isEmpty();
}
}

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("leonos"));
    QApplication::setApplicationName(QStringLiteral("zentrale"));
    QApplication::setDesktopFileName(QStringLiteral("leonos-zentrale"));

    // Die Zentrale malt sich selbst. Der Glasstil der übrigen Programme machte ihr Fenster durchsichtig.
    QApplication::setStyle(QStringLiteral("Fusion"));
    // Fenster und Meldungen der Zentrale nutzen dieselbe Schrift.
    QApplication::setFont(Theme::font(14));

    Window window(Terminals::defaultShells());
    QObject::connect(&window, &Window::launch, [&window](const QString &program, const QStringList &arguments) {
        if (!QProcess::startDetached(program, arguments, QDir::homePath())) {
            window.showStartFailure(program);
        }
    });

    // Wird der Bildschirm abgezogen, schließt der Fenstermanager die Zentrale.
    // Die Terminals laufen weiter, und sie erscheint auf dem nächsten Bildschirm wieder.
    QApplication::setQuitOnLastWindowClosed(false);
    const auto reopen = [&window] {
        if (!window.isVisible() && hasScreen()) {
            present(window);
        }
    };
    QObject::connect(&window, &Window::dismissed, &window, [&window, reopen] { QTimer::singleShot(reopenDelay, &window, reopen); });
    QObject::connect(&application, &QGuiApplication::screenAdded, &window, [&window, reopen] { QTimer::singleShot(reopenDelay, &window, reopen); });

    present(window);
    return QApplication::exec();
}
