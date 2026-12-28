#include "engine/zwindows/winsys.h"
#include "engine/geomsbase/eventtype.h"
#include "engine/system/actionmapdefinition.h"
#include "engine/zstdlib/zmath.h"
#include "engine/system/cconfiguration.h"
#include "engine/zstdlib/consolecommand.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include <string.h>
#include "engine/zwindows/zcontrol.h"
#include "engine/zwindows/zwindow.h"
#include "engine/zwindows/wingfx.h"
#include "engine/geomsbase/zcamera_render_inline.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#pragma pack(push, 1)
struct SWinSubscriber
{
    REF groupRef;
    unsigned int messages, value;
    bool filter;

    static SWinSubscriber* FromEntry(REF* item)
    {
        return reinterpret_cast<SWinSubscriber*>(item + 1);
    }

    bool Matches(const ZWMEVENT& event) const
    {
        return (messages & event.message) && Matches(event.first);
    }

    bool Matches(const _evdata& first) const
    {
        return !filter || value == first.value;
    }
};
#pragma pack(pop)

SInputActionDefinition ZActionMapActionsZWINDOWSKEYS[] =
{
    { "ZW_DOWN", ActionActivation::Hold, "K_DOWN", "0", 0, 0, 0 },
    { "ZW_UP", ActionActivation::Hold, "K_UP", "0", 0, 0, 0 },
    { "ZW_LEFT", ActionActivation::Hold, "K_LEFT", "0", 0, 0, 0 },
    { "ZW_RIGHT", ActionActivation::Hold, "K_RIGHT", "0", 0, 0, 0 },
    { "ZW_SELECT", ActionActivation::Hold, "K_RETURN", "0", 0, 0, 0 },
    { "ZW_CANCEL", ActionActivation::Tap, "K_ESCAPE", "0", 0, 0, 0 },
    { 0 }
};
REH2_ACTION_MAP(ZWINDOWSKEYS, false)

__declspec(dllexport) ZGEOMCLASSINFO ZWINDOWS_ClassInfo("ZWINDOWS", sizeof(ZWINDOWS), "ZWINGROUP", ZWINDOWS::TypeID, 0, 0,
    ZGEOMAllocator<ZWINDOWS>::AllocOne);

ZWINDOWS::ZWINDOWS(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZWINGROUP(info, name, base), m_subscribers(32, 4), m_windows(8, 0),
      m_cameras(4, 0), m_windowChanged(false)
{
    m_actionsEnabled = true;
    m_handler = 0;
    m_widthScale = 1.0f;
    m_show2d = new CConsoleCommandVar("Show2d", "When clear, all 2d objects are hidden", &m_cameraCommand);
    g_pSysInterface->RegisterCommand(m_show2d);
    SetSceneGeomRef("rWindows", this);
}

ZWINDOWS::~ZWINDOWS()
{
    g_pSysInterface->m_actions->RemoveActionMap("ZWINDOWSKEYS");
    g_pSysInterface->m_engine->GetSceneCom()->RemoveVal("rWindows", 0);
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_show2d);
    delete m_show2d;
}

void ZWINDOWS::CopyDataBlock(DBLK* block)
{
    ZWINGROUP::CopyDataBlock(block);
    REF camera, handler;
    block->Get(&camera, 1);
    m_camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(camera));
    AddCamera(m_camera);
    block->Get(&m_mouseRef, 1);
    block->Get(&handler, 1);
    m_handler = static_cast<ZWinGfxHandler*>(g_pSysInterface->m_engine->GeomRefToPtr(handler));
    int use, clear;
    block->Get(&use, 1);
    m_useZBuffer = use != 0;
    m_clearScreen = false;
    if (block->GetType() == DataTag::Long)
    {
        block->Get(&clear, 1);
        m_clearScreen = clear != 0;
    }
    block->NextBlock();
}

