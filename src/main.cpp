#include "AppController.h"
#include "SettingsStore.h"
#include "SingleInstance.h"
#include "ThemePalette.h"
#include "TrayIconProvider.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QIcon>
#include <QImage>
#include <QMessageBox>
#include <QMutex>
#include <QMutexLocker>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QScreen>
#include <QTimer>
#include <QWindow>

#include <memory>

#include <Shobjidl.h>
#include <windows.h>

namespace {

QFile *g_logFile = nullptr;
QMutex g_logMutex;
constexpr qint64 kMaxLogSize = 2 * 1024 * 1024;

void logMessageHandler(QtMsgType type, const QMessageLogContext &, const QString &message)
{
    QString level;
    switch (type) {
    case QtDebugMsg:
        level = QStringLiteral("DEBUG");
        break;
    case QtInfoMsg:
        level = QStringLiteral("INFO ");
        break;
    case QtWarningMsg:
        level = QStringLiteral("WARN ");
        break;
    case QtCriticalMsg:
        level = QStringLiteral("ERROR");
        break;
    case QtFatalMsg:
        level = QStringLiteral("FATAL");
        break;
    }

    const QString line = QStringLiteral("%1 [%2] %3\n")
                             .arg(QDateTime::currentDateTime().toString(
                                      QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")),
                                  level, message);

    {
        QMutexLocker locker(&g_logMutex);
        if (g_logFile && g_logFile->isOpen()) {
            g_logFile->write(line.toUtf8());
            g_logFile->flush();
        }
    }

    OutputDebugStringW(reinterpret_cast<const wchar_t *>(line.utf16()));
}

void setupLogging()
{
    QDir().mkpath(SettingsStore::configDirectory());
    const QString logPath = QDir(SettingsStore::configDirectory())
                                .filePath(QStringLiteral("sound-switcher.log"));

    QFileInfo info(logPath);
    if (info.exists() && info.size() > kMaxLogSize) {
        const QString previous = logPath + QStringLiteral(".1");
        QFile::remove(previous);
        QFile::rename(logPath, previous);
    }

    g_logFile = new QFile(logPath);
    if (!g_logFile->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        delete g_logFile;
        g_logFile = nullptr;
    }

    qInstallMessageHandler(logMessageHandler);
}

void closeLogging()
{
    QMutexLocker locker(&g_logMutex);
    if (g_logFile) {
        g_logFile->flush();
        g_logFile->close();
        delete g_logFile;
        g_logFile = nullptr;
    }
}

void fitWindowToScreen(QQuickWindow *window)
{
    if (!window)
        return;

    QScreen *screen = window->screen();
    if (!screen)
        return;

    const QRect available = screen->availableGeometry();
    int width = qMin(1000, available.width() - 48);
    int height = qMin(760, available.height() - 48);
    width = qMax(window->minimumWidth(), width);
    height = qMax(window->minimumHeight(), height);
    width = qMin(width, available.width());
    height = qMin(height, available.height());

    window->resize(width, height);
    window->setPosition(QPoint(
        available.x() + (available.width() - width) / 2,
        available.y() + (available.height() - height) / 2));
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QCoreApplication::setOrganizationName(QStringLiteral("SoundSwitcher"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("soundswitcher.local"));
    QCoreApplication::setApplicationName(QStringLiteral("Sound Switcher"));
    QCoreApplication::setApplicationVersion(QStringLiteral(SOUNDSWITCHER_VERSION));
    QApplication::setQuitOnLastWindowClosed(false);
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/app.ico")));

    QFont appFont(QStringLiteral("Segoe UI"));
    appFont.setPointSize(10);
    QApplication::setFont(appFont);

    SetCurrentProcessExplicitAppUserModelID(L"SoundSwitcher.App");

    setupLogging();
    qInfo().noquote() << "==================================================";
    qInfo().noquote() << "Sound Switcher" << QCoreApplication::applicationVersion()
                      << "starting";

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Sound Switcher"));
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption showOption(
        { QStringLiteral("show"), QStringLiteral("settings") },
        QStringLiteral("Показать окно настроек при запуске."));
    parser.addOption(showOption);

    QCommandLineOption screenshotOption(
        QStringLiteral("screenshot"),
        QStringLiteral("Сохранить снимок окна настроек и выйти (служебный режим)."),
        QStringLiteral("file"));
    parser.addOption(screenshotOption);

    const QCommandLineOption noInstanceOption(
        QStringLiteral("no-single-instance"),
        QStringLiteral("Разрешить несколько экземпляров (служебный режим)."));
    parser.addOption(noInstanceOption);

    parser.process(app);

    std::unique_ptr<SingleInstance> singleInstance;
    if (!parser.isSet(noInstanceOption)) {
        const QString userName = qEnvironmentVariable("USERNAME").toLower();
        const QString instanceKey = QStringLiteral("SoundSwitcher.single-instance.v1.%1")
                                        .arg(qHash(userName), 0, 16);
        singleInstance = std::make_unique<SingleInstance>(instanceKey);
        if (!singleInstance->tryStart()) {
            qInfo() << "Another instance is running; asked it to show the settings window";
            closeLogging();
            return 0;
        }
    }

    AppController controller;
    controller.initialize();

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("trayicon"), new TrayIconProvider(&controller));
    engine.rootContext()->setContextProperty(QStringLiteral("app"), &controller);
    engine.rootContext()->setContextProperty(QStringLiteral("appTheme"),
                                             controller.themePalette());
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));

