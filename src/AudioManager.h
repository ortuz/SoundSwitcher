#pragma once

#include <QObject>
#include <QString>
#include <QVector>

#include <Windows.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <wrl/client.h>

struct AudioEndpointInfo
{
    QString id;
    QString name;
    QString description;
    DWORD state = DEVICE_STATE_DISABLED;
    bool isDefault = false;
    int formFactor = 0;

    bool isActive() const { return state == DEVICE_STATE_ACTIVE; }
};

// Undocumented, but stable across Windows 7 .. Windows 11. Used by the Windows
// sound control panel itself to change the default endpoint.
struct __declspec(uuid("f8679f50-850a-41cf-9c72-430f290290c8")) IPolicyConfig : IUnknown
{
    virtual HRESULT STDMETHODCALLTYPE GetMixFormat(PCWSTR, WAVEFORMATEX **) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDeviceFormat(PCWSTR, INT, WAVEFORMATEX **) = 0;
    virtual HRESULT STDMETHODCALLTYPE ResetDeviceFormat(PCWSTR) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDeviceFormat(PCWSTR, WAVEFORMATEX *, WAVEFORMATEX *) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetProcessingPeriod(PCWSTR, INT, PINT64, PINT64) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetProcessingPeriod(PCWSTR, PINT64) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetShareMode(PCWSTR, void *) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetShareMode(PCWSTR, void *) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetPropertyValue(PCWSTR, const PROPERTYKEY &, PROPVARIANT *) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetPropertyValue(PCWSTR, const PROPERTYKEY &, PROPVARIANT *) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDefaultEndpoint(PCWSTR, ERole) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetEndpointVisibility(PCWSTR, INT) = 0;
};

class AudioManager final : public QObject
{
    Q_OBJECT

public:
    explicit AudioManager(QObject *parent = nullptr);
    ~AudioManager() override;

    QVector<AudioEndpointInfo> refresh(QString *error = nullptr);
    QVector<AudioEndpointInfo> endpoints() const { return m_endpoints; }

    QString defaultDeviceId() const { return m_defaultId; }
    QString defaultDeviceName() const;
    bool hasDefaultDevice() const { return !m_defaultId.isEmpty(); }

    bool setDefaultDevice(const QString &deviceId, bool setCommunications, QString *error = nullptr);

    static QString stateLabel(DWORD state);
    static QString formatHResult(HRESULT hr);

private:
    bool ensureEnumerator(QString *error);
    bool ensurePolicy(QString *error);

    bool m_comInitialized = false;
    Microsoft::WRL::ComPtr<IMMDeviceEnumerator> m_enumerator;
    Microsoft::WRL::ComPtr<IPolicyConfig> m_policy;
    QVector<AudioEndpointInfo> m_endpoints;
    QString m_defaultId;
};
