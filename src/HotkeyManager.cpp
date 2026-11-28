#include "HotkeyManager.h"

#include <QCoreApplication>
#include <QDebug>
#include <QKeyCombination>
#include <QKeySequence>

#include <Windows.h>

namespace {

constexpr int kNextHotkeyId = 0x53570001;
constexpr int kPreviousHotkeyId = 0x53570002;
constexpr unsigned int kNoRepeat = 0x4000;

bool isLetterOrDigit(unsigned int vk)
{
    return (vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9');
}

bool isFunctionKey(unsigned int vk)
{
    return vk >= VK_F1 && vk <= VK_F24;
}

bool isSupportedVirtualKey(unsigned int vk)
{
    if (isLetterOrDigit(vk) || isFunctionKey(vk))
        return true;

    switch (vk) {
    case VK_LEFT:
    case VK_RIGHT:
    case VK_UP:
    case VK_DOWN:
    case VK_HOME:
    case VK_END:
    case VK_PRIOR:
    case VK_NEXT:
    case VK_INSERT:
    case VK_SPACE:
    case VK_PAUSE:
        return true;
    default:
        return false;
    }
}

int qtKeyForVirtualKey(unsigned int vk)
{
    if (vk >= 'A' && vk <= 'Z')
        return Qt::Key_A + static_cast<int>(vk - 'A');
    if (vk >= '0' && vk <= '9')
        return Qt::Key_0 + static_cast<int>(vk - '0');
    if (isFunctionKey(vk))
        return Qt::Key_F1 + static_cast<int>(vk - VK_F1);

    switch (vk) {
    case VK_LEFT:
        return Qt::Key_Left;
    case VK_RIGHT:
        return Qt::Key_Right;
    case VK_UP:
        return Qt::Key_Up;
    case VK_DOWN:
        return Qt::Key_Down;
    case VK_HOME:
        return Qt::Key_Home;
    case VK_END:
        return Qt::Key_End;
    case VK_PRIOR:
        return Qt::Key_PageUp;
    case VK_NEXT:
        return Qt::Key_PageDown;
    case VK_INSERT:
        return Qt::Key_Insert;
    case VK_SPACE:
        return Qt::Key_Space;
    case VK_PAUSE:
        return Qt::Key_Pause;
    default:
        return 0;
    }
}

unsigned int virtualKeyForQtKey(int key)
{
    if (key >= Qt::Key_A && key <= Qt::Key_Z)
        return static_cast<unsigned int>('A' + (key - Qt::Key_A));
    if (key >= Qt::Key_0 && key <= Qt::Key_9)
        return static_cast<unsigned int>('0' + (key - Qt::Key_0));
    if (key >= Qt::Key_F1 && key <= Qt::Key_F24)
        return static_cast<unsigned int>(VK_F1 + (key - Qt::Key_F1));

    switch (key) {
    case Qt::Key_Left:
        return VK_LEFT;
    case Qt::Key_Right:
        return VK_RIGHT;
    case Qt::Key_Up:
        return VK_UP;
    case Qt::Key_Down:
        return VK_DOWN;
    case Qt::Key_Home:
        return VK_HOME;
    case Qt::Key_End:
        return VK_END;
    case Qt::Key_PageUp:
        return VK_PRIOR;
    case Qt::Key_PageDown:
        return VK_NEXT;
    case Qt::Key_Insert:
        return VK_INSERT;
    case Qt::Key_Space:
        return VK_SPACE;
    case Qt::Key_Pause:
        return VK_PAUSE;
    default:
        return 0;
    }
}

unsigned int windowsModifiers(Qt::KeyboardModifiers modifiers)
{
    unsigned int result = kNoRepeat;
    if (modifiers.testFlag(Qt::ControlModifier))
        result |= MOD_CONTROL;
    if (modifiers.testFlag(Qt::AltModifier))
        result |= MOD_ALT;
    if (modifiers.testFlag(Qt::ShiftModifier))
        result |= MOD_SHIFT;
    if (modifiers.testFlag(Qt::MetaModifier))
        result |= MOD_WIN;
    return result;
}

bool hasRealModifier(Qt::KeyboardModifiers modifiers)
{
    return modifiers.testFlag(Qt::ControlModifier)
        || modifiers.testFlag(Qt::AltModifier)
        || modifiers.testFlag(Qt::ShiftModifier)
        || modifiers.testFlag(Qt::MetaModifier);
}

Qt::KeyboardModifiers cleanModifiers(Qt::KeyboardModifiers modifiers)
{
    return modifiers & (Qt::ControlModifier | Qt::AltModifier | Qt::ShiftModifier
                        | Qt::MetaModifier);
}

QString displayFromKey(int qtKey, Qt::KeyboardModifiers modifiers)
{
    const QKeySequence sequence(
        QKeyCombination(modifiers, static_cast<Qt::Key>(qtKey)));
    QString display = sequence.toString(QKeySequence::NativeText);
    display.replace(QStringLiteral("Meta+"), QStringLiteral("Win+"));
    return display;
}

QString portableFromKey(int qtKey, Qt::KeyboardModifiers modifiers)
{
    const QKeySequence sequence(
        QKeyCombination(modifiers, static_cast<Qt::Key>(qtKey)));
    return sequence.toString(QKeySequence::PortableText);
}

} // namespace

HotkeyManager::HotkeyManager(QObject *parent)
    : QObject(parent)
{
    m_next.id = kNextHotkeyId;
    m_previous.id = kPreviousHotkeyId;
    if (QCoreApplication::instance())
        QCoreApplication::instance()->installNativeEventFilter(this);
}

HotkeyManager::~HotkeyManager()
{
    unregister(m_next);
    unregister(m_previous);
    if (QCoreApplication::instance())
        QCoreApplication::instance()->removeNativeEventFilter(this);
}

HotkeyManager::Binding &HotkeyManager::bindingFor(Action action)
{
    return action == Action::Next ? m_next : m_previous;
}

const HotkeyManager::Binding &HotkeyManager::bindingFor(Action action) const
{
    return action == Action::Next ? m_next : m_previous;
}

bool HotkeyManager::nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result)
{
    Q_UNUSED(result)
    if (eventType != QByteArrayLiteral("windows_generic_MSG"))
        return false;

    auto *msg = static_cast<MSG *>(message);
    if (!msg || msg->message != WM_HOTKEY)
        return false;

    const auto id = static_cast<int>(msg->wParam);
    if (id == kNextHotkeyId) {
        emit nextPressed();
        return true;
    }
    if (id == kPreviousHotkeyId) {
        emit previousPressed();
        return true;
    }
    return false;
}

