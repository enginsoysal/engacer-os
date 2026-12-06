#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <d3d9.h>

static void check(int condition,unsigned code)
{
    if (!condition) ExitProcess(code);
}

static int same_name(const WCHAR *left,const WCHAR *right)
{
    while (*left && *left == *right) { ++left; ++right; }
    return *left == *right;
}

void entry(void)
{
    IDirect3D9 *api = Direct3DCreate9(D3D_SDK_VERSION);
    check(api != 0, 121);
    HMONITOR monitor = IDirect3D9_GetAdapterMonitor(api, D3DADAPTER_DEFAULT);
    static MONITORINFOEXW monitor_info = {.cbSize = sizeof(monitor_info)};
    check(monitor && GetMonitorInfoW(monitor, (LPMONITORINFO)&monitor_info), 122);
    static DISPLAY_DEVICEW adapter = {.cb = sizeof(adapter)};
    unsigned index = 0;
    for (; index < 64 && EnumDisplayDevicesW(0, index, &adapter, 0); ++index)
        if (same_name(adapter.DeviceName, monitor_info.szDevice)) break;
    check(index < 64 && same_name(adapter.DeviceName, monitor_info.szDevice) &&
          (adapter.StateFlags & DISPLAY_DEVICE_ATTACHED_TO_DESKTOP), 123);
    static DISPLAY_DEVICEW display = {.cb = sizeof(display)};
    check(EnumDisplayDevicesW(adapter.DeviceName, 0, &display, 0) &&
          display.DeviceName[0] && display.DeviceString[0], 124);
    static DEVMODEW mode = {.dmSize = sizeof(mode)};
    check(EnumDisplaySettingsW(adapter.DeviceName, ENUM_CURRENT_SETTINGS, &mode), 125);
    D3DDISPLAYMODE current;
    check(IDirect3D9_GetAdapterDisplayMode(api, 0, &current) == D3D_OK &&
          current.Width == mode.dmPelsWidth && current.Height == mode.dmPelsHeight, 126);
    check(IDirect3D9_GetAdapterModeCount(api, 0, current.Format) > 0 &&
          IDirect3D9_EnumAdapterModes(api, 0, current.Format, 0, &current) == D3D_OK, 127);
    check(IDirect3D9_GetAdapterDisplayMode(api, 0, &current) == D3D_OK &&
          IDirect3D9_CheckDeviceType(api, 0, D3DDEVTYPE_HAL, current.Format,
                                     D3DFMT_UNKNOWN, TRUE) == D3D_OK, 128);
    check(!EnumDisplayDevicesW(0, 0xffffffffu, &display, 0) &&
          IDirect3D9_GetAdapterMonitor(api, 0xffffffffu) == 0, 129);
    IDirect3D9_Release(api);
    static const char message[] = "M14_DISPLAY_INVENTORY_PASS\n";
    DWORD written = 0;
    check(WriteFile(GetStdHandle(STD_ERROR_HANDLE), message, sizeof(message) - 1, &written, 0) &&
          written == sizeof(message) - 1, 130);
    ExitProcess(0);
}