static inline void SaveWindowRefs(ZSaveGame* save, LINKREFTAB* table)
{
    if (table)
    {
        RefRun run;
        REH2_FOR_EACH_REF(table, run, ref)
            *save << ref;
    }
}

bool ZWINDOWS::Save(ZSaveGame* save)
{
    ZGROUP::Save(save);
    REF camera = g_pSysInterface->m_engine->GeomPtrToRef(m_camera);
    REF handler = g_pSysInterface->m_engine->GeomPtrToRef(m_handler);
    *save << camera;
    *save << m_mouseRef;
    *save << handler;
    *save << m_useZBuffer;
    *save << m_clearScreen;
    *save << m_mouseVisible;
    *save << m_mouseSpeed;
    *save << m_cameras.Count();
    SaveWindowRefs(save, &m_cameras);
    *save << m_windows.Count();
    SaveWindowRefs(save, &m_windows);

    *save << m_subscribers.Count();
    LINKSORTREFTAB* table = &m_subscribers;
    if (table)
    {
        RefRun run;
        REH2_FOR_EACH_REF_PTR(table, run, item)
        {
            *save << *item;
            *save << table->GetSort(item);
            save->Add(SWinSubscriber::FromEntry(item), sizeof(SWinSubscriber));
        }
    }
    return true;
}

bool ZWINDOWS::Load(ZLoadGame* load)
{
    if (!ZGROUP::Load(load))
        return false;
    REF camera, handler;
    *load >> camera;
    *load >> m_mouseRef;
    *load >> handler;
    *load >> m_useZBuffer;
    *load >> m_clearScreen;
    *load >> m_mouseVisible;
    *load >> m_mouseSpeed;
    m_camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(camera));
    m_handler = static_cast<ZWinGfxHandler*>(g_pSysInterface->m_engine->GeomRefToPtr(handler));
    m_cameras.Clear();
    m_windows.Clear();
    m_subscribers.Clear();
    int count;
    REF key;
    *load >> count;
    for (; count > 0; --count)
    {
        *load >> key;
        m_cameras.Add(key);
    }
    *load >> count;
    for (; count > 0; --count)
    {
        *load >> key;
        m_windows.Add(key);
    }
    *load >> count;
    for (; count > 0; --count)
    {
        float priority;
        *load >> key;
        *load >> priority;
        REF* subscriber = m_subscribers.AddSort(key, priority, 0);
        load->Get(subscriber, sizeof(SWinSubscriber));
    }
    LoadInit();
    return true;
}

void ZWINDOWS::LoadInit()
{
    m_groupControl |= ZGROUP::SkipParentTraversal;
    SetUseZBuffer(m_useZBuffer);
    m_groupControl |= ZGROUP::SkipParentTraversal;
    memset(m_repeat, 0, sizeof(m_repeat));
    m_wasDown = false;
    m_unknown_05f1 = false;
    m_cameraCommand = -1;
    m_pos[0] = 0;
    m_pos[1] = 0;
    m_lastInput[0] = 0;
    m_lastInput[1] = 0;
    m_delta[0] = 0;
    m_delta[1] = 0;
    m_hover = 0;
    m_pressed = 0;
    m_focused = 0;
    m_lastPos[0] = 0;
    m_lastPos[1] = 0;
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapZWINDOWSKEYSInstance, "ZWINDOWSKEYS", 0);
}

ZWinGfxHandler* ZWINDOWS::GetGfxHandler() const
{
    return m_handler;
}

void ZWINDOWS::SetGfxHandler(ZWinGfxHandler* handler)
{
    delete m_handler;
    m_handler = handler;
}

void ZWINDOWS::CopyData(const ZGEOM* source)
{
    ZWINGROUP::CopyData(source);
}

ZGEOM* ZWINDOWS::Duplicate(ZGROUP* parent, DBLK* block, char* name, char* type, bool recursive)
{
    return ZGROUP::Duplicate(parent, block, name, type, recursive);
}

