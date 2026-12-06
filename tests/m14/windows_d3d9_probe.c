/* Render and read back pixels using the Windows SDK's Direct3D 9 ABI. */
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d9.h>

int _fltused;
_Static_assert(sizeof(D3DADAPTER_IDENTIFIER9) == 1104, "x64 adapter identifier ABI");
_Static_assert(sizeof(D3DCAPS9) == 304, "x64 device caps ABI");

typedef struct {
    float x, y, z, rhw;
    DWORD color;
} screen_vertex;

static void check(int condition, unsigned code)
{
    if (!condition) ExitProcess(code);
}

static DWORD pixel(const D3DLOCKED_RECT *rect, unsigned x, unsigned y)
{
    const BYTE *row = (const BYTE *)rect->pBits + y * rect->Pitch;
    return ((const DWORD *)row)[x] & 0x00ffffff;
}

#ifdef D3D9_TEXTURE_PROBE
static IDirect3DTexture9 *check_texture_upload(IDirect3DDevice9 *device)
{
    IDirect3DTexture9 *staging = 0, *destination = 0;
    check(IDirect3DDevice9_CreateTexture(device, 8, 4, 1, 0, D3DFMT_A8R8G8B8,
                                       D3DPOOL_SYSTEMMEM, &staging, 0) == D3D_OK, 90);
    check(IDirect3DDevice9_CreateTexture(device, 8, 4, 0, D3DUSAGE_AUTOGENMIPMAP,
              D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &destination, 0) == D3D_OK, 91);
    D3DSURFACE_DESC desc;
    check(IDirect3DTexture9_GetLevelCount(destination) == 1 &&
          IDirect3DTexture9_GetLevelDesc(destination, 0, &desc) == D3D_OK &&
          desc.Width == 8 && desc.Height == 4 && desc.Format == D3DFMT_A8R8G8B8, 92);
    D3DLOCKED_RECT lock;
#ifdef D3D9_TEXTURE_SURFACE_PROBE
    IDirect3DSurface9 *source_surface = 0, *dest_surface = 0;
    check(IDirect3DTexture9_GetSurfaceLevel(staging, 0, &source_surface) == D3D_OK &&
          IDirect3DTexture9_GetSurfaceLevel(destination, 0, &dest_surface) == D3D_OK, 97);
    check(IDirect3DSurface9_LockRect(source_surface, &lock, 0, 0) == D3D_OK &&
          lock.Pitch >= 8 * 4, 93);
#else
    check(IDirect3DTexture9_LockRect(staging, 0, &lock, 0, 0) == D3D_OK &&
          lock.Pitch >= 8 * 4, 93);
#endif
    for (unsigned y = 0; y < 4; ++y) {
        DWORD *row = (DWORD *)((BYTE *)lock.pBits + y * lock.Pitch);
        for (unsigned x = 0; x < 8; ++x) {
#ifdef D3D9_TEXTURE_SAMPLE_PROBE
            row[x] = 0xff000000u | ((x + 8 * y) * 0x040608u);
#else
            row[x] = 0xff000000u | ((x + 8 * y) * 0x010203u);
#endif
        }
    }
#ifdef D3D9_TEXTURE_SURFACE_PROBE
    check(IDirect3DSurface9_UnlockRect(source_surface) == D3D_OK, 94);
    check(IDirect3DTexture9_LockRect(staging, 0, &lock, 0, D3DLOCK_READONLY) == D3D_OK &&
          ((const DWORD *)lock.pBits)[3] == 0xff030609u, 98);
    check(IDirect3DTexture9_UnlockRect(staging, 0) == D3D_OK, 99);
    check(IDirect3DDevice9_UpdateSurface(device, source_surface, 0, dest_surface, 0)
          == D3D_OK, 100);
    IDirect3DTexture9_Release(staging);
    check(IDirect3DSurface9_LockRect(source_surface, &lock, 0, D3DLOCK_READONLY) == D3D_OK &&
          ((const DWORD *)lock.pBits)[3] == 0xff030609u, 101);
    check(IDirect3DSurface9_UnlockRect(source_surface) == D3D_OK, 102);
    IDirect3DSurface9_Release(source_surface);
    IDirect3DSurface9_Release(dest_surface);
#else
    check(IDirect3DTexture9_UnlockRect(staging, 0) == D3D_OK, 94);
    check(IDirect3DDevice9_UpdateTexture(device, (IDirect3DBaseTexture9 *)staging,
                    (IDirect3DBaseTexture9 *)destination) == D3D_OK, 95);
    IDirect3DTexture9_Release(staging);
#endif
    check(IDirect3DTexture9_GetAutoGenFilterType(destination) == D3DTEXF_LINEAR, 96);
    IDirect3DTexture9_GenerateMipSubLevels(destination);
    return destination;
}
#endif

