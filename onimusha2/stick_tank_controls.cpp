// Onimusha 2 uses tank controls for the d-pad only, so the left stick is reported as d-pad presses.
#include <Windows.h>
#include <cmath>
#include <span>
#include <unordered_map>
#include <reframework/API.hpp>

using reframework::API;

// XInput's left thumb deadzone, 7849 of 32767.
static const float DEADZONE = 0.2395f;

static void* gamepads;
static API::Method *get_merged_device, *get_connecting_devices_count, *get_connecting_devices;
static API::Method *get_button, *set_button, *get_button_down, *set_button_down, *get_button_up, *set_button_up;
static API::Method *get_raw_axis_l, *set_raw_axis_l, *set_axis_l;
static uint32_t sectors[8];
static std::unordered_map<API::ManagedObject*, uint32_t> held_by_stick;

static uint32_t dpad_from_stick(const float* axis) {
    const float PI = 3.14159265f;

    if (axis[0] * axis[0] + axis[1] * axis[1] <= DEADZONE * DEADZONE) {
        return 0;
    }
    return sectors[(int)std::floor(std::atan2(axis[1], axis[0]) / (PI / 4) + 8.5f) % 8];
}

static uint32_t buttons_of(API::Method* getter, API::ManagedObject* device) {
    return getter->invoke(device, std::span<void*>{}).dword;
}

static void set_buttons(API::Method* setter, API::ManagedObject* device, uint32_t buttons) {
    void* args[] = { (void*)(uintptr_t)buttons };
    setter->invoke(device, std::span<void*>{args});
}

static void report_stick_as_dpad(API::ManagedObject* device) {
    float center[4] = {};
    void* center_arg[] = { center };
    const auto buttons = buttons_of(get_button, device);
    const auto raw_axis = get_raw_axis_l->invoke(device, std::span<void*>{});
    const auto stick = dpad_from_stick((const float*)raw_axis.bytes.data()) & ~buttons;
    auto& held = held_by_stick[device];

    set_buttons(set_button, device, buttons | stick);
    set_buttons(set_button_down, device, buttons_of(get_button_down, device) | (stick & ~held));
    set_buttons(set_button_up, device, buttons_of(get_button_up, device) | (held & ~stick));
    set_raw_axis_l->invoke(device, std::span<void*>{center_arg});
    set_axis_l->invoke(device, std::span<void*>{center_arg});
    held = stick;
}

// The game reads the pad's own device, menus read the merged one.
static void on_update_hid() {
    const auto pads = (API::ManagedObject*)gamepads;

    if (const auto merged = (API::ManagedObject*)get_merged_device->invoke(pads, std::span<void*>{}).ptr) {
        report_stick_as_dpad(merged);
    }
    const auto count = get_connecting_devices_count->invoke(pads, std::span<void*>{}).dword;
    for (uint32_t i = 0; i < count; ++i) {
        void* index[] = { (void*)(uintptr_t)i };
        report_stick_as_dpad((API::ManagedObject*)get_connecting_devices->invoke(pads, std::span<void*>{index}).ptr);
    }
}

extern "C" __declspec(dllexport) void reframework_plugin_required_version(REFrameworkPluginVersion* version) {
    version->major = REFRAMEWORK_PLUGIN_VERSION_MAJOR;
    version->minor = REFRAMEWORK_PLUGIN_VERSION_MINOR;
    version->patch = REFRAMEWORK_PLUGIN_VERSION_PATCH;
}

extern "C" __declspec(dllexport) bool reframework_plugin_initialize(const REFrameworkPluginInitializeParam* param) {
    API::initialize(param);
    const auto api = API::get().get();
    const auto tdb = api->tdb();
    const auto button = [&](const char* name) { return tdb->find_field("via.hid.GamePadButton", name)->get_data<uint32_t>(); };
    const auto device = [&](const char* name) { return tdb->find_method("via.hid.GamePadDevice", name); };
    const uint32_t up = button("LUp"), down = button("LDown"), left = button("LLeft"), right = button("LRight");
    const uint32_t clockwise_from_right[8] = { right, right | up, up, up | left, left, left | down, down, down | right };

    memcpy(sectors, clockwise_from_right, sizeof(sectors));
    gamepads = api->get_native_singleton("via.hid.GamePad");
    get_merged_device = tdb->find_method("via.hid.GamePad", "get_MergedDevice");
    get_connecting_devices_count = tdb->find_method("via.hid.GamePad", "getConnectingDevicesCount");
    get_connecting_devices = tdb->find_method("via.hid.GamePad", "getConnectingDevices(System.UInt32)");
    get_button = device("get_Button");
    set_button = device("set_Button");
    get_button_down = device("get_ButtonDown");
    set_button_down = device("set_ButtonDown");
    get_button_up = device("get_ButtonUp");
    set_button_up = device("set_ButtonUp");
    get_raw_axis_l = device("get_RawAxisL");
    set_raw_axis_l = device("set_RawAxisL");
    set_axis_l = device("set_AxisL");
    return param->functions->on_post_application_entry("UpdateHID", on_update_hid);
}
