#include <Kirigami/Platform/PlatformPluginFactory>
#include <Kirigami/Platform/Units>

#include <QCoreApplication>
#include <QDir>
#include <QPluginLoader>

using Kirigami::Platform::PlatformPluginFactory;
using Kirigami::Platform::PlatformTheme;
using Kirigami::Platform::Units;

namespace {
constexpr double cornerRadius = 12;
constexpr auto originalFile = "kf6/kirigami/platform/org.kde.desktop.so";

// Das Modul von KDE mit demselben Namen. Es liegt in einem Pfad hinter unserem.
PlatformPluginFactory *findOriginal(const PlatformPluginFactory *self)
{
    for (const QString &folder : QCoreApplication::libraryPaths()) {
        const QString path = QDir(folder).filePath(QLatin1String(originalFile));
        if (!QFile::exists(path)) {
            continue;
        }
        auto *candidate = qobject_cast<PlatformPluginFactory *>(QPluginLoader(path).instance());
        if (candidate && candidate != self) {
            return candidate;
        }
    }
    return nullptr;
}
}

// Einstellungen, App-Store und andere QML-Programme zeichnen ihre Karten, Listen und Menüs selbst.
// Ihr gemeinsamer Eckenradius lässt sich nur hier ändern, alles Übrige bleibt beim Modul von KDE.
class Rounding : public PlatformPluginFactory
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID PlatformPluginFactory_iid)
    Q_INTERFACES(Kirigami::Platform::PlatformPluginFactory)

public:
    PlatformTheme *createPlatformTheme(QObject *parent) override
    {
        PlatformPluginFactory *factory = original();
        return factory ? factory->createPlatformTheme(parent) : nullptr;
    }

    Units *createUnits(QObject *parent) override
    {
        PlatformPluginFactory *factory = original();
        // Ohne das Modul von KDE legt Kirigami selbst Maße an.
        Units *units = factory ? factory->createUnits(parent) : nullptr;
        if (units) {
            units->setcornerRadius(cornerRadius);
        }
        return units;
    }

private:
    PlatformPluginFactory *original()
    {
        if (!m_searched) {
            m_searched = true;
            m_original = findOriginal(this);
        }
        return m_original;
    }

    PlatformPluginFactory *m_original = nullptr;
    bool m_searched = false;
};

#include "rounding.moc"
