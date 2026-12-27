#include <windows.h>
#include <xinput.h>
#include <math.h>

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

static void report_stick_as_dpad(XINPUT_STATE *state)
{
    state->Gamepad.wButtons |= dpad_from_stick(state->Gamepad.sThumbLX, state->Gamepad.sThumbLY);
    state->Gamepad.sThumbLX = 0;
    state->Gamepad.sThumbLY = 0;
}
