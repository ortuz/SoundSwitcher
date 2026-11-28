#include "AppController.h"

#include "AudioManager.h"
#include "HotkeyManager.h"
#include "ThemePalette.h"

#include <QAction>
#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QImageReader>
#include <QLinearGradient>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QSet>
#include <QStyle>
#include <QSystemTrayIcon>
#include <QTimer>

#include <algorithm>

namespace {

bool sameId(const QString &a, const QString &b)
{
    return a.compare(b, Qt::CaseInsensitive) == 0;
}

bool actionFromString(const QString &name, HotkeyManager::Action *action)
{
    if (name == QStringLiteral("next")) {
        *action = HotkeyManager::Action::Next;
        return true;
    }
    if (name == QStringLiteral("previous")) {
        *action = HotkeyManager::Action::Previous;
        return true;
    }
    return false;
}

QIcon makeThemeIcon(const QColor &accent, const QColor &glyphColor)
{
    constexpr int canvasSize = 512;
    QPixmap canvas(canvasSize, canvasSize);
    canvas.fill(Qt::transparent);

    QPainter painter(&canvas);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    const QRectF tile(20, 20, 472, 472);
    QPainterPath tilePath;
    tilePath.addRoundedRect(tile, 112, 112);

    QLinearGradient backgroundGradient(tile.topLeft(), tile.bottomRight());
    backgroundGradient.setColorAt(0.0, accent.lighter(116));
    backgroundGradient.setColorAt(1.0, accent.darker(132));
    painter.fillPath(tilePath, backgroundGradient);

    QRadialGradient highlight(QPointF(150, 130), 400);
    highlight.setColorAt(0.0, QColor(255, 255, 255, 54));
    highlight.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter.fillPath(tilePath, highlight);

    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(QColor(255, 255, 255, 46), 3));
    painter.drawRoundedRect(tile.adjusted(5, 5, -5, -5), 108, 108);

    QColor glyph = glyphColor;
    glyph.setAlpha(245);

    QPainterPath speaker;
    speaker.moveTo(114, 196);
    speaker.lineTo(199, 196);
    speaker.lineTo(275, 147);
    speaker.quadTo(302, 130, 302, 165);
    speaker.lineTo(302, 347);
    speaker.quadTo(302, 382, 275, 365);
    speaker.lineTo(199, 316);
    speaker.lineTo(114, 316);
    speaker.quadTo(96, 316, 96, 298);
    speaker.lineTo(96, 214);
    speaker.quadTo(96, 196, 114, 196);

    painter.setPen(Qt::NoPen);
    painter.setBrush(glyph);
    painter.drawPath(speaker);

    painter.setBrush(Qt::NoBrush);
    const qreal centerX = 326;
    const qreal centerY = 256;
    for (int index = 0; index < 3; ++index) {
        const qreal radius = 55 + index * 45;
        QPen wavePen(glyph, 18 - index * 2, Qt::SolidLine, Qt::RoundCap);
        painter.setPen(wavePen);
        painter.drawArc(QRectF(centerX - radius, centerY - radius,
                               radius * 2, radius * 2),
                        -50 * 16, 100 * 16);
    }

    painter.end();

    QIcon icon;
    const QList<int> sizes = { 16, 20, 24, 32, 40, 48, 64, 128, 256 };
    for (int size : sizes) {
        icon.addPixmap(canvas.scaled(size, size, Qt::IgnoreAspectRatio,
                                     Qt::SmoothTransformation));
    }
    return icon;
}

QString menuStyleSheet(const QColor &accentSoft, const QColor &accentBorder)
{
    return QStringLiteral(
        "QMenu {"
        "  background-color: #141b24;"
        "  color: #e6edf5;"
        "  border: 1px solid %1;"
        "  padding: 6px;"
        "}"
        "QMenu::item {"
        "  padding: 8px 30px 8px 30px;"
        "  border-radius: 6px;"
        "}"
        "QMenu::item:selected {"
        "  background-color: %2;"
        "  color: #ffffff;"
        "}"
        "QMenu::item:disabled {"
        "  color: #687485;"
        "}"
        "QMenu::separator {"
        "  height: 1px;"
        "  background: #273240;"
        "  margin: 6px 8px;"
        "}"
        "QMenu::indicator {"
        "  width: 16px;"
        "  height: 16px;"
        "  left: 8px;"
        "}"
        "QMenu::indicator:checked {"
        "  image: url(:/icons/svg/check.svg);"
        "}")
        .arg(accentBorder.name(QColor::HexRgb), accentSoft.name(QColor::HexRgb));
}

} // namespace

