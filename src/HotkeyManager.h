#pragma once

#include <QAbstractNativeEventFilter>
#include <QObject>
#include <QString>

class HotkeyManager final : public QObject, public QAbstractNativeEventFilter
{
    Q_OBJECT

public:
    enum class Action {
        Next,
        Previous
    };
    Q_ENUM(Action)

    struct CaptureResult
    {
        bool ok = false;
        QString sequence;
        QString display;
        QString error;
    };

    explicit HotkeyManager(QObject *parent = nullptr);
    ~HotkeyManager() override;

    bool assign(Action action, const QString &sequence, QString *error = nullptr);
    void clear(Action action);
    void suspend(Action action);
    bool resume(Action action, QString *error = nullptr);

    QString sequence(Action action) const;
    QString display(Action action) const;
    bool isRegistered(Action action) const;

    static CaptureResult sequenceFromCapture(int nativeVirtualKey, int qtKey, int qtModifiers);
    static QString displayForSequence(const QString &sequence);

signals:
    void nextPressed();
    void previousPressed();

protected:
    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override;

private:
    struct Binding
    {
        int id = 0;
        QString sequence;
        QString display;
        bool registered = false;
        bool suspended = false;
    };

    Binding &bindingFor(Action action);
    const Binding &bindingFor(Action action) const;

    bool parseAndRegister(const QString &sequence, int id, int *virtualKey,
                          unsigned int *modifiers, QString *display, QString *error);
    bool installForBinding(Binding &binding, QString *error);
    void unregister(Binding &binding);

    Binding m_next;
    Binding m_previous;
};
