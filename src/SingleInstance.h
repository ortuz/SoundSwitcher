#pragma once

#include <QObject>
#include <QLocalServer>
#include <QString>

class SingleInstance final : public QObject
{
    Q_OBJECT

public:
    explicit SingleInstance(const QString &key, QObject *parent = nullptr);
    ~SingleInstance() override;

    // Returns false when another instance was running. In that case the
    // existing instance has already been asked to show its settings window.
    bool tryStart();

signals:
    void activationRequested();

private:
    void handleConnection();

    QString m_key;
    QLocalServer m_server;
};