AppController::AppController(QObject *parent)
    : QObject(parent)
    , m_audio(std::make_unique<AudioManager>())
    , m_hotkeys(std::make_unique<HotkeyManager>())
    , m_palette(new ThemePalette(this))
{
    connect(m_hotkeys.get(), &HotkeyManager::nextPressed,
            this, &AppController::switchNext);
    connect(m_hotkeys.get(), &HotkeyManager::previousPressed,
            this, &AppController::switchPrevious);
}

AppController::~AppController()
{
    if (m_tray) {
        m_tray->hide();
        m_tray->setContextMenu(nullptr);
    }
    delete m_menu;
    m_menu = nullptr;
}

void AppController::initialize()
{
    if (m_initialized)
        return;
    m_initialized = true;

    m_settings = SettingsStore::load();
    m_firstRun = !m_settings.initialized;

    const QColor savedAccent(m_settings.accentColor);
    m_palette->setBaseColor(ThemePalette::isValidAccent(savedAccent)
                                ? savedAccent
                                : ThemePalette::defaultColor());
    if (m_settings.accentColor != m_palette->baseHex()) {
        m_settings.accentColor = m_palette->baseHex();
        saveSettings();
    }

    const bool autostartInRegistry = SettingsStore::isAutostartEnabled();
    if (autostartInRegistry != m_settings.autostart) {
        m_settings.autostart = autostartInRegistry;
        saveSettings();
    }
    if (m_settings.autostart) {
        QString error;
        if (!SettingsStore::setAutostartEnabled(true, &error))
            qWarning().noquote() << "Could not refresh autostart entry:" << error;
    }

    setupTray();
    setupHotkeys();
    runRefresh(false);
    startPolling();

    qInfo().noquote() << "Sound Switcher initialized."
                      << "devices:" << m_settings.devices.size()
                      << "tray:" << m_trayAvailable;
}

void AppController::setupTray()
{
    m_trayAvailable = QSystemTrayIcon::isSystemTrayAvailable();

    rebuildThemeIcon();

    m_tray = new QSystemTrayIcon(this);
    m_menu = new QMenu();
    m_menu->setFont(QFont(QStringLiteral("Segoe UI"), 9));
    updateMenuStyle();

    m_tray->setContextMenu(m_menu);
    m_tray->setToolTip(tr("Sound Switcher"));
    m_tray->setIcon(m_themeIcon);
    m_tray->show();

    connect(m_tray, &QSystemTrayIcon::activated, this,
            [this](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger
                    || reason == QSystemTrayIcon::MiddleClick) {
                    cycle(true);
                }
            });

    connect(m_menu, &QMenu::aboutToHide, this, [this]() {
        if (m_menuDirty)
            rebuildTrayMenu(true);
    });

    updateTrayIcon();
    updateTrayTooltip();
    rebuildTrayMenu(true);

    if (!m_trayAvailable)
        qWarning() << "The Windows notification area is not available";
}

void AppController::setupHotkeys()
{
    auto registerOne = [this](HotkeyManager::Action action, const QString &sequence,
                              QString &errorTarget) {
        QString error;
        if (!m_hotkeys->assign(action, sequence, &error)) {
            errorTarget = error;
            qWarning().noquote() << "Hotkey registration failed:" << sequence << "-" << error;
        } else {
            errorTarget.clear();
            if (!sequence.isEmpty()) {
                qInfo().noquote() << "Hotkey active:" << m_hotkeys->display(action);
            }
        }
    };

    registerOne(HotkeyManager::Action::Next, m_settings.hotkeyNext, m_hotkeyNextError);
    registerOne(HotkeyManager::Action::Previous, m_settings.hotkeyPrevious,
                m_hotkeyPreviousError);
}

void AppController::startPolling()
{
    if (m_pollTimer)
        return;
    m_pollTimer = new QTimer(this);
    m_pollTimer->setInterval(2500);
    m_pollTimer->setTimerType(Qt::CoarseTimer);
    connect(m_pollTimer, &QTimer::timeout, this, [this]() { runRefresh(false); });
    m_pollTimer->start();
}

