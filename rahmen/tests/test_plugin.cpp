#include <QCoreApplication>
#include <QDebug>
#include <QJsonObject>
#include <QPluginLoader>

// KWin und die QML-Programme laden diese Module zur Laufzeit. Fehlt ein Symbol, stünde
// jedes Fenster ohne Titelzeile da. Aufruf: test_plugin DATEI SCHNITTSTELLE
int main(int argc, char *argv[])
{
    const QCoreApplication application(argc, argv);
    const QStringList arguments = QCoreApplication::arguments();
    QPluginLoader loader(arguments.value(1));
    if (!loader.load() || !loader.instance()) {
        qCritical() << loader.errorString();
        return 1;
    }
    const QString interface = loader.metaData()[QStringLiteral("IID")].toString();
    if (interface != arguments.value(2)) {
        qCritical() << "Unerwartete Schnittstelle" << interface;
        return 1;
    }
    return 0;
}
