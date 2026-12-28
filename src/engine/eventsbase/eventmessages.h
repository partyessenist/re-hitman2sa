#ifndef REH2_EVENTMESSAGES_H
#define REH2_EVENTMESSAGES_H

#include "engine/geomsbase/baseevent.h"

// These event classes own a packed array of name, message id and member function.
// The shared implementation is inferred from the registration loops and folded Command.
// Registering the message table expands in each constructor.
#define REH2_REGISTER_EVENT_MESSAGES(source, line) \
    do { \
        m_messageCount = sizeof(source) / sizeof(source[0]); \
        m_messages = new Message[m_messageCount]; \
        for (int i = 0; i < m_messageCount; ++i) \
        { \
            m_messages[i].name = source[i].name; \
            m_messages[i].handler = source[i].handler; \
            m_messages[i].id = REH2_REGISTER_MESSAGE(m_messages[i].name, line); \
        } \
    } while (0)

template<class Event>
inline int DispatchEventMessage(Event* event, unsigned short command, void* data)
{
    for (int i = 0; i < event->m_messageCount; ++i)
    {
        if (event->m_messages[i].id == command)
            return (event->*event->m_messages[i].handler)(data);
    }
    return 0;
}

#endif