void AppController::runRefresh(bool notifyErrors)
{
    QString error;
    const QVector<AudioEndpointInfo> endpoints = m_audio->refresh(&error);
    m_audioError = error;

    if (!error.isEmpty()) {
        if (error != m_lastAudioError) {
            qWarning().noquote() << "Audio refresh failed:" << error;
            m_lastAudioError = error;
            if (notifyErrors) {
                showNotification(tr("Sound Switcher"), error, true);
                emit toastRequested(error, true);
            }
        }
        emit stateChanged();
        return;
    }
    m_lastAudioError.clear();

    int activeCount = 0;
    for (const AudioEndpointInfo &endpoint : endpoints) {
        if (endpoint.isActive())
            ++activeCount;
    }

    bool settingsChanged = false;

    if (!m_settings.initialized && activeCount > 0) {
        QVector<AudioEndpointInfo> active;
        active.reserve(activeCount);
        for (const AudioEndpointInfo &endpoint : endpoints) {
            if (endpoint.isActive())
                active.push_back(endpoint);
        }

        std::sort(active.begin(), active.end(),
                  [](const AudioEndpointInfo &a, const AudioEndpointInfo &b) {
                      if (a.isDefault != b.isDefault)
                          return a.isDefault;
                      return a.name.localeAwareCompare(b.name) < 0;
                  });

        for (const AudioEndpointInfo &endpoint : active)
            m_settings.devices.push_back({ endpoint.id, endpoint.name });

        m_settings.initialized = true;
        settingsChanged = true;
        qInfo() << "First run: configured" << active.size() << "output devices";
    }

    // Keep remembered names in sync with Windows when a device is renamed.
    for (DeviceRef &ref : m_settings.devices) {
        for (const AudioEndpointInfo &endpoint : endpoints) {
            if (endpoint.isActive() && sameId(endpoint.id, ref.id)
                && !endpoint.name.isEmpty() && endpoint.name != ref.name) {
                ref.name = endpoint.name;
                settingsChanged = true;
                break;
            }
        }
    }

    updateModels();
    if (settingsChanged)
        saveSettings();

    if (m_menu) {
        if (m_menu->isVisible())
            m_menuDirty = true;
        else
            rebuildTrayMenu();
    }
    updateTrayTooltip();
}

void AppController::updateModels()
{
    const QVector<AudioEndpointInfo> endpoints = m_audio->endpoints();

    QHash<QString, AudioEndpointInfo> activeById;
    QSet<QString> configuredIds;
    for (const DeviceRef &ref : m_settings.devices)
        configuredIds.insert(ref.id.toLower());

    QVector<DeviceListItem> available;
    for (const AudioEndpointInfo &endpoint : endpoints) {
        if (!endpoint.isActive())
            continue;

        activeById.insert(endpoint.id.toLower(), endpoint);

        // The picker is an "add device" control, so already configured devices
        // live in the ordered list below and are not duplicated in the picker.
        if (configuredIds.contains(endpoint.id.toLower()))
            continue;

        DeviceListItem item;
        item.id = endpoint.id;
        item.name = endpoint.name;
        item.detail = endpoint.description;
        item.active = true;
        item.isDefault = endpoint.isDefault;
        item.configured = false;
        item.state = static_cast<int>(endpoint.state);
        item.stateLabel = AudioManager::stateLabel(endpoint.state);
        item.formFactor = endpoint.formFactor;
        available.push_back(item);
    }

    std::sort(available.begin(), available.end(),
              [](const DeviceListItem &a, const DeviceListItem &b) {
                  return a.name.localeAwareCompare(b.name) < 0;
              });

    QVector<DeviceListItem> chain;
    chain.reserve(m_settings.devices.size());
    m_activeConfiguredCount = 0;

    for (const DeviceRef &ref : m_settings.devices) {
        DeviceListItem item;
        item.id = ref.id;
        item.name = ref.name;
        item.configured = true;
        item.stateLabel = tr("Не найдено");

        const auto it = activeById.constFind(ref.id.toLower());
        if (it != activeById.constEnd()) {
            const AudioEndpointInfo &endpoint = it.value();
            item.name = endpoint.name;
            item.detail = endpoint.description;
            item.state = static_cast<int>(endpoint.state);
            item.stateLabel = AudioManager::stateLabel(endpoint.state);
            item.active = true;
            item.isDefault = endpoint.isDefault;
            item.formFactor = endpoint.formFactor;
            ++m_activeConfiguredCount;
        } else {
            for (const AudioEndpointInfo &endpoint : endpoints) {
                if (sameId(endpoint.id, ref.id)) {
                    item.state = static_cast<int>(endpoint.state);
                    item.stateLabel = AudioManager::stateLabel(endpoint.state);
                    item.detail = tr("Устройство сейчас неактивно");
                    break;
                }
            }
            if (item.detail.isEmpty())
                item.detail = tr("Устройство не найдено");
        }
        chain.push_back(item);
    }

    m_availableModel.setItems(available);
    m_chainModel.setItems(chain);

    m_currentDeviceName = m_audio->defaultDeviceName();
    if (m_currentDeviceName.isEmpty()) {
        m_currentDeviceName = tr("Нет устройства вывода");
        m_currentDeviceDetail = tr("Проверьте подключение аудиоустройств");
    } else {
        m_currentDeviceDetail = tr("Системное устройство по умолчанию");
    }

    m_nextDeviceName = computeNextName();
    emit stateChanged();
}

