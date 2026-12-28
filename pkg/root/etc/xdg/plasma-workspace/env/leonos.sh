# Runde Ecken in QML-Programmen: Das Modul von LeonOS muss vor dem von KDE gefunden werden.
export QT_PLUGIN_PATH="/usr/lib/leonos/qt6${QT_PLUGIN_PATH:+:$QT_PLUGIN_PATH}"
