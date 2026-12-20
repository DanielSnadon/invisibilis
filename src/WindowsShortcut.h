#pragma once

#include <QAbstractNativeEventFilter>
#include <QCoreApplication>
#include <QKeySequence>
#include <qt_windows.h>

#include <functional>
#include <utility>

class WindowsShortcut final : public QAbstractNativeEventFilter
{
public:
    explicit WindowsShortcut(std::function<void()> activated)
        : m_activated(std::move(activated))
    {
        QCoreApplication::instance()->installNativeEventFilter(this);
    }

    ~WindowsShortcut() override
    {
        unregister();
        QCoreApplication::instance()->removeNativeEventFilter(this);
    }

    QString setShortcut(const QKeySequence &sequence)
    {
        if (sequence == m_shortcut)
            return "saved";

        const UINT key = sequence.isEmpty() ? 0 : virtualKey(sequence[0].key());
        if (!sequence.isEmpty() && !key)
            return "invalid";

        if (sequence.isEmpty()) {
            unregister();
            m_shortcut = QKeySequence();
            return "saved";
        }

        UINT modifiers = MOD_NOREPEAT;
        const auto flags = sequence[0].keyboardModifiers();
        if (flags.testFlag(Qt::ControlModifier))
            modifiers |= MOD_CONTROL;
        if (flags.testFlag(Qt::AltModifier))
            modifiers |= MOD_ALT;
        if (flags.testFlag(Qt::ShiftModifier))
            modifiers |= MOD_SHIFT;
        if (flags.testFlag(Qt::MetaModifier))
            modifiers |= MOD_WIN;

        const int nextId = m_id == 1 ? 2 : 1;
        if (!RegisterHotKey(nullptr, nextId, modifiers, key))
            return GetLastError() == ERROR_HOTKEY_ALREADY_REGISTERED ? "busy" : "failed";

        unregister();
        m_id = nextId;
        m_shortcut = sequence;
        return "saved";
    }

    QString shortcut() const
    {
        return m_shortcut.toString(QKeySequence::PortableText);
    }

    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override
    {
        if (eventType != "windows_dispatcher_MSG" && eventType != "windows_generic_MSG")
            return false;

        const auto *event = static_cast<MSG *>(message);
        if (!m_id || event->message != WM_HOTKEY || event->wParam != static_cast<WPARAM>(m_id))
            return false;

        *result = 0;
        m_activated();
        return true;
    }

private:
    static UINT virtualKey(Qt::Key key)
    {
        if ((key >= Qt::Key_A && key <= Qt::Key_Z) || (key >= Qt::Key_0 && key <= Qt::Key_9))
            return UINT(key);
        if (key >= Qt::Key_F1 && key <= Qt::Key_F24)
            return VK_F1 + (key - Qt::Key_F1);
        return 0;
    }

    void unregister()
    {
        if (m_id) {
            UnregisterHotKey(nullptr, m_id);
            m_id = 0;
        }
    }

    std::function<void()> m_activated;
    QKeySequence m_shortcut;
    int m_id = 0;
};
