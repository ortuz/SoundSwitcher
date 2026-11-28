#pragma once

#include "DeviceListModel.h"
#include "HotkeyManager.h"
#include "SettingsStore.h"

#include <QColor>
#include <QIcon>
#include <QImage>
#include <QObject>
#include <QUrl>

#include <memory>

class AudioManager;
class ThemePalette;
class QAction;
class QMenu;
class QSystemTrayIcon;
class QTimer;

class AppController final : public QObject
{
    Q_OBJECT

    Q_PROPERTY(DeviceListModel *chainModel READ chainModel CONSTANT)
    Q_PROPERTY(DeviceListModel *availableModel READ availableModel CONSTANT)
    Q_PROPERTY(QString currentDeviceName READ currentDeviceName NOTIFY stateChanged)
    Q_PROPERTY(QString currentDeviceDetail READ currentDeviceDetail NOTIFY stateChanged)
    Q_PROPERTY(QString nextDeviceName READ nextDeviceName NOTIFY stateChanged)
    Q_PROPERTY(QString audioError READ audioError NOTIFY stateChanged)
    Q_PROPERTY(int availableCount READ availableCount NOTIFY stateChanged)
    Q_PROPERTY(int configuredCount READ configuredCount NOTIFY stateChanged)
    Q_PROPERTY(int activeConfiguredCount READ activeConfiguredCount NOTIFY stateChanged)
    Q_PROPERTY(bool firstRun READ firstRun NOTIFY stateChanged)
    Q_PROPERTY(bool trayAvailable READ trayAvailable CONSTANT)

    Q_PROPERTY(bool notificationsEnabled READ notificationsEnabled WRITE setNotificationsEnabled
                   NOTIFY settingsChanged)
    Q_PROPERTY(bool startMinimized READ startMinimized WRITE setStartMinimized
                   NOTIFY settingsChanged)
    Q_PROPERTY(bool setCommunications READ setCommunications WRITE setSetCommunications
                   NOTIFY settingsChanged)
    Q_PROPERTY(bool autostartEnabled READ autostartEnabled WRITE setAutostartEnabled
                   NOTIFY settingsChanged)
    Q_PROPERTY(QString languageSetting READ languageSetting NOTIFY languageChanged)

    Q_PROPERTY(QString hotkeyNextText READ hotkeyNextText NOTIFY hotkeysChanged)
    Q_PROPERTY(QString hotkeyPreviousText READ hotkeyPreviousText NOTIFY hotkeysChanged)
    Q_PROPERTY(QString hotkeyNextError READ hotkeyNextError NOTIFY hotkeysChanged)
    Q_PROPERTY(QString hotkeyPreviousError READ hotkeyPreviousError NOTIFY hotkeysChanged)

    Q_PROPERTY(QString trayIconPreviewSource READ trayIconPreviewSource NOTIFY trayIconChanged)
    Q_PROPERTY(QString themeIconSource READ themeIconSource NOTIFY trayIconChanged)
    Q_PROPERTY(QString trayIconLabel READ trayIconLabel NOTIFY trayIconChanged)
    Q_PROPERTY(bool hasCustomTrayIcon READ hasCustomTrayIcon NOTIFY trayIconChanged)

    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(QString configFilePath READ configFilePath CONSTANT)

public:
    explicit AppController(QObject *parent = nullptr);
    ~AppController() override;

    void initialize();

    DeviceListModel *chainModel() { return &m_chainModel; }
    DeviceListModel *availableModel() { return &m_availableModel; }

    QString currentDeviceName() const { return m_currentDeviceName; }
    QString currentDeviceDetail() const { return m_currentDeviceDetail; }
    QString nextDeviceName() const { return m_nextDeviceName; }
    QString audioError() const { return m_audioError; }
    int availableCount() const { return m_availableModel.count(); }
    int configuredCount() const { return m_chainModel.count(); }
    int activeConfiguredCount() const { return m_activeConfiguredCount; }
    bool firstRun() const { return m_firstRun; }
    bool trayAvailable() const;

