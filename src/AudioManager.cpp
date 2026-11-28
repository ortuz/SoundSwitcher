#include "AudioManager.h"

#include <QDebug>
#include <QSet>
#include <QThread>

#include <functiondiscoverykeys_devpkey.h>
#include <propsys.h>
#include <propvarutil.h>

namespace {

constexpr CLSID kPolicyConfigClient = {
    0x870af99c, 0x171d, 0x4f9e, {0xaf, 0x0d, 0xe6, 0x3d, 0xf4, 0x0c, 0x2b, 0xc9}
};

QString fromWide(const wchar_t *value)
{
    return value ? QString::fromWCharArray(value) : QString();
}

QString propertyString(IPropertyStore *store, REFPROPERTYKEY key)
{
    if (!store)
        return {};

    PROPVARIANT value;
    PropVariantInit(&value);
    QString result;
    if (SUCCEEDED(store->GetValue(key, &value))) {
        if (value.vt == VT_LPWSTR)
            result = fromWide(value.pwszVal);
        else if (value.vt == VT_BSTR)
            result = fromWide(value.bstrVal);
    }
    PropVariantClear(&value);
    return result;
}

bool sameId(const QString &a, const QString &b)
{
    return a.compare(b, Qt::CaseInsensitive) == 0;
}

} // namespace

AudioManager::AudioManager(QObject *parent)
    : QObject(parent)
{
    const HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (SUCCEEDED(hr))
        m_comInitialized = true;
    else if (hr != RPC_E_CHANGED_MODE)
        qWarning() << "CoInitializeEx failed:" << formatHResult(hr);
}

AudioManager::~AudioManager()
{
    m_policy.Reset();
    m_enumerator.Reset();
    if (m_comInitialized)
        CoUninitialize();
}

bool AudioManager::ensureEnumerator(QString *error)
{
    if (m_enumerator)
        return true;

    const HRESULT hr = CoCreateInstance(
        __uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
        IID_PPV_ARGS(m_enumerator.GetAddressOf()));

    if (FAILED(hr)) {
        if (error)
            *error = tr("Не удалось получить доступ к аудиоустройствам (%1).")
                         .arg(formatHResult(hr));
        return false;
    }
    return true;
}

bool AudioManager::ensurePolicy(QString *error)
{
    if (m_policy)
        return true;

    const HRESULT hr = CoCreateInstance(
        kPolicyConfigClient, nullptr, CLSCTX_ALL,
        IID_PPV_ARGS(m_policy.GetAddressOf()));

    if (FAILED(hr)) {
        if (error)
            *error = tr("Windows не разрешила изменить устройство вывода (%1).")
                         .arg(formatHResult(hr));
        return false;
    }
    return true;
}

QVector<AudioEndpointInfo> AudioManager::refresh(QString *error)
{
    QVector<AudioEndpointInfo> result;
    if (!ensureEnumerator(error))
        return result;

    m_defaultId.clear();

    Microsoft::WRL::ComPtr<IMMDevice> defaultDevice;
    HRESULT defaultHr = m_enumerator->GetDefaultAudioEndpoint(
        eRender, eMultimedia, defaultDevice.GetAddressOf());
    if (FAILED(defaultHr)) {
        defaultDevice.Reset();
        defaultHr = m_enumerator->GetDefaultAudioEndpoint(
            eRender, eConsole, defaultDevice.GetAddressOf());
    }

    if (defaultDevice) {
        LPWSTR id = nullptr;
        if (SUCCEEDED(defaultDevice->GetId(&id))) {
            m_defaultId = fromWide(id);
            CoTaskMemFree(id);
        }
    }

    Microsoft::WRL::ComPtr<IMMDeviceCollection> collection;
    const HRESULT enumHr = m_enumerator->EnumAudioEndpoints(
        eRender, DEVICE_STATEMASK_ALL, collection.GetAddressOf());

    if (FAILED(enumHr)) {
        if (error)
            *error = tr("Не удалось перечислить аудиоустройства (%1).")
                         .arg(formatHResult(enumHr));
        m_endpoints.clear();
        return m_endpoints;
    }

    UINT count = 0;
    if (FAILED(collection->GetCount(&count))) {
        if (error)
            *error = tr("Не удалось получить список аудиоустройств.");
        m_endpoints.clear();
        return m_endpoints;
    }

    QSet<QString> seen;
    result.reserve(static_cast<int>(count));

    for (UINT index = 0; index < count; ++index) {
        Microsoft::WRL::ComPtr<IMMDevice> device;
        if (FAILED(collection->Item(index, device.GetAddressOf())) || !device)
            continue;

        LPWSTR rawId = nullptr;
        if (FAILED(device->GetId(&rawId)) || !rawId)
            continue;

        const QString id = fromWide(rawId);
        CoTaskMemFree(rawId);

        const QString dedupeKey = id.toLower();
        if (id.isEmpty() || seen.contains(dedupeKey))
            continue;
        seen.insert(dedupeKey);

        AudioEndpointInfo info;
        info.id = id;
        info.isDefault = sameId(id, m_defaultId);

        if (FAILED(device->GetState(&info.state)))
            info.state = DEVICE_STATE_DISABLED;

        if (info.isActive()) {
            Microsoft::WRL::ComPtr<IPropertyStore> store;
            if (SUCCEEDED(device->OpenPropertyStore(STGM_READ, store.GetAddressOf()))) {
                info.name = propertyString(store.Get(), PKEY_Device_FriendlyName);
                info.description = propertyString(store.Get(), PKEY_DeviceInterface_FriendlyName);
            }

            if (info.name.isEmpty())
                info.name = info.description;
            if (info.name.isEmpty())
                info.name = tr("Аудиоустройство");
        } else {
            // Friendly names are only needed for active devices. Configured
            // offline devices are displayed using the name remembered in settings.
            info.name = tr("Аудиоустройство");
        }

        result.push_back(info);
    }

    m_endpoints = result;
    return m_endpoints;
}