void entry(void)
{
#ifdef D3D9_VISIBLE_PROBE
    HWND window = CreateWindowExW(0, L"STATIC", L"D3D9 readback fixture", WS_POPUP | WS_VISIBLE,
                                  200, 190, 160, 160, 0, 0, GetModuleHandleW(0), 0);
#else
    HWND window = CreateWindowExW(0, L"STATIC", L"D3D9 readback fixture", WS_POPUP,
                                  0, 0, 64, 64, 0, 0, GetModuleHandleW(0), 0);
#endif
    check(window != 0, 40);
    IDirect3D9 *api = Direct3DCreate9(D3D_SDK_VERSION);
    check(api != 0, 41);
    D3DADAPTER_IDENTIFIER9 adapter;
    D3DCAPS9 caps;
    check(IDirect3D9_GetAdapterIdentifier(api, 0, 0, &adapter) == D3D_OK &&
          adapter.DeviceName[0] && adapter.Description[0], 60);
    check(IDirect3D9_GetAdapterIdentifier(api, IDirect3D9_GetAdapterCount(api), 0,
                                        &adapter) == D3DERR_INVALIDCALL, 61);
    check(IDirect3D9_GetDeviceCaps(api, 0, D3DDEVTYPE_HAL, &caps) == D3D_OK &&
          caps.DeviceType == D3DDEVTYPE_HAL && caps.AdapterOrdinal == 0 &&
          caps.NumSimultaneousRTs >= 1 && caps.MaxPrimitiveCount >= 1, 62);
    D3DPRESENT_PARAMETERS params = {
        .BackBufferWidth = 64, .BackBufferHeight = 64,
        .BackBufferFormat = D3DFMT_X8R8G8B8, .BackBufferCount = 1,
        .SwapEffect = D3DSWAPEFFECT_DISCARD, .hDeviceWindow = window, .Windowed = TRUE,
        .PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE,
    };
#ifdef D3D9_COPY_PROBE
    params.SwapEffect = D3DSWAPEFFECT_COPY;
#endif
#ifdef D3D9_DEPTH_PROBE
    check(IDirect3D9_CheckDeviceFormat(api, 0, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8,
              D3DUSAGE_DEPTHSTENCIL, D3DRTYPE_SURFACE, D3DFMT_D16) == D3D_OK, 68);
    check(IDirect3D9_CheckDepthStencilMatch(api, 0, D3DDEVTYPE_HAL,
              D3DFMT_X8R8G8B8, D3DFMT_X8R8G8B8, D3DFMT_D16) == D3D_OK, 69);
    params.EnableAutoDepthStencil = TRUE;
    params.AutoDepthStencilFormat = D3DFMT_D16;
#endif
#ifdef D3D9_FULLSCREEN_PROBE
    D3DDISPLAYMODE mode;
    check(IDirect3D9_GetAdapterDisplayMode(api, 0, &mode) == D3D_OK, 64);
    check(IDirect3D9_CheckDeviceType(api, 0, D3DDEVTYPE_HAL, mode.Format,
                                   mode.Format, FALSE) == D3D_OK, 65);
    params.BackBufferWidth = mode.Width;
    params.BackBufferHeight = mode.Height;
    params.BackBufferFormat = mode.Format;
    params.Windowed = FALSE;
    Sleep(200);
#endif
    IDirect3DDevice9 *device = 0;
    check(IDirect3D9_CreateDevice(api, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, window,
                                  D3DCREATE_SOFTWARE_VERTEXPROCESSING, &params, &device) == D3D_OK,
          42);
#ifdef D3D9_TEXTURE_BUDGET_PROBE
    const UINT mib = 1024u * 1024u;
    UINT before = IDirect3DDevice9_GetAvailableTextureMem(device);
    check(before >= 4 * mib && before % mib == 0, 130);
    IDirect3DTexture9 *budget_texture = 0;
    check(IDirect3DDevice9_CreateTexture(device, 1024, 1024, 1, 0,
        D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &budget_texture, 0) == D3D_OK, 131);
    UINT during = IDirect3DDevice9_GetAvailableTextureMem(device);
    check(during < before && before - during == 4 * mib, 132);
    IDirect3DTexture9_Release(budget_texture);
    check(IDirect3DDevice9_GetAvailableTextureMem(device) == before, 133);
    static const char budget_ok[] = "M14_D3D9_TEXTURE_BUDGET_PASS\n";
    DWORD budget_written = 0;
    check(WriteFile(GetStdHandle(STD_ERROR_HANDLE), budget_ok, sizeof(budget_ok)-1,
        &budget_written, 0) && budget_written == sizeof(budget_ok)-1, 134);
    ExitProcess(0);
#endif
#ifdef D3D9_CURSOR_PROBE
    IDirect3DSurface9 *cursor = 0;
    check(IDirect3DDevice9_CreateOffscreenPlainSurface(device, 32, 32,
        D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &cursor, 0) == D3D_OK, 135);
    D3DLOCKED_RECT cursor_lock;
    check(IDirect3DSurface9_LockRect(cursor, &cursor_lock, 0, 0) == D3D_OK, 136);
    for (unsigned y = 0; y < 32; ++y) {
        DWORD *row = (DWORD *)((BYTE *)cursor_lock.pBits + y * cursor_lock.Pitch);
        for (unsigned x = 0; x < 32; ++x)
            row[x] = x < 16 && y < 16 ? 0xffff00ffu : 0;
    }
    check(IDirect3DSurface9_UnlockRect(cursor) == D3D_OK, 137);
    check(IDirect3DDevice9_SetCursorProperties(device, 4, 5, cursor) == D3D_OK, 138);
    IDirect3DSurface9_Release(cursor);
#ifdef D3D9_CURSOR_VISIBLE_PROBE
    check(IDirect3DDevice9_Clear(device, 0, 0, D3DCLEAR_TARGET, 0xff112233, 1.0f, 0)
          == D3D_OK, 143);
    check(IDirect3DDevice9_Present(device, 0, 0, 0, 0) == D3D_OK, 144);
    IDirect3DDevice9_SetCursorPosition(device, 300, 240, D3DCURSOR_IMMEDIATE_UPDATE);
#endif
    check(!IDirect3DDevice9_ShowCursor(device, TRUE), 139);
    check(IDirect3DDevice9_ShowCursor(device, TRUE), 140);
#ifdef D3D9_CURSOR_VISIBLE_PROBE
    static const char cursor_shown[] = "M14_D3D9_CURSOR_SHOWN\n";
    DWORD cursor_written = 0;
    Sleep(200);
    check(WriteFile(GetStdHandle(STD_ERROR_HANDLE), cursor_shown, sizeof(cursor_shown)-1,
        &cursor_written, 0) && cursor_written == sizeof(cursor_shown)-1, 145);
    Sleep(1400);
#endif
    check(IDirect3DDevice9_ShowCursor(device, FALSE), 141);
    check(!IDirect3DDevice9_ShowCursor(device, FALSE), 142);
#ifdef D3D9_CURSOR_VISIBLE_PROBE
    static const char cursor_hidden[] = "M14_D3D9_CURSOR_HIDDEN\n";
    Sleep(200);
    check(WriteFile(GetStdHandle(STD_ERROR_HANDLE), cursor_hidden, sizeof(cursor_hidden)-1,
        &cursor_written, 0) && cursor_written == sizeof(cursor_hidden)-1, 146);
    Sleep(1400);
    IDirect3DDevice9_Release(device);
    IDirect3D9_Release(api);
    DestroyWindow(window);
#endif
    ExitProcess(0);
#endif
    D3DCAPS9 device_caps;
    check(IDirect3DDevice9_GetDeviceCaps(device, &device_caps) == D3D_OK &&
          device_caps.DeviceType == caps.DeviceType &&
          device_caps.AdapterOrdinal == caps.AdapterOrdinal &&
          device_caps.NumSimultaneousRTs == caps.NumSimultaneousRTs, 63);
#ifdef D3D9_TEXTURE_PROBE
    IDirect3DTexture9 *uploaded = check_texture_upload(device);
#ifdef D3D9_TEXTURE_SAMPLE_PROBE
    check(IDirect3DDevice9_SetTexture(device, 0, (IDirect3DBaseTexture9 *)uploaded) == D3D_OK, 103);
    check(IDirect3DDevice9_SetTextureStageState(device, 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1)
           == D3D_OK, 104);
    check(IDirect3DDevice9_SetSamplerState(device, 0, D3DSAMP_MIPFILTER, D3DTEXF_POINT)
           == D3D_OK, 105);
#endif
    IDirect3DTexture9_Release(uploaded);
#endif
    check(IDirect3DDevice9_SetRenderState(device, D3DRS_CULLMODE,
#ifdef D3D9_TOPOLOGY_PROBE
                 D3DCULL_CCW
#else
                 D3DCULL_NONE
#endif
          ) == D3D_OK, 43);
#ifdef D3D9_TRANSFORM_PROBE
    check(IDirect3DDevice9_SetRenderState(device, D3DRS_LIGHTING, FALSE) == D3D_OK, 75);
    check(IDirect3DDevice9_SetFVF(device, D3DFVF_XYZ | D3DFVF_DIFFUSE) == D3D_OK, 44);
#elif defined(D3D9_TEXTURE_SAMPLE_PROBE)
    check(IDirect3DDevice9_SetFVF(device, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1)
          == D3D_OK, 44);
#else
    check(IDirect3DDevice9_SetFVF(device, D3DFVF_XYZRHW | D3DFVF_DIFFUSE) == D3D_OK, 44);
#endif
    IDirect3DSurface9 *target = 0, *readback = 0, *wrong_size = 0;
    check(IDirect3DDevice9_GetRenderTarget(device, 0, &target) == D3D_OK, 45);
    check(IDirect3DDevice9_CreateOffscreenPlainSurface(device, params.BackBufferWidth,
                        params.BackBufferHeight, params.BackBufferFormat,
                        D3DPOOL_SYSTEMMEM, &readback, 0) == D3D_OK, 46);
    check(IDirect3DDevice9_CreateOffscreenPlainSurface(device, 32, 32, D3DFMT_X8R8G8B8,
                        D3DPOOL_SYSTEMMEM, &wrong_size, 0) == D3D_OK, 47);
    check(IDirect3DDevice9_GetRenderTargetData(device, target, wrong_size) == D3DERR_INVALIDCALL, 48);
    IDirect3DSurface9_Release(wrong_size);

#ifdef D3D9_ALPHA_PROBE
    screen_vertex alpha_quad[] = {
        {6, 6, 0.5f, 1, 0x80ff0000}, {30, 6, 0.5f, 1, 0x80ff0000},
        {6, 30, 0.5f, 1, 0x80ff0000},
    };
    check(IDirect3DDevice9_SetRenderState(device, D3DRS_ALPHABLENDENABLE, TRUE) == D3D_OK &&
          IDirect3DDevice9_SetRenderState(device, D3DRS_SRCBLEND, D3DBLEND_SRCALPHA) == D3D_OK &&
          IDirect3DDevice9_SetRenderState(device, D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA) == D3D_OK &&
          IDirect3DDevice9_Clear(device, 0, 0, D3DCLEAR_TARGET, 0xff0000ff, 1, 0)
              == D3D_OK, 124);
    check(IDirect3DDevice9_BeginScene(device) == D3D_OK &&
          IDirect3DDevice9_DrawPrimitiveUP(device, D3DPT_TRIANGLELIST, 1, alpha_quad,
                                           sizeof(alpha_quad[0])) == D3D_OK, 125);
    for (unsigned i=0; i<3; ++i) alpha_quad[i].x += 32;
    check(IDirect3DDevice9_SetRenderState(device, D3DRS_ALPHATESTENABLE, TRUE) == D3D_OK &&
          IDirect3DDevice9_SetRenderState(device, D3DRS_ALPHAFUNC, D3DCMP_GREATER) == D3D_OK &&
          IDirect3DDevice9_SetRenderState(device, D3DRS_ALPHAREF, 128) == D3D_OK &&
          IDirect3DDevice9_DrawPrimitiveUP(device, D3DPT_TRIANGLELIST, 1, alpha_quad,
                                           sizeof(alpha_quad[0])) == D3D_OK &&
          IDirect3DDevice9_EndScene(device) == D3D_OK, 126);
    D3DLOCKED_RECT alpha_readback;
    check(IDirect3DDevice9_GetRenderTargetData(device, target, readback) == D3D_OK &&
          IDirect3DSurface9_LockRect(readback, &alpha_readback, 0, D3DLOCK_READONLY)
          == D3D_OK, 127);
    check(pixel(&alpha_readback, 12, 12) == 0x0080007f &&
          pixel(&alpha_readback, 44, 12) == 0x000000ff &&
          pixel(&alpha_readback, 61, 61) == 0x000000ff, 128);
    check(IDirect3DSurface9_UnlockRect(readback) == D3D_OK &&
          IDirect3DDevice9_SetRenderState(device, D3DRS_ALPHATESTENABLE, FALSE) == D3D_OK &&
          IDirect3DDevice9_SetRenderState(device, D3DRS_ALPHABLENDENABLE, FALSE) == D3D_OK, 129);
#endif

#ifdef D3D9_VIEWPORT_PROBE
    D3DVIEWPORT9 full, inset = {.X=16, .Y=16, .Width=16, .Height=16, .MinZ=0, .MaxZ=1};
    check(IDirect3DDevice9_GetViewport(device, &full) == D3D_OK &&
          full.Width == 64 && full.Height == 64, 108);
    check(IDirect3DDevice9_Clear(device, 0, 0, D3DCLEAR_TARGET, 0xff912719, 1, 0)
          == D3D_OK, 109);
    check(IDirect3DDevice9_SetViewport(device, &inset) == D3D_OK, 110);
    D3DVIEWPORT9 current;
    check(IDirect3DDevice9_GetViewport(device, &current) == D3D_OK &&
          current.X == inset.X && current.Width == inset.Width, 111);
    check(IDirect3DDevice9_Clear(device, 0, 0, D3DCLEAR_TARGET, 0xff263c91, 1, 0)
          == D3D_OK, 112);
    check(IDirect3DDevice9_SetRenderState(device, D3DRS_LIGHTING, FALSE) == D3D_OK &&
          IDirect3DDevice9_SetFVF(device, D3DFVF_XYZ | D3DFVF_DIFFUSE) == D3D_OK, 113);
    struct {float x,y,z; DWORD color;} clipped_vertices[] = {
        {-1.0f, 1.0f, 0.5f, 0xff159641},
        { 1.0f, 1.0f, 0.5f, 0xff159641},
        {-1.0f,-1.0f, 0.5f, 0xff159641},
    };
    check(IDirect3DDevice9_BeginScene(device) == D3D_OK &&
          IDirect3DDevice9_DrawPrimitiveUP(device, D3DPT_TRIANGLELIST, 1,
                      clipped_vertices, sizeof(clipped_vertices[0])) == D3D_OK &&
          IDirect3DDevice9_EndScene(device) == D3D_OK, 114);
    D3DLOCKED_RECT viewport_readback;
    check(IDirect3DDevice9_GetRenderTargetData(device, target, readback) == D3D_OK &&
          IDirect3DSurface9_LockRect(readback, &viewport_readback, 0, D3DLOCK_READONLY)
          == D3D_OK, 115);
    check(pixel(&viewport_readback, 18, 18) == 0x00159641 &&
          pixel(&viewport_readback, 30, 30) == 0x00263c91 &&
          pixel(&viewport_readback, 8, 8) == 0x00912719, 116);
    check(IDirect3DSurface9_UnlockRect(readback) == D3D_OK, 117);
#ifdef D3D9_EXTENDED_VIEWPORT_PROBE
    D3DVIEWPORT9 edge = {.X=60, .Y=60, .Width=16, .Height=16, .MinZ=0, .MaxZ=1};
    check(IDirect3DDevice9_SetViewport(device, &edge) == D3D_OK &&
          IDirect3DDevice9_GetViewport(device, &current) == D3D_OK &&
          current.Width == 16 && current.X == 60, 118);
    check(IDirect3DDevice9_Clear(device, 0, 0, D3DCLEAR_TARGET, 0xff26a431, 1, 0)
          == D3D_OK, 119);
    check(IDirect3DDevice9_GetRenderTargetData(device, target, readback) == D3D_OK &&
          IDirect3DSurface9_LockRect(readback, &viewport_readback, 0, D3DLOCK_READONLY)
          == D3D_OK, 120);
    check(pixel(&viewport_readback, 63, 63) == 0x0026a431 &&
          pixel(&viewport_readback, 59, 59) == 0x00912719, 121);
    check(IDirect3DSurface9_UnlockRect(readback) == D3D_OK, 122);
#endif
    check(
          IDirect3DDevice9_SetViewport(device, &full) == D3D_OK &&
          IDirect3DDevice9_SetFVF(device, D3DFVF_XYZRHW | D3DFVF_DIFFUSE) == D3D_OK, 117);
#endif

    for (unsigned frame = 0; frame < 2; ++frame) {
        DWORD background = frame ? 0x00e71c29 : 0x001497ad;
        DWORD foreground = frame ? 0x006be8f9 : 0x00e49b23;
        D3DPRIMITIVETYPE primitive = D3DPT_TRIANGLELIST;
        UINT primitive_count = 1;
#ifdef D3D9_TRANSFORM_PROBE
        typedef struct { float x, y, z; DWORD color; } model_vertex;
        model_vertex vertices[] = {
            { -0.8125f, 0.8125f, 0.5f, 0xff000000 | foreground },
            { -0.0625f, 0.8125f, 0.5f, 0xff000000 | foreground },
            { -0.8125f, 0.0625f, 0.5f, 0xff000000 | foreground },
        };
        D3DMATRIX view = {0}, read_view;
        view._11 = view._22 = view._33 = view._44 = 1.0f;
        view._41 = frame ? 0.75f : 0.0f;
        check(IDirect3DDevice9_SetTransform(device, D3DTS_VIEW, &view) == D3D_OK, 76);
        check(IDirect3DDevice9_GetTransform(device, D3DTS_VIEW, &read_view) == D3D_OK &&
              read_view._41 == view._41, 77);
#elif defined(D3D9_TEXTURE_SAMPLE_PROBE)
        typedef struct { float x, y, z, rhw; DWORD color; float u,v; } textured_vertex;
        float offset = frame ? 24.0f : 0.0f;
        textured_vertex vertices[] = {
            { 6.0f + offset, 6.0f, 0.5f, 1.0f, 0xffffffff, 0.0625f, 0.125f },
            { 30.0f + offset, 6.0f, 0.5f, 1.0f, 0xffffffff, 0.0625f, 0.125f },
            { 6.0f + offset, 30.0f, 0.5f, 1.0f, 0xffffffff, 0.0625f, 0.125f },
#ifdef D3D9_TOPOLOGY_PROBE
            { 30.0f + offset, 30.0f, 0.5f, 1.0f, 0xffffffff, 0.0625f, 0.125f },
#endif
        };
#ifdef D3D9_TOPOLOGY_PROBE
        primitive = frame ? D3DPT_TRIANGLEFAN : D3DPT_TRIANGLESTRIP;
        primitive_count = 2;
        if (frame) {
            textured_vertex swap = vertices[2];
            vertices[2] = vertices[3];
            vertices[3] = swap;
        }
#endif
        foreground = frame ? 0x00121b24 : 0;
        check(IDirect3DDevice9_SetSamplerState(device, 0, D3DSAMP_MAXMIPLEVEL, frame)
              == D3D_OK, 106);
#else
        float offset = frame ? 24.0f : 0.0f;
        screen_vertex vertices[] = {
            { 6.0f + offset, 6.0f, 0.5f, 1.0f, 0xff000000 | foreground },
            { 30.0f + offset, 6.0f, 0.5f, 1.0f, 0xff000000 | foreground },
            { 6.0f + offset, 30.0f, 0.5f, 1.0f, 0xff000000 | foreground },
        };
#endif
        DWORD clear = D3DCLEAR_TARGET;
#ifdef D3D9_DEPTH_PROBE
        clear |= D3DCLEAR_ZBUFFER;
        check(IDirect3DDevice9_SetRenderState(device, D3DRS_ZFUNC, D3DCMP_LESSEQUAL) == D3D_OK, 70);
#endif
        check(IDirect3DDevice9_Clear(device, 0, 0, clear, background, 1.0f, 0) == D3D_OK, 49);
        check(IDirect3DDevice9_BeginScene(device) == D3D_OK, 50);
        check(IDirect3DDevice9_DrawPrimitiveUP(device, primitive, primitive_count,
                                                vertices, sizeof(vertices[0])) == D3D_OK, 51);
#ifdef D3D9_DEPTH_PROBE
        for (unsigned i = 0; i < 3; ++i) {
            vertices[i].z = 0.75f;
            vertices[i].color = 0xff402030;
        }
        check(IDirect3DDevice9_DrawPrimitiveUP(device, D3DPT_TRIANGLELIST, 1,
                                              vertices, sizeof(vertices[0])) == D3D_OK, 71);
#endif
        check(IDirect3DDevice9_EndScene(device) == D3D_OK, 52);
        check(IDirect3DDevice9_GetRenderTargetData(device, target, readback) == D3D_OK, 53);
        D3DLOCKED_RECT locked;
        check(IDirect3DSurface9_LockRect(readback, &locked, 0, D3DLOCK_READONLY) == D3D_OK, 54);
        check(locked.Pitch >= 64 * 4 &&
              pixel(&locked, frame ? 36 : 12, 12) == foreground &&
              pixel(&locked, frame ? 12 : 36, 12) == background &&
              pixel(&locked, 61, 61) == background &&
              pixel(&locked, params.BackBufferWidth - 1, params.BackBufferHeight - 1)
                  == background, 55);
#ifdef D3D9_TOPOLOGY_PROBE
        check(pixel(&locked, frame ? 50 : 26, 26) == foreground, 123);
#endif
#ifdef D3D9_DUMP_PIXELS
        for (unsigned y = 0; y < 64; ++y) {
            DWORD count = 0;
            const BYTE *row = (const BYTE *)locked.pBits + y * locked.Pitch;
            check(WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), row, 64 * 4, &count, 0) &&
                  count == 64 * 4, 59);
        }
