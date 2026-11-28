#pragma once

#include <QImage>
#include <QQuickImageProvider>

class AppController;

class TrayIconProvider final : public QQuickImageProvider
{
public:
    explicit TrayIconProvider(AppController *controller);

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;

private:
    AppController *m_controller;
};
