#ifndef REH2_ZIKLNKOBJACTIONS_H
#define REH2_ZIKLNKOBJACTIONS_H

class ZIKLNKOBJ;
class ZSaveGame;
class ZLoadGame;

class ZLnkAction
{
public:
    explicit ZLnkAction(unsigned int id) : m_actionId(id) {}
    virtual ~ZLnkAction() {}
    virtual unsigned int GetActionId() const;
    virtual bool Execute();
    virtual bool CallBack();
    virtual bool Update();
    virtual void Save(ZSaveGame&) {}
    virtual void Load(ZLoadGame&) {}

private:
    unsigned int m_actionId;
};

class ZActionDispatcher
{
public:
    ZActionDispatcher(ZIKLNKOBJ* owner);
    bool Execute(ZLnkAction* action);
    void Update();
    void CallBack();
    void SetCurrent(ZLnkAction* action);
    void DropAction();
    ZLnkAction* Current() const { return m_current; }

private:
    void RemoveCurrentAction();

    ZLnkAction* m_current;
    ZIKLNKOBJ* m_owner;
};

#endif