void ZWINDOWS::ClassInit()
{
    LoadInit();
    ZWINGROUP::ClassInit();
    EnableClassCall(EventType::FrameUpdate | RoutCase::UpdateWhenPaused, 0);
    m_camera->SetCameraRoot(g_pSysInterface->m_engine->GeomPtrToRef(this));
    m_camera->m_flags |= ZCAMERA::IgnoreGates | ZCAMERA::SkipPlaneCulling;
    m_groupControl |= ZGROUP::SkipParentTraversal;
    CConfiguration* config = g_pSysInterface->GetConfiguration();
    SetMouseSpeed(config->GetMouseSpeed());
    SetShowMouse(config->GetUseMouse());
}

void ZWINDOWS::SetUseZBuffer(bool use)
{
    if (m_clearScreen)
        m_camera->m_clearMode = ZCAMERA::ClearScene;
    else
        m_camera->m_clearMode = ZCAMERA::PreserveColor;
    if (use && !m_clearScreen)
        m_camera->m_flags |= ZCAMERA::SkipClear;
    else
        m_camera->m_flags &= ~ZCAMERA::SkipClear;
}

bool ZWINDOWS::SetClearScreen(bool clear)
{
    bool old = m_clearScreen;
    m_clearScreen = clear;
    SetUseZBuffer(m_useZBuffer);
    return old;
}

bool ZWINDOWS::Notify(ZWMEVENT* event, ZWINGROUP* group)
{
    if (!group)
        return false;
    event->handled = false;
    event->sender = g_pSysInterface->m_engine->GeomPtrToRef(group);
    while (!event->handled && group)
    {
        SendCommand(group, ZWMEVENT::Command, event);
        group = static_cast<ZWINGROUP*>(group->Parent());
        if (!group->IsDerivedFrom(ZWINGROUP::TypeID))
            group = 0;
    }
    return event->handled;
}

bool ZWINDOWS::Notify(ZWM_MESSAGE message, _evdata first, _evdata second, ZWINGROUP* group)
{
    ZWMEVENT event;
    event.message = message;
    event.first = first;
    event.second = second;
    bool handled = NotifySubscribers(&event);
    if (group && message < ZWMEVENT::SubscriberOnlyThreshold)
        return handled || Notify(&event, group);
    return handled;
}

bool ZWINDOWS::NotifySubscribers(ZWMEVENT* event)
{
    // Collect matches before dispatch. A callback can change the subscriber list.
    SWinSubscriber pending[64];
    int count = 0;
    REFTAB* subscribers = &m_subscribers;
    if (subscribers)
    {
        RefRun run;
        REH2_FOR_EACH_REF_PTR(subscribers, run, item)
        {
            const SWinSubscriber* sub = SWinSubscriber::FromEntry(item);
            if (sub->Matches(*event))
                pending[count++] = *sub;
        }
    }
    for (int i = 0; i < count; ++i)
    {
        SendCommand(pending[i].groupRef, ZWMEVENT::Command, event);
        if (event->handled)
            return true;
    }
    return false;
}

void ZWINDOWS::CheckCommands()
{
    if (m_cameraCommand != -1.0f)
    {
        if (m_cameraCommand != 0)
            m_camera->ActivateCam();
        else
            m_camera->DeactivateCam();
        m_cameraCommand = -1.0f;
    }
}

inline bool wcheckkey(int key)
{
    // Windows checks the first name only. The PS2 helper tests both names.
    static const char* aszActionNames[ZWK_COUNT - ZWK_FIRST][2] =
    {
        { "ZW_DOWN", "ZW_DOWN2" },
        { "ZW_UP", "ZW_UP2" },
        { "ZW_LEFT", "ZW_LEFT2" },
        { "ZW_RIGHT", "ZW_RIGHT2" },
        { "ZW_SELECT", "ZW_SELECT2" },
        { "ZW_CANCEL", "ZW_CANCEL2" }
    };
    if (key < ZWK_FIRST)
        return g_pSysInterface->m_keys[key].flags.bKeyDown;
    if (key < ZWK_COUNT)
        return g_pSysInterface->m_actions->CheckAction(aszActionNames[key - ZWK_FIRST][0], 0);
    return false;
}

