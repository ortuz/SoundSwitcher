#include "SettingsStore.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

namespace {

constexpr auto kRunKey = "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr auto kAutostartValue = "SoundSwitcher";

QSettings makeSettings()
{
    return QSettings(SettingsStore::filePath(), QSettings::IniFormat);
}

} // namespace

QString SettingsStore::configDirectory()
{
    QString directory = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (directory.isEmpty()) {
        directory = QDir(QCoreApplication::applicationDirPath()).filePath(
            QStringLiteral("config"));
    }
    return QDir::cleanPath(directory);
}

QString SettingsStore::filePath()
{
    return QDir(configDirectory()).filePath(QStringLiteral("settings.ini"));
}

AppSettings SettingsStore::load()
{
    AppSettings result;
    QSettings settings = makeSettings();

    settings.beginGroup(QStringLiteral("devices"));
    const int count = settings.beginReadArray(QStringLiteral("items"));
    for (int index = 0; index < count; ++index) {
        settings.setArrayIndex(index);
        DeviceRef ref;
        ref.id = settings.value(QStringLiteral("id")).toString().trimmed();
        ref.name = settings.value(QStringLiteral("name")).toString().trimmed();
        if (!ref.id.isEmpty()) {
            if (ref.name.isEmpty())
                ref.name = QCoreApplication::translate("Settings", "Аудиоустройство");
            result.devices.push_back(ref);
        }
    }
    settings.endArray();
    settings.endGroup();

    result.trayIconPath = settings.value(QStringLiteral("trayIconPath")).toString();
    result.hotkeyNext = settings.value(QStringLiteral("hotkeyNext"), result.hotkeyNext).toString();
    result.hotkeyPrevious = settings.value(
        QStringLiteral("hotkeyPrevious"), result.hotkeyPrevious).toString();
    result.accentColor = settings.value(
        QStringLiteral("accentColor"), result.accentColor).toString();
    result.language = settings.value(QStringLiteral("language"), result.language).toString();
    if (result.language != QStringLiteral("ru")
        && result.language != QStringLiteral("en")
        && result.language != QStringLiteral("system")) {
        result.language = QStringLiteral("system");
    }
    result.initialized = settings.value(QStringLiteral("initialized"), false).toBool();
    result.showNotifications = settings.value(QStringLiteral("showNotifications"), true).toBool();
    result.startMinimized = settings.value(QStringLiteral("startMinimized"), true).toBool();
    result.setCommunications = settings.value(QStringLiteral("setCommunications"), true).toBool();
    result.autostart = settings.value(QStringLiteral("autostart"), false).toBool();

    return result;
}

void SettingsStore::save(const AppSettings &appSettings)
{
    QDir().mkpath(configDirectory());
    QSettings settings = makeSettings();

    settings.beginGroup(QStringLiteral("devices"));
    settings.remove(QString());
    settings.beginWriteArray(QStringLiteral("items"), appSettings.devices.size());
    for (int index = 0; index < appSettings.devices.size(); ++index) {
        settings.setArrayIndex(index);
        settings.setValue(QStringLiteral("id"), appSettings.devices.at(index).id);
        settings.setValue(QStringLiteral("name"), appSettings.devices.at(index).name);
    }
    settings.endArray();
    settings.endGroup();

    settings.setValue(QStringLiteral("trayIconPath"), appSettings.trayIconPath);
    settings.setValue(QStringLiteral("hotkeyNext"), appSettings.hotkeyNext);
    settings.setValue(QStringLiteral("hotkeyPrevious"), appSettings.hotkeyPrevious);
    settings.setValue(QStringLiteral("accentColor"), appSettings.accentColor);
    settings.setValue(QStringLiteral("language"), appSettings.language);
    settings.setValue(QStringLiteral("initialized"), appSettings.initialized);
    settings.setValue(QStringLiteral("showNotifications"), appSettings.showNotifications);
    settings.setValue(QStringLiteral("startMinimized"), appSettings.startMinimized);
    settings.setValue(QStringLiteral("setCommunications"), appSettings.setCommunications);
    settings.setValue(QStringLiteral("autostart"), appSettings.autostart);
    settings.sync();
}

QString SettingsStore::launchCommand()
{
    const QString executable = QDir::toNativeSeparators(
        QFileInfo(QCoreApplication::applicationFilePath()).absoluteFilePath());
    return QStringLiteral("\"%1\"").arg(executable);
}

bool SettingsStore::isAutostartEnabled()
{
    QSettings runKey(QString::fromLatin1(kRunKey), QSettings::NativeFormat);
    return runKey.contains(QString::fromLatin1(kAutostartValue));
}

bool SettingsStore::setAutostartEnabled(bool enabled, QString *error)
{
    QSettings runKey(QString::fromLatin1(kRunKey), QSettings::NativeFormat);
    if (enabled) {
        runKey.setValue(QString::fromLatin1(kAutostartValue), launchCommand());
    } else {
        runKey.remove(QString::fromLatin1(kAutostartValue));
    }
    runKey.sync();

    if (runKey.status() != QSettings::NoError) {
        if (error)
            *error = QCoreApplication::translate(
                "Settings", "Не удалось изменить параметр автозапуска в реестре Windows.");
        return false;
    }

    return true;
}