bool HotkeyManager::parseAndRegister(const QString &sequenceText, int id, int *virtualKey,
                                     unsigned int *modifiers, QString *display, QString *error)
{
    QKeySequence sequence = QKeySequence::fromString(sequenceText, QKeySequence::PortableText);
    if (sequence.isEmpty())
        sequence = QKeySequence::fromString(sequenceText, QKeySequence::NativeText);

    if (sequence.count() != 1 || sequence[0].key() == Qt::Key_unknown) {
        if (error)
            *error = tr("Не удалось распознать комбинацию клавиш.");
        return false;
    }

    const QKeyCombination combination = sequence[0];
    const Qt::KeyboardModifiers mods = cleanModifiers(combination.keyboardModifiers());
    const int qtKey = static_cast<int>(combination.key());

    if (!hasRealModifier(mods)) {
        if (error)
            *error = tr("Добавьте к комбинации Ctrl, Alt, Shift или Win.");
        return false;
    }

    unsigned int vk = virtualKeyForQtKey(qtKey);
    if (vk == 0) {
        if (error)
            *error = tr("Эта клавиша не поддерживается. Используйте буквы, цифры, "
                        "F1–F24, стрелки, Home, End, Page Up/Down или Insert.");
        return false;
    }

    const unsigned int winMods = windowsModifiers(mods);
    if (!RegisterHotKey(nullptr, id, winMods, vk)) {
        if (error)
            *error = tr("Комбинация уже занята другой программой. Выберите другую.");
        return false;
    }

    if (virtualKey)
        *virtualKey = static_cast<int>(vk);
    if (modifiers)
        *modifiers = winMods;
    if (display)
        *display = displayFromKey(qtKey, mods);
    return true;
}

bool HotkeyManager::installForBinding(Binding &binding, QString *error)
{
    if (binding.sequence.isEmpty())
        return true;

    int vk = 0;
    unsigned int mods = 0;
    QString display;
    if (!parseAndRegister(binding.sequence, binding.id, &vk, &mods, &display, error)) {
        binding.registered = false;
        return false;
    }

    binding.display = display;
    binding.registered = true;
    binding.suspended = false;
    return true;
}