void ZWINDOWS::ClassFrameUpdate()
{
    CheckCommands();
    KeyBoardCheck();
    if (!m_mouseVisible)
        return;

    ZCONTROL* pressed = static_cast<ZCONTROL*>(g_pSysInterface->m_engine->GeomRefToPtr(m_pressed));
    ZCONTROL* hover = static_cast<ZCONTROL*>(g_pSysInterface->m_engine->GeomRefToPtr(m_hover));
    if (pressed)
        Notify(ZWM_MOUSE_MOVE, m_pos[0], m_pos[1], pressed);
    bool down = wcheckkey(VK_LBUTTON);
    ZCONTROL* current = 0;
    REF ref = UpdateMouse();
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    m_hitRef = 0;
    if (geom && geom->Parent())
    {
        ZGEOM* parent = geom->Parent();
        if (parent->IsDerivedFrom(ZCONTROL::TypeID))
        {
            current = static_cast<ZCONTROL*>(parent);
            m_hitRef = ref;
        }
    }

    if (down)
    {
        if (current)
        {
            if (!pressed && !m_wasDown)
            {
                current->Push(true);
                m_pressed = g_pSysInterface->m_engine->GeomPtrToRef(current);
            }
            else
            {
                if (pressed == current)
                    current->Push(false);
                if (hover != pressed && pressed)
                    pressed->MouseLeave();
            }
        }
        else
        {
            if (pressed)
                pressed->MouseLeave();
            m_hover = 0;
        }
        m_wasDown = true;
    }
    else
    {
        if (current)
        {
            if (current != hover)
            {
                current->MouseEnter(false);
                if (hover)
                    hover->MouseLeave();
            }
            else if (current == pressed)
            {
                current->Release();
                current->MouseEnter(true);
                m_pressed = 0;
                pressed = 0;
                // A click handler can remove its control. Resolve it again after dispatch.
                REF clicked = g_pSysInterface->m_engine->GeomPtrToRef(current);
                Notify(ZWM_CLICK, m_pos[0], m_pos[1], current);
                current = static_cast<ZCONTROL*>(g_pSysInterface->m_engine->GeomRefToPtr(clicked));
            }
            if (current)
                m_hover = g_pSysInterface->m_engine->GeomPtrToRef(current);
            else
                m_hover = 0;
        }
        else if (hover)
        {
            hover->MouseLeave();
            m_hover = 0;
        }
        if (pressed)
            pressed->MouseLeave();
        m_pressed = 0;
        m_wasDown = false;
    }
}

void ZWINDOWS::KeyBoardCheck()
{
    float dt = g_pSysInterface->m_displayDelta;
    for (int i = 0; i < ZWK_COUNT; ++i)
    {
        if (wcheckkey(i))
        {
            if (m_repeat[i] == 0)
                Notify(ZWM_KEY_DOWN, (unsigned int)i, 0u, m_focused);
            else if (m_repeat[i] > 0.7f)
            {
                m_repeat[i] -= 0.06f;
                Notify(ZWM_KEY_PRESS, (unsigned int)i, 0u, m_focused);
            }
            m_repeat[i] += dt;
        }
        else if (m_repeat[i] != 0)
        {
            Notify(ZWM_KEY_UP, (unsigned int)i, 0u, m_focused);
            m_repeat[i] = 0;
        }
    }
}

void ZWINDOWS::SetShowMouse(bool show)
{
    ZGEOM* mouse = g_pSysInterface->m_engine->GeomRefToPtr(m_mouseRef);
    if (mouse)
    {
        m_mouseVisible = show;
        mouse->Hide(!show);
    }
}

