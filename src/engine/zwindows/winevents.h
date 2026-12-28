#ifndef REH2_WINEVENTS_H
#define REH2_WINEVENTS_H

#include "engine/ref.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/zwindows/interface.h"

// Provisional member names, with the two payload words at +8 and +12.
union _evdata
{
    unsigned int value;
    float coordinate;

    _evdata() {}
    _evdata(float v) : coordinate(v) {}
    _evdata(unsigned int v) : value(v) {}
    _evdata(const _evdata& other) : value(other.value) {}
};

// Message values are verified, enumerator names provisional.
enum ZWM_MESSAGE
{
    ZWM_COMMAND = 1,
    ZWM_MOUSE_MOVE = 2,
    ZWM_KEY_DOWN = 4,
    ZWM_KEY_PRESS = 8,
    ZWM_KEY_UP = 16,
    ZWM_CLICK = 0x80,
    ZWM_FOCUS_RECEIVED = 0x20,
    ZWM_FOCUS_LOST = 0x40,
    ZWM_SLIDER_CHANGE = 0x10000,
    ZWM_SCROLLBAR_CHANGE = 0x80000,
    ZWM_STATE_CHANGED = 0x200000,
    ZWM_FOCUS_CHANGED = 0x100000,
    ZWM_WINDOW_OPEN = 0x100,
    ZWM_WINDOW_CLOSE = 0x200
};

struct ZWMEVENT
{
    // Geometry command used to dispatch this payload to groups and events.
    enum { Command = 0x8000 };
    enum { SubscriberOnlyThreshold = 0x10000 };

    REF sender;
    ZWM_MESSAGE message;
    _evdata first;
    _evdata second;
    bool handled;

    float X() const { return first.coordinate; }
    float Y() const { return second.coordinate; }

    unsigned int First() const { return first.value; }
    unsigned int Second() const { return second.value; }
};

template<class T>
class CWinEvent : public CBaseEvent<T>
{
public:
    virtual void Init(T*, DBREAD&) {}

    virtual int Command(unsigned short message, void* data)
    {
        if (message == ZWMEVENT::Command)
        {
            ZWMEVENT* event = static_cast<ZWMEVENT*>(data);
            if (WndMessage(event))
                event->handled = true;
        }
        return 0;
    }

    virtual ZWINDOWS* GetSystem() const { return m_geom->GetSystem(); }
    virtual bool WndMessage(ZWMEVENT* event);
    virtual bool OnCommand(unsigned int) { return false; }
    virtual bool OnMouseMove(float*) { return false; }
    virtual bool OnKeyUp(unsigned int) { return false; }
    virtual bool OnKeyDown(unsigned int) { return false; }
    virtual bool OnKeyPress(unsigned int) { return false; }
    virtual bool OnFocusReceived(unsigned int) { return false; }
    virtual bool OnFocusLost(unsigned int) { return false; }
    virtual bool OnClick(float, float) { return false; }
    virtual bool OnWindowOpen(unsigned int, bool) { return false; }
    virtual bool OnWindowClose(unsigned int, bool) { return false; }
    virtual bool OnSliderChange(unsigned int, unsigned int) { return false; }
    virtual bool OnFocusChanged(unsigned int, unsigned int) { return false; }
};

template<class T>
bool CWinEvent<T>::WndMessage(ZWMEVENT* event)
{
    switch (event->message)
    {
    case ZWM_COMMAND:
        return OnCommand(event->First());
    case ZWM_MOUSE_MOVE:
        {
            float point[2];
            point[0] = event->X();
            point[1] = event->Y();
            return OnMouseMove(point);
        }
    case ZWM_KEY_DOWN:
        return OnKeyDown(event->First()) || OnKeyPress(event->First());
    case ZWM_KEY_PRESS:
        return OnKeyPress(event->First());
    case ZWM_KEY_UP:
        return OnKeyUp(event->First());
    case ZWM_FOCUS_RECEIVED:
        return OnFocusReceived(event->First());
    case ZWM_FOCUS_LOST:
        return OnFocusLost(event->First());
    case ZWM_CLICK:
        return OnClick(event->X(), event->Y());
    case ZWM_WINDOW_OPEN:
        return OnWindowOpen(event->First(), event->second.value != 0);
    case ZWM_WINDOW_CLOSE:
        return OnWindowClose(event->First(), event->second.value != 0);
    case ZWM_SLIDER_CHANGE:
        return OnSliderChange(event->First(), event->Second());
    case ZWM_FOCUS_CHANGED:
        return OnFocusChanged(event->First(), event->Second());
    }
    return false;
}

#endif