    bool notificationsEnabled() const { return m_settings.showNotifications; }
    void setNotificationsEnabled(bool enabled);
    bool startMinimized() const { return m_settings.startMinimized; }
    void setStartMinimized(bool enabled);
    bool setCommunications() const { return m_settings.setCommunications; }
    void setSetCommunications(bool enabled);
    bool autostartEnabled() const { return m_settings.autostart; }
    void setAutostartEnabled(bool enabled);
    QString languageSetting() const { return m_settings.language; }
    Q_INVOKABLE void setLanguage(const QString &language);
    void retranslateUi();

    QString hotkeyNextText() const;
    QString hotkeyPreviousText() const;
    QString hotkeyNextError() const { return m_hotkeyNextError; }
    QString hotkeyPreviousError() const { return m_hotkeyPreviousError; }

    QString trayIconPreviewSource() const;
    QString themeIconSource() const;
    QString trayIconLabel() const;
    bool hasCustomTrayIcon() const { return !m_settings.trayIconPath.isEmpty(); }

    QString appVersion() const;
    QString configFilePath() const { return SettingsStore::filePath(); }

    ThemePalette *themePalette() const { return m_palette; }
    QImage trayIconImage(const QSize &size) const;
    QImage themeIconImage(const QSize &size) const;

    Q_INVOKABLE void requestShowSettings();
    Q_INVOKABLE void quitApplication();
    Q_INVOKABLE void refreshDevices();

    Q_INVOKABLE void switchNext();
    Q_INVOKABLE void switchPrevious();
    Q_INVOKABLE void switchDevice(const QString &deviceId);

    Q_INVOKABLE void addDevice(const QString &deviceId);
    Q_INVOKABLE void removeDevice(int index);
    Q_INVOKABLE void moveDevice(int index, int delta);

    Q_INVOKABLE void setTrayIconFile(const QUrl &url);
    Q_INVOKABLE void resetTrayIcon();
    Q_INVOKABLE void setAccentColor(const QColor &color);

    Q_INVOKABLE void beginHotkeyCapture(const QString &action);
    Q_INVOKABLE void cancelHotkeyCapture(const QString &action);
    Q_INVOKABLE void cancelAllHotkeyCaptures();
    Q_INVOKABLE bool assignHotkey(const QString &action, int nativeVirtualKey,
                                  int qtKey, int qtModifiers);
    Q_INVOKABLE void clearHotkey(const QString &action);

signals:
    void showSettingsRequested();
    void toastRequested(const QString &message, bool error);
    void stateChanged();
    void settingsChanged();
    void hotkeysChanged();
    void trayIconChanged();
    void languageChanged();
    void languageChangeRequested();

private:
    void setupTray();
    void setupHotkeys();
    void startPolling();

    void runRefresh(bool notifyErrors);
    void updateModels();
    QVector<DeviceListItem> activeChainItems() const;
    QString computeNextName() const;
    void updateTrayIcon();
    void rebuildThemeIcon();
    void updateMenuStyle();
    void updateTrayTooltip();
    void rebuildTrayMenu(bool force = false);
    void showNotification(const QString &title, const QString &message, bool error);

    bool switchToDevice(const QString &deviceId, bool notifySuccess, QString *error);
    void cycle(bool forward);
    void saveSettings();

    QString hotkeyDisplay(HotkeyManager::Action action) const;

    std::unique_ptr<AudioManager> m_audio;
    std::unique_ptr<HotkeyManager> m_hotkeys;
    ThemePalette *m_palette = nullptr;

    DeviceListModel m_chainModel;
    DeviceListModel m_availableModel;

    AppSettings m_settings;
    bool m_initialized = false;
    bool m_firstRun = false;
    bool m_trayAvailable = false;
    QString m_audioError;
    QString m_currentDeviceName;
    QString m_currentDeviceDetail;
    QString m_nextDeviceName;
    int m_activeConfiguredCount = 0;

    QString m_hotkeyNextError;
    QString m_hotkeyPreviousError;

    QSystemTrayIcon *m_tray = nullptr;
    QMenu *m_menu = nullptr;
    QTimer *m_pollTimer = nullptr;

    QIcon m_themeIcon;
    int m_iconRevision = 0;
    bool m_menuDirty = false;
    QString m_lastMenuSignature;
    QString m_lastAudioError;
};