void ZWINDOWS::SetMousePosition(float* pos)
{
    g_pSysInterface->m_mousePosition[0] = g_pSysInterface->m_displayWidth / pos[0];
    g_pSysInterface->m_mousePosition[1] = g_pSysInterface->m_displayHeight / pos[1];
    SetMousePos(pos);
}

void ZWINDOWS::GetMousePos(float (&pos)[2])
{
    pos[0] = m_pos[0];
    pos[1] = m_pos[1];
}

// The windows and camera stacks both test run.link after each read.
static inline REF BeginReverseRun(LINKREFTAB* table, RefRun& run)
{
    table->RunInitPrevRef(&run);
    return table->RunPrevRef(&run);
}

REF ZWINDOWS::SetMousePos(float* pos)
{
    float width = (float)g_pSysInterface->m_displayWidth;
    float height = (float)g_pSysInterface->m_displayHeight;
    m_pos[0] = pos[0];
    m_pos[1] = pos[1];
    if (m_pos[0] > width)
        m_pos[0] = width;
    if (m_pos[1] > height)
        m_pos[1] = height;
    if (m_pos[0] < 0)
        m_pos[0] = 0;
    if (m_pos[1] < 0)
        m_pos[1] = 0;

    float point[2];
    point[0] = m_pos[0];
    point[1] = m_pos[1];
    ZGEOM* mouse = g_pSysInterface->m_engine->GeomRefToPtr(m_mouseRef);
    if (point[0] != m_lastPos[0] || point[1] != m_lastPos[1])
    {
        m_lastPos[0] = point[0];
        m_lastPos[1] = point[1];
        float cursor[3], size[3];
        point[0] += 0.5f;
        point[1] += 0.5f;
        cursor[0] = point[0];
        cursor[1] = point[1];
        // Both platforms read the size here. Windows clamps at four pixels.
        if (mouse)
            mouse->m_pBaseGeom->GetSize(size);
        else
        {
            size[0] = 0;
            size[1] = 0;
            size[2] = 0;
        }
        if (cursor[0] > width - 4)
            cursor[0] = width - 4;
        if (cursor[1] > height - 4)
            cursor[1] = height - 4;
        cursor[2] = 1;
        cursor[0] = float_floor(cursor[0]);
        cursor[1] = float_floor(cursor[1]);
        if (mouse)
            mouse->SetPos(cursor);
        point[0] = m_lastPos[0];
        point[1] = m_lastPos[1];
    }

    REF ref = 0;
    if (mouse)
    {
        LINKREFTAB* cameras = &m_cameras;
        if (cameras)
        {
            RefRun run;
            for (REF id = BeginReverseRun(cameras, run); run.link; id = cameras->RunPrevRef(&run))
            {
                ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(id));
                float viewport[4];
                camera->GetViewport(viewport);
                if (viewport[0] * g_pSysInterface->m_displayWidth > point[0] ||
                    (viewport[0] + viewport[2]) * g_pSysInterface->m_displayWidth < point[0] ||
                    (1 - viewport[1]) * g_pSysInterface->m_displayHeight < point[1] ||
                    point[1] < (1 - viewport[1] - viewport[3]) * g_pSysInterface->m_displayHeight)
                    continue;
                float center[2];
                center[0] = point[0] - viewport[2] * g_pSysInterface->m_displayWidth * 0.5f;
                center[1] = point[1] - viewport[3] * g_pSysInterface->m_displayHeight * 0.5f;
                SMouseColi hit(camera);
                ZWINGROUP* root = static_cast<ZWINGROUP*>(camera->GetCameraRoot());
                float matrix[9], position[3];
                camera->GetRootTM(matrix, position);
                root->GetLocalMatPos(matrix, position);
                vneg(position);
                v2sub(position, center);
                mreset(matrix);
                root->GetMouseColi(&hit, position, matrix);
                if (hit.ref)
                    ref = hit.ref;
            }
        }
    }
    return ref;
}

void ZWINDOWS::AddCamera(ZCAMERA* camera)
{
    REF ref = g_pSysInterface->m_engine->GeomPtrToRef(camera);
    if (!m_cameras.Find(ref))
        m_cameras.AddSort(ref, (float)-camera->m_priority, 0);
}