QVector<DeviceListItem> AppController::activeChainItems() const
{
    QVector<DeviceListItem> result;
    for (const DeviceListItem &item : m_chainModel.items()) {
        if (item.active)
            result.push_back(item);
    }
    return result;
}

QString AppController::computeNextName() const
{
    const QVector<DeviceListItem> active = activeChainItems();
    if (active.isEmpty())
        return tr("Нет доступных устройств");

    const QString current = m_audio->defaultDeviceId();
    if (active.size() == 1) {
        if (sameId(active.first().id, current))
            return tr("Нет альтернатив");
        return active.first().name;
    }

    int index = -1;
    for (int i = 0; i < active.size(); ++i) {
        if (sameId(active.at(i).id, current)) {
            index = i;
            break;
        }
    }

    if (index < 0)
        return active.first().name;
    return active.at((index + 1) % active.size()).name;
}

void AppController::rebuildTrayMenu(bool force)
{
    if (!m_menu)
        return;

    if (!force && m_menu->isVisible()) {
        m_menuDirty = true;
        return;
    }
    m_menuDirty = false;
    m_menu->clear();

    const QVector<DeviceListItem> items = m_chainModel.items();
    if (items.isEmpty()) {
        QAction *empty = m_menu->addAction(tr("Устройства не настроены"));
        empty->setEnabled(false);
    } else {
        for (const DeviceListItem &item : items) {
            QString label = item.name;
            if (!item.active)
                label += tr("  —  недоступно");

            QAction *action = m_menu->addAction(label);
            action->setEnabled(item.active);
            action->setCheckable(item.active);
            action->setChecked(item.active && item.isDefault);

            if (!item.active) {
                action->setToolTip(tr("%1: %2").arg(item.name, item.stateLabel));
            } else {
                const QString deviceId = item.id;
                connect(action, &QAction::triggered, this,
                        [this, deviceId]() { switchDevice(deviceId); });
            }
        }
    }

    m_menu->addSeparator();
    QAction *expandAction = m_menu->addAction(tr("Развернуть"));
    connect(expandAction, &QAction::triggered, this, &AppController::requestShowSettings);

    QAction *quitAction = m_menu->addAction(tr("Выход"));
    connect(quitAction, &QAction::triggered, this, &AppController::quitApplication);
}

void AppController::updateTrayIcon()
{
    QIcon icon;

    if (!m_settings.trayIconPath.isEmpty()) {
        const QFileInfo info(m_settings.trayIconPath);
        if (info.exists() && info.isFile()) {
            icon = QIcon(m_settings.trayIconPath);
            if (icon.isNull() || icon.pixmap(32).isNull()) {
                qWarning().noquote() << "Custom tray icon could not be loaded:"
                                     << m_settings.trayIconPath;
                icon = QIcon();
            }
        }
    }

    if (icon.isNull())
        icon = m_themeIcon.isNull() ? QIcon(QStringLiteral(":/icons/app.ico")) : m_themeIcon;

    if (m_tray)
        m_tray->setIcon(icon);
    ++m_iconRevision;
    emit trayIconChanged();
}

void AppController::rebuildThemeIcon()
{
    m_themeIcon = makeThemeIcon(m_palette->accent(), m_palette->onAccent());
    QApplication::setWindowIcon(m_themeIcon);
}

