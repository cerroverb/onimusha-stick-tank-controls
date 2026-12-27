#include <windows.h>
#include <xinput.h>
#include <math.h>

/* The game uses tank controls for the d-pad only, so the left stick is reported as d-pad presses. */

static HMODULE next;
static DWORD (WINAPI *next_get_state)(DWORD, XINPUT_STATE *);
static DWORD (WINAPI *next_set_state)(DWORD, XINPUT_VIBRATION *);
static DWORD (WINAPI *next_get_capabilities)(DWORD, DWORD, XINPUT_CAPABILITIES *);
static DWORD (WINAPI *next_get_audio_guids)(DWORD, GUID *, GUID *);

/* Another XINPUT9_1_0 mod can sit behind this one under this name. */
static const wchar_t CHAINED_MOD[] = L"XINPUT9_1_0_next.dll";

static BOOL load_next(HMODULE self)
{
    wchar_t path[MAX_PATH];
    DWORD length = GetModuleFileNameW(self, path, MAX_PATH);
    wchar_t *name = wcsrchr(path, L'\\');
    if (length && length < MAX_PATH && name && (name - path) + 1 + ARRAYSIZE(CHAINED_MOD) <= MAX_PATH) {
        wcscpy(name + 1, CHAINED_MOD);
        next = LoadLibraryW(path);
    }
    if (!next) {
        UINT end = GetSystemDirectoryW(path, MAX_PATH);
        if (!end || end + ARRAYSIZE(L"\\XINPUT9_1_0.dll") > MAX_PATH)
            return FALSE;
        wcscpy(path + end, L"\\XINPUT9_1_0.dll");
        next = LoadLibraryW(path);
    }
    if (!next)
        return FALSE;
    next_get_state = (void *)GetProcAddress(next, "XInputGetState");
    next_set_state = (void *)GetProcAddress(next, "XInputSetState");
    next_get_capabilities = (void *)GetProcAddress(next, "XInputGetCapabilities");
    next_get_audio_guids = (void *)GetProcAddress(next, "XInputGetDSoundAudioDeviceGuids");
    return next_get_state && next_set_state && next_get_capabilities && next_get_audio_guids;
}

static WORD dpad_from_stick(SHORT x, SHORT y)
{
    static const WORD SECTORS[8] = {
        XINPUT_GAMEPAD_DPAD_RIGHT,
        XINPUT_GAMEPAD_DPAD_RIGHT | XINPUT_GAMEPAD_DPAD_UP,
        XINPUT_GAMEPAD_DPAD_UP,
        XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_DPAD_LEFT,
        XINPUT_GAMEPAD_DPAD_LEFT,
        XINPUT_GAMEPAD_DPAD_LEFT | XINPUT_GAMEPAD_DPAD_DOWN,
        XINPUT_GAMEPAD_DPAD_DOWN,
        XINPUT_GAMEPAD_DPAD_DOWN | XINPUT_GAMEPAD_DPAD_RIGHT,
    };
    const double PI = 3.14159265358979323846;
    double fx = x, fy = y;

    if (fx * fx + fy * fy <= (double)XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE * XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)
        return 0;
    return SECTORS[(int)floor(atan2(fy, fx) / (PI / 4) + 8.5) % 8];
}

/* The game reads the pad from the system xinput1_4.dll, not through XINPUT9_1_0, so that DLL's export is pointed here. */
static DWORD (WINAPI *system_get_state)(DWORD, XINPUT_STATE *);

static DWORD WINAPI get_state_with_stick_as_dpad(DWORD user, XINPUT_STATE *state)
{
    DWORD status = system_get_state(user, state);
    if (status == ERROR_SUCCESS) {
        state->Gamepad.wButtons |= dpad_from_stick(state->Gamepad.sThumbLX, state->Gamepad.sThumbLY);
        state->Gamepad.sThumbLX = 0;
        state->Gamepad.sThumbLY = 0;
    }
    return status;
}

/* An export entry is a 32-bit offset from its module, so it needs a jump placed within reach of xinput1_4.dll. */
static BYTE *jump_near(BYTE *module, DWORD module_size, void *destination)
{
    const SIZE_T GRANULARITY = 0x10000, REACH = 0x40000000;
    BYTE code[12] = { 0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE0 };
    BYTE *address = module + ((module_size + GRANULARITY - 1) & ~(GRANULARITY - 1));
    BYTE *jump = NULL;

    for (; !jump && address < module + REACH; address += GRANULARITY)
        jump = VirtualAlloc(address, sizeof code, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (jump) {
        memcpy(code + 2, &destination, sizeof destination);
        memcpy(jump, code, sizeof code);
    }
    return jump;
}

static BOOL redirect_system_get_state(void)
{
    wchar_t path[MAX_PATH];
    BYTE *module, *jump;
    IMAGE_NT_HEADERS *headers;
    IMAGE_EXPORT_DIRECTORY *exports;
    DWORD *names, *functions, protection, i;
    WORD *ordinals;
    UINT end = GetSystemDirectoryW(path, MAX_PATH);

    if (!end || end + ARRAYSIZE(L"\\xinput1_4.dll") > MAX_PATH)
        return FALSE;
    wcscpy(path + end, L"\\xinput1_4.dll");
    module = (BYTE *)LoadLibraryW(path);
    if (!module)
        return FALSE;
    system_get_state = (void *)GetProcAddress((HMODULE)module, "XInputGetState");
    headers = (IMAGE_NT_HEADERS *)(module + ((IMAGE_DOS_HEADER *)module)->e_lfanew);
    exports = (IMAGE_EXPORT_DIRECTORY *)(module + headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress);
    names = (DWORD *)(module + exports->AddressOfNames);
    ordinals = (WORD *)(module + exports->AddressOfNameOrdinals);
    functions = (DWORD *)(module + exports->AddressOfFunctions);
    for (i = 0; i < exports->NumberOfNames; ++i) {
        if (strcmp((char *)(module + names[i]), "XInputGetState"))
            continue;
        jump = jump_near(module, headers->OptionalHeader.SizeOfImage, (void *)get_state_with_stick_as_dpad);
        if (!jump || !VirtualProtect(&functions[ordinals[i]], sizeof(DWORD), PAGE_READWRITE, &protection))
            return FALSE;
        functions[ordinals[i]] = (DWORD)(jump - module);
        VirtualProtect(&functions[ordinals[i]], sizeof(DWORD), protection, &protection);
        return TRUE;
    }
    return FALSE;
}

DWORD WINAPI XInputGetState(DWORD user, XINPUT_STATE *state)
{
    return next_get_state(user, state);
}

DWORD WINAPI XInputSetState(DWORD user, XINPUT_VIBRATION *vibration)
{
    return next_set_state(user, vibration);
}

DWORD WINAPI XInputGetCapabilities(DWORD user, DWORD flags, XINPUT_CAPABILITIES *capabilities)
{
    return next_get_capabilities(user, flags, capabilities);
}

DWORD WINAPI XInputGetDSoundAudioDeviceGuids(DWORD user, GUID *render, GUID *capture)
{
    return next_get_audio_guids(user, render, capture);
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved)
{
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH)
        return load_next(self) && redirect_system_get_state();
    return TRUE;
}