void ZWINDOWS::RemoveCamera(ZCAMERA* camera)
{
    REF ref = g_pSysInterface->m_engine->GeomPtrToRef(camera);
    m_cameras.RemoveIfExists(ref);
}

void ZWINDOWS::SetMouseSpeed(float speed)
{
    m_mouseSpeed = speed;
}

REF ZWINDOWS::UpdateMouse()
{
    m_delta[0] = g_pSysInterface->m_mousePosition[0] - m_lastInput[0];
    m_delta[1] = g_pSysInterface->m_mousePosition[1] - m_lastInput[1];
    m_lastInput[0] = g_pSysInterface->m_mousePosition[0];
    m_lastInput[1] = g_pSysInterface->m_mousePosition[1];
    v2scalar(m_delta, m_mouseSpeed);
    float pos[2];
    GetMousePos(pos);
    v2add(pos, m_delta);
    if (v2len(m_delta) == 0 && !m_windowChanged)
        return m_hitRef;
    m_windowChanged = false;
    return SetMousePos(pos);
}

void ZWINDOWS::SetFocusedControl(ZWINGROUP* focus)
{
    if (m_focused != focus)
    {
        REF oldRef = g_pSysInterface->m_engine->GeomPtrToRef(m_focused);
        REF newRef = g_pSysInterface->m_engine->GeomPtrToRef(focus);
        Notify(ZWM_FOCUS_LOST, newRef, 0u, m_focused);
        Notify(ZWM_FOCUS_RECEIVED, oldRef, 0u, focus);
        m_focused = focus;
        Notify(ZWM_FOCUS_CHANGED, oldRef, newRef, 0);
    }
}

void ZWINDOWS::ReleaseFocusedControl(ZWINGROUP* focus, bool move)
{
    if (m_focused != focus)
        return;
    if (move && m_focused->IsDerivedFrom(ZCONTROL::TypeID))
    {
        ZCONTROL* next = static_cast<ZCONTROL*>(m_focused)->GetNextFocus(FOCUS_ANY);
        if (next)
        {
            SetFocusedControl(next);
            return;
        }
    }
    Notify(ZWM_FOCUS_LOST, 0u, 0u, m_focused);
    // Both binaries clear the focus before converting it for this notification.
    m_focused = 0;
    Notify(ZWM_FOCUS_CHANGED, g_pSysInterface->m_engine->GeomPtrToRef(m_focused), 0u, 0);
}

static inline ZWINDOW* ResolveWindow(REF ref)
{
    return static_cast<ZWINDOW*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
}

void ZWINDOWS::PushWindow(REF ref)
{
    ZWINDOW* window = ResolveWindow(ref);
    PushWindow(window);
}

void ZWINDOWS::PushWindow(ZWINDOW* window)
{
    LINKREFTAB* windows = &m_windows;
    REF ref = 0;
    if (windows)
    {
        RefRun run;
        for (ref = BeginReverseRun(windows, run); run.link; ref = windows->RunPrevRef(&run))
        {
            ZWINDOW* old = ResolveWindow(ref);
            if (old)
            {
                Notify(ZWM_WINDOW_CLOSE, g_pSysInterface->m_engine->GeomPtrToRef(window), 0u, old);
                break;
            }
            windows->RunDelRef(&run);
        }
    }
    windows->Add(g_pSysInterface->m_engine->GeomPtrToRef(window));
    Notify(ZWM_WINDOW_OPEN, ref, 1u, window);
    m_windowChanged = true;
}