void AppController::updateMenuStyle()
{
    if (m_menu)
        m_menu->setStyleSheet(menuStyleSheet(m_palette->accentSoft(),
                                             m_palette->accentBorder()));
}

void AppController::updateTrayTooltip()
{
    if (!m_tray)
        return;

    QString next = m_nextDeviceName;
    if (next == tr("Нет альтернатив"))
        next = tr("—");
    m_tray->setToolTip(tr("Sound Switcher\nСейчас: %1\nДалее: %2\nЛКМ — переключить")
                           .arg(m_currentDeviceName, next));
}

void AppController::showNotification(const QString &title, const QString &message, bool error)
{
    qInfo().noquote() << (error ? "Error notification:" : "Notification:") << title << message;
    if (m_tray && m_tray->isVisible() && m_trayAvailable) {
        m_tray->showMessage(title, message,
                            error ? QSystemTrayIcon::Warning : QSystemTrayIcon::Information,
                            4000);
    }
}

bool AppController::switchToDevice(const QString &deviceId, bool notifySuccess, QString *error)
{
    const QString previousDefaultId = m_audio->defaultDeviceId();

    QString switchError;
    if (!m_audio->setDefaultDevice(deviceId, m_settings.setCommunications, &switchError)) {
        qWarning().noquote() << "Failed to switch output:" << switchError;
        if (error)
            *error = switchError;
        return false;
    }

    runRefresh(false);

    QString deviceName;
    for (const DeviceListItem &item : m_chainModel.items()) {
        if (sameId(item.id, deviceId)) {
            deviceName = item.name;
            break;
        }
    }
    if (deviceName.isEmpty())
        deviceName = m_currentDeviceName;

    if (notifySuccess) {
        emit toastRequested(tr("Вывод звука: %1").arg(deviceName), false);
        if (m_settings.showNotifications) {
            const QString title = previousDefaultId == deviceId
                ? tr("Устройство вывода")
                : tr("Звук переключён");
            showNotification(title, deviceName, false);
        }
    }

    return true;
}

void AppController::cycle(bool forward)
{
    runRefresh(false);
    if (!m_audioError.isEmpty() && m_audio->endpoints().isEmpty()) {
        showNotification(tr("Sound Switcher"), m_audioError, true);
        emit toastRequested(m_audioError, true);
        return;
    }

    const QVector<DeviceListItem> active = activeChainItems();
    if (active.isEmpty()) {
        const QString message = tr("Нет доступных устройств вывода. Подключите устройство "
                                   "и добавьте его в настройках.");
        showNotification(tr("Нет устройств вывода"), message, true);
        emit toastRequested(message, true);
        return;
    }

    const QString currentId = m_audio->defaultDeviceId();
    int currentIndex = -1;
    for (int i = 0; i < active.size(); ++i) {
        if (sameId(active.at(i).id, currentId)) {
            currentIndex = i;
            break;
        }
    }

    QVector<DeviceListItem> targets;
    if (currentIndex < 0) {
        targets = active;
        if (!forward)
            std::reverse(targets.begin(), targets.end());
    } else {
        for (int step = 1; step < active.size(); ++step) {
            int index = currentIndex + (forward ? step : -step);
            index %= active.size();
            if (index < 0)
                index += active.size();
            targets.push_back(active.at(index));
        }
    }

    if (targets.isEmpty()) {
        const QString message = active.size() == 1
            ? tr("Доступно только одно устройство вывода.")
            : tr("Нет другого доступного устройства вывода.");
        showNotification(tr("Устройство вывода"), message, false);
        emit toastRequested(message, false);
        return;
    }

    QString lastError;
    for (const DeviceListItem &target : targets) {
        QString error;
        if (m_audio->setDefaultDevice(target.id, m_settings.setCommunications, &error)) {
            runRefresh(false);
            emit toastRequested(tr("Вывод звука: %1").arg(target.name), false);
            if (m_settings.showNotifications)
                showNotification(tr("Звук переключён"), target.name, false);
            return;
        }
        lastError = error;
        qWarning().noquote() << "Could not switch to" << target.name << ":" << error;
    }

    if (lastError.isEmpty())
        lastError = tr("Не удалось переключить устройство вывода.");
    showNotification(tr("Ошибка переключения звука"), lastError, true);
    emit toastRequested(lastError, true);
}

void AppController::switchNext()
{
    cycle(true);
}

void AppController::switchPrevious()
{
    cycle(false);
}

