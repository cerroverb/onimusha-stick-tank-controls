#include "../stick_as_dpad.h"

/* Onimusha 3 gets the pad from OnimushaEnhanced's ONI3HD.dll, which calls only these two functions of xinput1_3.dll. */

static DWORD (WINAPI *system_get_state)(DWORD, XINPUT_STATE *);
static DWORD (WINAPI *system_set_state)(DWORD, XINPUT_VIBRATION *);

DWORD WINAPI StickAsDpadGetState(DWORD user, XINPUT_STATE *state)
{
    DWORD status = system_get_state(user, state);
    if (status == ERROR_SUCCESS)
        report_stick_as_dpad(state);
    return status;
}

DWORD WINAPI ForwardSetState(DWORD user, XINPUT_VIBRATION *vibration)
{
    return system_set_state(user, vibration);
}

static BOOL load_system_xinput(void)
{
    wchar_t path[MAX_PATH];
    HMODULE module;
    UINT end = GetSystemDirectoryW(path, MAX_PATH);

    if (!end || end + ARRAYSIZE(L"\\xinput1_3.dll") > MAX_PATH)
        return FALSE;
    wcscpy(path + end, L"\\xinput1_3.dll");
    module = LoadLibraryW(path);
    if (!module)
        return FALSE;
    system_get_state = (void *)GetProcAddress(module, "XInputGetState");
    system_set_state = (void *)GetProcAddress(module, "XInputSetState");
    return system_get_state && system_set_state;
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved)
{
    (void)self;
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH)
        return load_system_xinput();
    return TRUE;
}
