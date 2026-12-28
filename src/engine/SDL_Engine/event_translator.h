#ifndef REH2_EVENT_TRANSLATOR_H
#define REH2_EVENT_TRANSLATOR_H

class ScriptEvent_t;
class ScriptEventFactory_t;

class ScriptEventTranslator_t
{
public:
    virtual ScriptEvent_t* handleEventTranslation(ScriptEventFactory_t*, const char*, void*) = 0;
};

#define DECLARE_EVENT_TRANSLATOR(Owner) \
    class Owner : public ScriptEventTranslator_t \
    { \
    public: \
        virtual ScriptEvent_t* handleEventTranslation(ScriptEventFactory_t*, const char*, void*); \
    }

#endif