    if (engine.rootObjects().isEmpty()) {
        qCritical() << "QML interface failed to load";
        QMessageBox::critical(
            nullptr, QStringLiteral("Sound Switcher"),
            QStringLiteral("Не удалось загрузить интерфейс приложения.\n"
                           "Подробности записаны в журнал:\n%1")
                .arg(QDir(SettingsStore::configDirectory())
                         .filePath(QStringLiteral("sound-switcher.log"))));
        closeLogging();
        return 1;
    }

    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    if (!window) {
        qCritical() << "Root QML object is not a window";
        closeLogging();
        return 1;
    }

    fitWindowToScreen(window);

    const auto showWindow = [window]() {
        if (window->visibility() == QWindow::Minimized)
            window->showNormal();
        else
            window->show();
        window->raise();
        window->requestActivate();
        qInfo() << "Settings window shown";
    };

    QObject::connect(&controller, &AppController::showSettingsRequested,
                     window, showWindow);
    if (singleInstance) {
        QObject::connect(singleInstance.get(), &SingleInstance::activationRequested,
                         window, showWindow);
    }

    const QString screenshotPath = parser.value(screenshotOption);
    if (!screenshotPath.isEmpty()) {
        QTimer::singleShot(0, window, showWindow);
        QTimer::singleShot(1200, &app, [window, screenshotPath]() {
            const QImage image = window->grabWindow();
            const QString absolutePath = QFileInfo(screenshotPath).absoluteFilePath();
            QDir().mkpath(QFileInfo(absolutePath).absolutePath());
            if (image.isNull() || !image.save(absolutePath, "PNG")) {
                qCritical().noquote() << "Could not save screenshot to" << absolutePath;
                QCoreApplication::exit(2);
                return;
            }
            qInfo().noquote() << "Screenshot saved to" << absolutePath << image.size();
            QCoreApplication::quit();
        });
    } else {
        const bool showAtStartup = controller.firstRun()
            || !controller.startMinimized()
            || !controller.trayAvailable()
            || parser.isSet(showOption);

        if (showAtStartup)
            QTimer::singleShot(0, window, showWindow);
        else
            qInfo() << "Started in the notification area";
    }

    const int result = app.exec();
    qInfo() << "Application exiting with code" << result;
    closeLogging();
    return result;
}
