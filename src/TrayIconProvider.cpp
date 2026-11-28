#include "TrayIconProvider.h"

#include "AppController.h"

TrayIconProvider::TrayIconProvider(AppController *controller)
    : QQuickImageProvider(QQmlImageProviderBase::Image)
    , m_controller(controller)
{
}

QImage TrayIconProvider::requestImage(const QString &id, QSize *size,
                                      const QSize &requestedSize)
{
    QSize target = requestedSize;
    if (!target.isValid() || target.width() <= 0 || target.height() <= 0)
        target = QSize(64, 64);

    QImage image;
    if (m_controller) {
        image = id == QStringLiteral("logo")
            ? m_controller->themeIconImage(target)
            : m_controller->trayIconImage(target);
    }
    if (size)
        *size = image.size();
    return image;
}
