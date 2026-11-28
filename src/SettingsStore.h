#pragma once

#include <QString>
#include <QVector>

struct DeviceRef
{
    QString id;
    QString name;
};

struct AppSettings
{
    QVector<DeviceRef> devices;
    QString trayIconPath;
    QString hotkeyNext = QStringLiteral("Ctrl+Alt+F8");
    QString hotkeyPrevious = QStringLiteral("Ctrl+Alt+F7");
    QString accentColor = QStringLiteral("#43e3a7");
    QString language = QStringLiteral("system");
    bool initialized = false;
    bool showNotifications = true;
    bool startMinimized = true;
    bool setCommunications = true;
    bool autostart = false;
};

class SettingsStore
{
public:
    static QString filePath();
    static QString configDirectory();

    static AppSettings load();
    static void save(const AppSettings &settings);

    static bool isAutostartEnabled();
    static bool setAutostartEnabled(bool enabled, QString *error = nullptr);
    static QString launchCommand();
};