void AppController::switchDevice(const QString &deviceId)
{
    runRefresh(false);
    for (const DeviceListItem &item : m_chainModel.items()) {
        if (!sameId(item.id, deviceId))
            continue;
        if (!item.active) {
            const QString message = tr("Устройство «%1» сейчас недоступно.").arg(item.name);
            showNotification(tr("Устройство недоступно"), message, true);
            emit toastRequested(message, true);
            return;
        }

        QString error;
        if (!switchToDevice(deviceId, true, &error)) {
            showNotification(tr("Ошибка переключения звука"), error, true);
            emit toastRequested(error, true);
        }
        return;
    }

    const QString message = tr("Устройство не найдено в настроенном списке.");
    showNotification(tr("Устройство не найдено"), message, true);
    emit toastRequested(message, true);
}

void AppController::addDevice(const QString &deviceId)
{
    runRefresh(false);

    for (const DeviceRef &ref : m_settings.devices) {
        if (sameId(ref.id, deviceId)) {
            emit toastRequested(tr("Это устройство уже есть в списке."), false);
            return;
        }
    }

    bool found = false;
    DeviceRef ref;
    for (const AudioEndpointInfo &endpoint : m_audio->endpoints()) {
        if (sameId(endpoint.id, deviceId) && endpoint.isActive()) {
            ref.id = endpoint.id;
            ref.name = endpoint.name;
            found = true;
            break;
        }
    }

    if (!found) {
        emit toastRequested(tr("Устройство больше не доступно."), true);
        return;
    }

    m_settings.devices.push_back(ref);
    saveSettings();
    runRefresh(false);
    emit toastRequested(tr("Добавлено: %1").arg(ref.name), false);
}

void AppController::removeDevice(int index)
{
    if (index < 0 || index >= m_settings.devices.size())
        return;

    const QString name = m_settings.devices.at(index).name;
    m_settings.devices.removeAt(index);
    saveSettings();
    runRefresh(false);
    emit toastRequested(tr("Удалено из списка: %1").arg(name), false);
}

void AppController::moveDevice(int index, int delta)
{
    if (index < 0 || index >= m_settings.devices.size() || delta == 0)
        return;

    const int newIndex = index + delta;
    if (newIndex < 0 || newIndex >= m_settings.devices.size())
        return;

    m_settings.devices.move(index, newIndex);
    saveSettings();
    runRefresh(false);
}

void AppController::setTrayIconFile(const QUrl &url)
{
    if (!url.isLocalFile()) {
        emit toastRequested(tr("Выберите локальный файл изображения."), true);
        return;
    }

    const QString source = url.toLocalFile();
    const QFileInfo info(source);
    if (!info.exists() || !info.isFile()) {
        emit toastRequested(tr("Файл значка не найден."), true);
        return;
    }

    QString suffix = info.suffix().toLower();
    static const QSet<QString> allowed = {
        QStringLiteral("ico"), QStringLiteral("png"), QStringLiteral("jpg"),
        QStringLiteral("jpeg"), QStringLiteral("bmp"), QStringLiteral("gif"),
        QStringLiteral("svg"), QStringLiteral("webp")
    };
    if (!allowed.contains(suffix)) {
        emit toastRequested(tr("Неподдерживаемый формат. Используйте ICO, PNG, JPG или SVG."),
                            true);
        return;
    }

    const QIcon candidate(source);
    if (candidate.isNull() || candidate.pixmap(32).isNull()) {
        emit toastRequested(tr("Не удалось прочитать файл значка."), true);
        return;
    }

    QDir configDir(SettingsStore::configDirectory());
    QDir().mkpath(configDir.absolutePath());

    QString fileName = QStringLiteral("tray-icon.") + suffix;
    const QString destination = configDir.filePath(fileName);

    if (QFileInfo(source) != QFileInfo(destination)) {
        const QString temporary = destination + QStringLiteral(".tmp");
        QFile::remove(temporary);
        if (!QFile::copy(source, temporary)) {
            emit toastRequested(tr("Не удалось скопировать значок в папку настроек."), true);
            return;
        }
        QFile::remove(destination);
        if (!QFile::rename(temporary, destination)) {
            QFile::remove(temporary);
            emit toastRequested(tr("Не удалось сохранить значок."), true);
            return;
        }
    }

    const QStringList oldFiles = configDir.entryList(
        { QStringLiteral("tray-icon.*") }, QDir::Files);
    for (const QString &oldFile : oldFiles) {
        if (oldFile != fileName)
            QFile::remove(configDir.filePath(oldFile));
    }

    m_settings.trayIconPath = destination;
    saveSettings();
    updateTrayIcon();
    emit toastRequested(tr("Значок в трее обновлён."), false);
}

