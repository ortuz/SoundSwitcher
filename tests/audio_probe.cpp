#include "AudioManager.h"

#include <QCoreApplication>
#include <QTextStream>

#include <cstdio>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QTextStream out(stdout);
    out.setEncoding(QStringConverter::Utf8);

    AudioManager audio;
    QString error;
    const QVector<AudioEndpointInfo> endpoints = audio.refresh(&error);

    if (!error.isEmpty()) {
        out << "ERROR " << error << '\n';
        return 1;
    }

    out << "DEFAULT " << audio.defaultDeviceName() << '\n';
    out << "DEFAULT_ID " << audio.defaultDeviceId() << '\n';

    int activeCount = 0;
    for (const AudioEndpointInfo &endpoint : endpoints) {
        if (!endpoint.isActive())
            continue;
        ++activeCount;
        out << "ACTIVE|" << endpoint.name << '|' << endpoint.description << '|'
            << endpoint.id << '|' << (endpoint.isDefault ? "default" : "") << '\n';
    }
    out << "ACTIVE_COUNT " << activeCount << '\n';
    out.flush();

    if (activeCount < 2) {
        out << "SKIP_SWITCH count<2\n";
        return 0;
    }

    const bool switchTest = app.arguments().contains(QStringLiteral("--switch-test"));
    if (!switchTest)
        return 0;

    const QString originalId = audio.defaultDeviceId();
    QString originalName = audio.defaultDeviceName();

    QString targetId;
    QString targetName;
    for (const AudioEndpointInfo &endpoint : endpoints) {
        if (endpoint.isActive() && endpoint.id.compare(originalId, Qt::CaseInsensitive) != 0) {
            targetId = endpoint.id;
            targetName = endpoint.name;
            break;
        }
    }

    if (targetId.isEmpty()) {
        out << "SWITCH_FAIL no target\n";
        return 2;
    }

    out << "SWITCH_TO " << targetName << '\n';
    out.flush();
    if (!audio.setDefaultDevice(targetId, true, &error)) {
        out << "SWITCH_FAIL " << error << '\n';
        return 2;
    }

    audio.refresh();
    out << "AFTER_SWITCH " << audio.defaultDeviceName() << '\n';
    const bool switched = audio.defaultDeviceId().compare(targetId, Qt::CaseInsensitive) == 0;

    if (!originalId.isEmpty()) {
        QString restoreError;
        audio.setDefaultDevice(originalId, true, &restoreError);
        audio.refresh();
        out << "RESTORED " << originalName << '\n';
        if (!restoreError.isEmpty())
            out << "RESTORE_ERROR " << restoreError << '\n';
    }

    out << (switched ? "SWITCH_OK\n" : "SWITCH_FAIL not applied\n");
    out.flush();
    return switched ? 0 : 2;
}