#endif
        check(IDirect3DSurface9_UnlockRect(readback) == D3D_OK, 56);
        check(IDirect3DDevice9_Present(device, 0, 0, 0, 0) == D3D_OK, 57);
#ifdef D3D9_COPY_PROBE
        check(IDirect3DDevice9_GetRenderTargetData(device, target, readback) == D3D_OK &&
              IDirect3DSurface9_LockRect(readback, &locked, 0, D3DLOCK_READONLY) == D3D_OK, 72);
        check(pixel(&locked, frame ? 36 : 12, 12) == foreground &&
              pixel(&locked, 61, 61) == background, 73);
        check(IDirect3DSurface9_UnlockRect(readback) == D3D_OK, 74);
#endif
#ifdef D3D9_VISIBLE_PROBE
        static const char presented[][20]={"M14_D3D9_FRAME_ONE\n","M14_D3D9_FRAME_TWO\n"};
        DWORD written = 0;
        check(WriteFile(GetStdHandle(STD_ERROR_HANDLE), presented[frame],
                        sizeof(presented[frame]) - 1, &written, 0) &&
              written == sizeof(presented[frame]) - 1, 83);
        Sleep(1200);
#endif
    }

#ifdef D3D9_EXIT_WITH_FRAME_PROBE
    ExitProcess(67);
#endif
    IDirect3DSurface9_Release(readback);
    IDirect3DSurface9_Release(target);
#ifdef D3D9_TEXTURE_SAMPLE_PROBE
    check(IDirect3DDevice9_SetTexture(device, 0, 0) == D3D_OK, 107);
#endif
    IDirect3DDevice9_Release(device);
#ifdef D3D9_FULLSCREEN_PROBE
    static const char restored[] = "M14_D3D9_FULLSCREEN_RELEASED\n";
    DWORD restored_bytes = 0;
    check(WriteFile(GetStdHandle(STD_ERROR_HANDLE), restored, sizeof(restored) - 1,
                    &restored_bytes, 0) && restored_bytes == sizeof(restored) - 1, 66);
    Sleep(1200);
#endif
    IDirect3D9_Release(api);
    DestroyWindow(window);
    static const char message[] = "M14_D3D9_PIXELS_PASS\n";
    DWORD written = 0;
    check(WriteFile(GetStdHandle(STD_ERROR_HANDLE), message, sizeof(message) - 1, &written, 0) &&
          written == sizeof(message) - 1, 58);
    ExitProcess(0);
}