void HotkeyManager::unregister(Binding &binding)
{
    if (binding.registered) {
        UnregisterHotKey(nullptr, binding.id);
        binding.registered = false;
    }
}

bool HotkeyManager::assign(Action action, const QString &sequence, QString *error)
{
    Binding &target = bindingFor(action);
    const QString previousSequence = target.sequence;
    const bool previousWasRegistered = target.registered;

    unregister(target);

    if (sequence.trimmed().isEmpty()) {
        target.sequence.clear();
        target.display.clear();
        target.registered = false;
        target.suspended = false;
        return true;
    }

    int vk = 0;
    unsigned int mods = 0;
    QString display;
    if (!parseAndRegister(sequence, target.id, &vk, &mods, &display, error)) {
        target.sequence = previousSequence;
        target.suspended = false;
        if (!previousSequence.isEmpty()) {
            QString restoreError;
            if (!installForBinding(target, &restoreError)) {
                target.registered = false;
                target.suspended = false;
                qWarning() << "Could not restore previous hotkey:" << restoreError;
            }
        }
        if (!previousWasRegistered)
            target.registered = false;
        return false;
    }

    target.sequence = sequence;
    target.display = display;
    target.registered = true;
    target.suspended = false;
    qInfo().noquote() << "Hotkey registered:" << display;
    return true;
}

void HotkeyManager::clear(Action action)
{
    Binding &target = bindingFor(action);
    unregister(target);
    target.sequence.clear();
    target.display.clear();
    target.suspended = false;
}

void HotkeyManager::suspend(Action action)
{
    Binding &target = bindingFor(action);
    if (!target.sequence.isEmpty()) {
        unregister(target);
        target.suspended = true;
    }
}

bool HotkeyManager::resume(Action action, QString *error)
{
    Binding &target = bindingFor(action);
    if (target.sequence.isEmpty()) {
        target.suspended = false;
        return true;
    }
    if (target.registered)
        return true;

    const bool ok = installForBinding(target, error);
    target.suspended = !ok;
    return ok;
}

QString HotkeyManager::sequence(Action action) const
{
    return bindingFor(action).sequence;
}

QString HotkeyManager::display(Action action) const
{
    return bindingFor(action).display;
}

bool HotkeyManager::isRegistered(Action action) const
{
    return bindingFor(action).registered;
}

HotkeyManager::CaptureResult HotkeyManager::sequenceFromCapture(
    int nativeVirtualKey, int qtKey, int qtModifiers)
{
    CaptureResult result;

    const auto rawModifiers = static_cast<Qt::KeyboardModifiers>(qtModifiers);
    const Qt::KeyboardModifiers modifiers = cleanModifiers(rawModifiers);
    if (!hasRealModifier(modifiers)) {
        result.error = tr("Добавьте к комбинации Ctrl, Alt, Shift или Win.");
        return result;
    }

    unsigned int vk = static_cast<unsigned int>(nativeVirtualKey);
    if (!isSupportedVirtualKey(vk)) {
        vk = virtualKeyForQtKey(qtKey);
        if (!isSupportedVirtualKey(vk)) {
            result.error = tr("Эта клавиша не поддерживается. Используйте буквы, цифры, "
                              "F1–F24, стрелки, Home, End, Page Up/Down или Insert.");
            return result;
        }
    }

    const int mappedQtKey = qtKeyForVirtualKey(vk);
    if (mappedQtKey == 0) {
        result.error = tr("Не удалось определить клавишу.");
        return result;
    }

    result.sequence = portableFromKey(mappedQtKey, modifiers);
    result.display = displayFromKey(mappedQtKey, modifiers);
    if (result.sequence.isEmpty()) {
        result.error = tr("Не удалось получить комбинацию клавиш.");
        return result;
    }

    result.ok = true;
    return result;
}

QString HotkeyManager::displayForSequence(const QString &sequenceText)
{
    if (sequenceText.isEmpty())
        return {};

    QKeySequence sequence = QKeySequence::fromString(sequenceText, QKeySequence::PortableText);
    if (sequence.isEmpty())
        sequence = QKeySequence::fromString(sequenceText, QKeySequence::NativeText);
    if (sequence.isEmpty())
        return sequenceText;

    QString display = sequence.toString(QKeySequence::NativeText);
    display.replace(QStringLiteral("Meta+"), QStringLiteral("Win+"));
    return display;
}