QString AudioManager::defaultDeviceName() const
{
    for (const AudioEndpointInfo &endpoint : m_endpoints) {
        if (sameId(endpoint.id, m_defaultId) && endpoint.isActive())
            return endpoint.name;
    }
    return {};
}

bool AudioManager::setDefaultDevice(const QString &deviceId, bool setCommunications, QString *error)
{
    if (deviceId.isEmpty()) {
        if (error)
            *error = tr("Устройство вывода не выбрано.");
        return false;
    }

    const AudioEndpointInfo *target = nullptr;
    for (const AudioEndpointInfo &endpoint : m_endpoints) {
        if (sameId(endpoint.id, deviceId)) {
            target = &endpoint;
            break;
        }
    }

    if (!target) {
        if (error)
            *error = tr("Устройство не найдено. Подключите его и обновите список.");
        return false;
    }

    if (!target->isActive()) {
        if (error)
            *error = tr("Устройство «%1» сейчас недоступно.").arg(target->name);
        return false;
    }

    if (!ensurePolicy(error))
        return false;

    const wchar_t *wideId = reinterpret_cast<const wchar_t *>(deviceId.utf16());

    const HRESULT consoleHr = m_policy->SetDefaultEndpoint(wideId, eConsole);
    const HRESULT multimediaHr = m_policy->SetDefaultEndpoint(wideId, eMultimedia);
    if (FAILED(consoleHr) || FAILED(multimediaHr)) {
        const HRESULT firstFailure = FAILED(consoleHr) ? consoleHr : multimediaHr;
        if (error)
            *error = tr("Windows не сменила устройство вывода (%1).")
                         .arg(formatHResult(firstFailure));
        return false;
    }

    if (setCommunications) {
        const HRESULT communicationHr = m_policy->SetDefaultEndpoint(wideId, eCommunications);
        if (FAILED(communicationHr)) {
            qWarning() << "Could not change communications endpoint:"
                       << formatHResult(communicationHr);
        }
    }

    // Windows applies the change almost instantly, but occasionally the
    // endpoint router needs a few milliseconds to publish the new default.
    QString currentId;
    for (int attempt = 0; attempt < 8; ++attempt) {
        Microsoft::WRL::ComPtr<IMMDevice> defaultDevice;
        if (SUCCEEDED(m_enumerator->GetDefaultAudioEndpoint(
                eRender, eMultimedia, defaultDevice.GetAddressOf()))
            && defaultDevice) {
            LPWSTR rawId = nullptr;
            if (SUCCEEDED(defaultDevice->GetId(&rawId))) {
                currentId = fromWide(rawId);
                CoTaskMemFree(rawId);
            }
        }
        if (sameId(currentId, deviceId))
            break;
        QThread::msleep(25);
    }

    if (!sameId(currentId, deviceId)) {
        if (error)
            *error = tr("Windows не подтвердила переключение на «%1».").arg(target->name);
        return false;
    }

    m_defaultId = deviceId;
    qInfo().noquote() << QStringLiteral("Default output changed to:")
                      << target->name << "[" << deviceId << "]";
    return true;
}

QString AudioManager::stateLabel(DWORD state)
{
    switch (state) {
    case DEVICE_STATE_ACTIVE:
        return tr("Подключено");
    case DEVICE_STATE_DISABLED:
        return tr("Отключено");
    case DEVICE_STATE_UNPLUGGED:
        return tr("Не подключено");
    case DEVICE_STATE_NOTPRESENT:
        return tr("Недоступно");
    default:
        return tr("Неизвестно");
    }
}

QString AudioManager::formatHResult(HRESULT hr)
{
    wchar_t *buffer = nullptr;
    const DWORD length = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM
            | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, static_cast<DWORD>(hr), MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        reinterpret_cast<wchar_t *>(&buffer), 0, nullptr);

    QString detail;
    if (length > 0 && buffer)
        detail = QString::fromWCharArray(buffer, static_cast<int>(length)).trimmed();
    if (buffer)
        LocalFree(buffer);

    const QString code = QStringLiteral("0x%1").arg(
        static_cast<quint32>(hr), 8, 16, QLatin1Char('0'));

    return detail.isEmpty() ? code : QStringLiteral("%1 — %2").arg(code, detail);
}