void ZWINDOWS::PopWindow()
{
    LINKREFTAB* windows = &m_windows;
    ZWINDOW* old = 0;
    ZWINDOW* current = 0;
    if (windows)
    {
        RefRun run;
        for (REF ref = BeginReverseRun(windows, run); run.link; ref = windows->RunPrevRef(&run))
        {
            if (old)
            {
                current = ResolveWindow(ref);
                if (current)
                    break;
            }
            else
                old = ResolveWindow(ref);
            windows->RunDelRef(&run);
        }
        if (old)
            Notify(ZWM_WINDOW_CLOSE, g_pSysInterface->m_engine->GeomPtrToRef(current), 1u, old);
        if (current)
            Notify(ZWM_WINDOW_OPEN, g_pSysInterface->m_engine->GeomPtrToRef(old), 0u, current);
    }
    m_windowChanged = true;
}

void ZWINDOWS::EnableActionMap()
{
    if (!m_actionsEnabled)
    {
        g_pSysInterface->m_actions->EnableActions();
        m_actionsEnabled = true;
    }
}

void ZWINDOWS::DisableActionMap()
{
    if (m_actionsEnabled)
    {
        g_pSysInterface->m_actions->DisableActions();
        m_actionsEnabled = false;
    }
}

void ZWINDOWS::SetBackColor(int r, int g, int b)
{
    SetBackColor((((r << 8) | g) << 8) | b);
}

void ZWINDOWS::SetBackColor(int color)
{
    m_camera->SetBackColor(color);
}

int ZWINDOWS::GetKey(unsigned char key) const
{
    return key;
}

void ZWINDOWS::AddSubscriber(unsigned int messages, _evdata data, ZWINGROUP* group, float priority, bool filter)
{
    REF ref = g_pSysInterface->m_engine->GeomPtrToRef(group);
    RemoveSubscriber(messages, data, group);
    SWinSubscriber* sub = (SWinSubscriber*)m_subscribers.AddSort(messages, priority, 0);
    sub->messages = messages;
    sub->filter = filter;
    sub->value = data.value;
    sub->groupRef = ref;
}

void ZWINDOWS::RemoveSubscriber(unsigned int messages, _evdata data, ZWINGROUP* group)
{
    REF ref = g_pSysInterface->m_engine->GeomPtrToRef(group);
    REFTAB* subscribers = &m_subscribers;
    if (subscribers)
    {
        RefRun run;
        REH2_FOR_EACH_REF_PTR(subscribers, run, item)
        {
            SWinSubscriber* sub = SWinSubscriber::FromEntry(item);
            if (sub->groupRef == ref && sub->Matches(data))
            {
                sub->messages &= ~messages;
                if (!sub->messages)
                    subscribers->RunDelRef(&run);
            }
        }
    }
}

class CMouseGroup : public CWinEvent<ZWINGROUP>
{
public:
    virtual void Init(ZWINGROUP*, DBREAD&);
    virtual void Load2();
    void Setup(DBREAD&);
};

__declspec(dllexport) ZROUTCLASSINFO ZWINGROUP_MouseGroup_ClassInfo(
    "ZWINGROUP_MouseGroup", sizeof(CMouseGroup), 0, "MouseGroup", "ZWINGROUP",
    1, EventType::Init | EventType::End,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CMouseGroup>::AllocOne);

void CMouseGroup::Init(ZWINGROUP* group, DBREAD& input)
{
    CWinEvent<ZWINGROUP>::Init(group, input);
    Setup(input);
}

void CMouseGroup::Load2()
{
    Setup(*GetInput());
}

void CMouseGroup::Setup(DBREAD& input)
{
    ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr((unsigned int)input));
    camera->m_flags |= ZCAMERA::SkipClear | ZCAMERA::IgnoreGates | ZCAMERA::SkipPlaneCulling;
    camera->SetCameraRoot(g_pSysInterface->m_engine->GeomPtrToRef(m_geom));
    float viewport[4];
    m_geom->GetSystem()->GetCamera()->GetViewport(viewport);
    camera->SetViewport(viewport);
    AddRenderCamera(g_pSysInterface->m_currentRender, camera);
    camera->ActivateCam();
    m_geom->m_groupControl |= ZGROUP::SkipParentTraversal;
}
