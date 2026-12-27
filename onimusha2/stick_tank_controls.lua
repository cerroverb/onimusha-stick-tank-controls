-- Onimusha 2 uses tank controls for the d-pad only, so the left stick is reported as d-pad presses.

local gamepad = sdk.find_type_definition("via.hid.GamePad")
local button = sdk.find_type_definition("via.hid.GamePadButton")
local UP, DOWN = button:get_field("LUp"):get_data(nil), button:get_field("LDown"):get_data(nil)
local LEFT, RIGHT = button:get_field("LLeft"):get_data(nil), button:get_field("LRight"):get_data(nil)
local SECTORS = { RIGHT, RIGHT | UP, UP, UP | LEFT, LEFT, LEFT | DOWN, DOWN, DOWN | RIGHT }
-- XInput's left thumb deadzone, 7849 of 32767.
local DEADZONE = 0.2395
local CENTER = Vector2f.new(0, 0)
local held_by_stick = {}

local function dpad_from_stick(axis)
    if axis.x * axis.x + axis.y * axis.y <= DEADZONE * DEADZONE then return 0 end
    return SECTORS[math.floor(math.atan(axis.y, axis.x) / (math.pi / 4) + 8.5) % 8 + 1]
end

local function report_stick_as_dpad(device)
    local buttons = device:call("get_Button")
    local stick = dpad_from_stick(device:call("get_RawAxisL")) & ~buttons
    local held = held_by_stick[device:get_address()] or 0
    device:call("set_Button", buttons | stick)
    device:call("set_ButtonDown", device:call("get_ButtonDown") | (stick & ~held))
    device:call("set_ButtonUp", device:call("get_ButtonUp") | (held & ~stick))
    device:call("set_RawAxisL", CENTER)
    device:call("set_AxisL", CENTER)
    held_by_stick[device:get_address()] = stick
end

-- The game reads the pad's own device, menus read the merged one.
re.on_application_entry("UpdateHID", function()
    local pads = sdk.get_native_singleton("via.hid.GamePad")
    local merged = sdk.call_native_func(pads, gamepad, "get_MergedDevice")
    if merged then report_stick_as_dpad(merged) end
    for i = 0, sdk.call_native_func(pads, gamepad, "getConnectingDevicesCount") - 1 do
        report_stick_as_dpad(sdk.call_native_func(pads, gamepad, "getConnectingDevices(System.UInt32)", i))
    end
end)