void AppController::resetTrayIcon()
{
    if (!m_settings.trayIconPath.isEmpty()) {
        const QString path = m_settings.trayIconPath;
        if (path.startsWith(SettingsStore::configDirectory(), Qt::CaseInsensitive))
            QFile::remove(path);
    }
    m_settings.trayIconPath.clear();
    saveSettings();
    updateTrayIcon();
    emit toastRequested(tr("Восстановлен стандартный значок."), false);
}

void AppController::setAccentColor(const QColor &color)
{
    if (!m_palette->setBaseColor(color))
        return;

    m_settings.accentColor = m_palette->baseHex();
    saveSettings();
    rebuildThemeIcon();
    updateTrayIcon();
    updateMenuStyle();
    qInfo().noquote() << "Accent color changed to" << m_settings.accentColor;
}

void AppController::saveSettings()
{
    SettingsStore::save(m_settings);
}

void AppController::setNotificationsEnabled(bool enabled)
{
    if (m_settings.showNotifications == enabled)
        return;
    m_settings.showNotifications = enabled;
    saveSettings();
    emit settingsChanged();
}

void AppController::setStartMinimized(bool enabled)
{
    if (m_settings.startMinimized == enabled)
        return;
    m_settings.startMinimized = enabled;
    saveSettings();
    emit settingsChanged();
}

void AppController::setSetCommunications(bool enabled)
{
    if (m_settings.setCommunications == enabled)
        return;
    m_settings.setCommunications = enabled;
    saveSettings();
    emit settingsChanged();
}

void AppController::setAutostartEnabled(bool enabled)
{
    if (m_settings.autostart == enabled)
        return;

    QString error;
    if (!SettingsStore::setAutostartEnabled(enabled, &error)) {
        emit toastRequested(error, true);
        emit settingsChanged();
        return;
    }

    m_settings.autostart = enabled;
    saveSettings();
    emit settingsChanged();
    emit toastRequested(enabled ? tr("Автозапуск включён.") : tr("Автозапуск выключен."), false);
}

void AppController::setLanguage(const QString &language)
{
    QString normalized = language;
    if (normalized != QStringLiteral("ru")
        && normalized != QStringLiteral("en")
        && normalized != QStringLiteral("system")) {
        normalized = QStringLiteral("system");
    }

    if (m_settings.language == normalized)
        return;

    m_settings.language = normalized;
    saveSettings();
    emit languageChanged();
    emit languageChangeRequested();
}

void AppController::retranslateUi()
{
    runRefresh(false);
    emit settingsChanged();
    emit hotkeysChanged();
    emit trayIconChanged();
    rebuildTrayMenu(true);
    updateTrayTooltip();
}

QString AppController::hotkeyDisplay(HotkeyManager::Action action) const
{
    QString display = m_hotkeys->display(action);
    if (display.isEmpty()) {
        const QString stored = action == HotkeyManager::Action::Next
            ? m_settings.hotkeyNext
            : m_settings.hotkeyPrevious;
        display = HotkeyManager::displayForSequence(stored);
    }
    return display.isEmpty() ? tr("Не назначено") : display;
}

QString AppController::hotkeyNextText() const
{
    return hotkeyDisplay(HotkeyManager::Action::Next);
}

QString AppController::hotkeyPreviousText() const
{
    return hotkeyDisplay(HotkeyManager::Action::Previous);
}

void AppController::beginHotkeyCapture(const QString &actionName)
{
    HotkeyManager::Action action;
    if (!actionFromString(actionName, &action))
        return;

    m_hotkeys->suspend(action);
    if (action == HotkeyManager::Action::Next)
        m_hotkeyNextError.clear();
    else
        m_hotkeyPreviousError.clear();
    emit hotkeysChanged();
}

void AppController::cancelHotkeyCapture(const QString &actionName)
{
    HotkeyManager::Action action;
    if (!actionFromString(actionName, &action))
        return;

    QString error;
    const bool ok = m_hotkeys->resume(action, &error);
    if (action == HotkeyManager::Action::Next)
        m_hotkeyNextError = ok ? QString() : error;
    else
        m_hotkeyPreviousError = ok ? QString() : error;
    emit hotkeysChanged();
}

