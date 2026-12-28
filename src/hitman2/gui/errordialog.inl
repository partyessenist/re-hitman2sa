// Both error dialog overrides fold at 0x558840.
static inline bool ErrorDialogCommand(CMenuWindow* menu, unsigned int command)
{
    if (command == 100)
        menu->GetSystem()->PopWindow();
    return false;
}
