#include "terminals.h"
#include "theme.h"
#include "window.h"

#include <LayerShellQt/Window>

#include <QApplication>
#include <QDir>
#include <QProcess>
#include <QWindow>

namespace {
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
}

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("leonos"));
    QApplication::setApplicationName(QStringLiteral("zentrale"));
    QApplication::setDesktopFileName(QStringLiteral("leonos-zentrale"));

    // Fenster und Meldungen der Zentrale nutzen dieselbe Schrift.
    QApplication::setFont(Theme::font(14));

    Window window(Terminals::defaultShells());
    QObject::connect(&window, &Window::launch, [](const QString &program, const QStringList &arguments) {
        if (!QProcess::startDetached(program, arguments, QDir::homePath())) {
            qWarning("Konnte %s nicht starten", qPrintable(program));
        }
    });

    if (QGuiApplication::platformName() == QLatin1String("wayland")) {
        placeAsDesktop(window);
    } else {
        window.showFullScreen();
    }
    return QApplication::exec();
}