void AppController::cancelAllHotkeyCaptures()
{
    cancelHotkeyCapture(QStringLiteral("next"));
    cancelHotkeyCapture(QStringLiteral("previous"));
}

bool AppController::assignHotkey(const QString &actionName, int nativeVirtualKey,
                                 int qtKey, int qtModifiers)
{
    HotkeyManager::Action action;
    if (!actionFromString(actionName, &action))
        return false;

    const HotkeyManager::CaptureResult captured = HotkeyManager::sequenceFromCapture(
        nativeVirtualKey, qtKey, qtModifiers);

    if (!captured.ok) {
        QString error;
        const bool restored = m_hotkeys->resume(action, &error);
        const QString message = captured.error.isEmpty() ? error : captured.error;
        if (action == HotkeyManager::Action::Next)
            m_hotkeyNextError = message;
        else
            m_hotkeyPreviousError = message;
        emit hotkeysChanged();
        emit toastRequested(message, true);
        Q_UNUSED(restored)
        return false;
    }

    QString error;
    if (!m_hotkeys->assign(action, captured.sequence, &error)) {
        if (action == HotkeyManager::Action::Next)
            m_hotkeyNextError = error;
        else
            m_hotkeyPreviousError = error;
        emit hotkeysChanged();
        emit toastRequested(error, true);
        return false;
    }

    if (action == HotkeyManager::Action::Next) {
        m_settings.hotkeyNext = captured.sequence;
        m_hotkeyNextError.clear();
    } else {
        m_settings.hotkeyPrevious = captured.sequence;
        m_hotkeyPreviousError.clear();
    }
    saveSettings();
    emit hotkeysChanged();
    emit toastRequested(tr("Горячая клавиша: %1").arg(hotkeyDisplay(action)), false);
    return true;
}

void AppController::clearHotkey(const QString &actionName)
{
    HotkeyManager::Action action;
    if (!actionFromString(actionName, &action))
        return;

    m_hotkeys->clear(action);
    if (action == HotkeyManager::Action::Next) {
        m_settings.hotkeyNext.clear();
        m_hotkeyNextError.clear();
    } else {
        m_settings.hotkeyPrevious.clear();
        m_hotkeyPreviousError.clear();
    }
    saveSettings();
    emit hotkeysChanged();
    emit toastRequested(tr("Горячая клавиша очищена."), false);
}

QString AppController::trayIconPreviewSource() const
{
    return QStringLiteral("image://trayicon/current?rev=%1").arg(m_iconRevision);
}

QString AppController::themeIconSource() const
{
    return QStringLiteral("image://trayicon/logo?rev=%1").arg(m_iconRevision);
}

QString AppController::trayIconLabel() const
{
    if (m_settings.trayIconPath.isEmpty())
        return tr("Стандартная иконка");
    return QFileInfo(m_settings.trayIconPath).fileName();
}

QString AppController::appVersion() const
{
    return QCoreApplication::applicationVersion();
}

QImage AppController::trayIconImage(const QSize &size) const
{
    const QSize target = size.isValid() && !size.isEmpty() ? size : QSize(64, 64);
    QIcon icon;
    if (!m_settings.trayIconPath.isEmpty())
        icon = QIcon(m_settings.trayIconPath);
    if (icon.isNull())
        icon = m_themeIcon;

    const QPixmap pixmap = icon.pixmap(target);
    return pixmap.isNull() ? QImage() : pixmap.toImage();
}

QImage AppController::themeIconImage(const QSize &size) const
{
    const QSize target = size.isValid() && !size.isEmpty() ? size : QSize(64, 64);
    const QPixmap pixmap = m_themeIcon.pixmap(target);
    return pixmap.isNull() ? QImage() : pixmap.toImage();
}

bool AppController::trayAvailable() const
{
    return m_trayAvailable;
}

void AppController::requestShowSettings()
{
    emit showSettingsRequested();
}

void AppController::quitApplication()
{
    if (m_tray)
        m_tray->hide();
    QCoreApplication::quit();
}

void AppController::refreshDevices()
{
    runRefresh(true);
    if (m_audioError.isEmpty())
        emit toastRequested(tr("Список устройств обновлён."), false);
}
