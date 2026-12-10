/* Experimental Windows OCR, running entirely inside the caller's process.
 * ABI declarations follow Microsoft's Windows metadata (sources in docs).
 * No download, helper process, persistent image or historical text cache.
 */
#include <winstring.h>

#define PANEL_OCR_TEXT 1024u
typedef struct OcrApi {
    HMODULE dll;
    HRESULT (WINAPI *init)(unsigned);
    void (WINAPI *uninit)(void);
    HRESULT (WINAPI *string_create)(const WCHAR *, UINT32, HSTRING *);
    HRESULT (WINAPI *string_delete)(HSTRING);
    const WCHAR *(WINAPI *string_buffer)(HSTRING, UINT32 *);
    HRESULT (WINAPI *factory)(HSTRING, const GUID *, void **);
} OcrApi;

static const GUID ocr_statics_iid = {0x5bffa85a,0x3384,0x3540,{0x99,0x40,0x69,0x91,0x20,0xd4,0x28,0xa8}};
static const GUID ocr_buffer_factory_iid = {0x71af914d,0xc10f,0x484b,{0xbc,0x50,0x14,0xbc,0x62,0x3b,0x3a,0x27}};
static const GUID ocr_buffer_bytes_iid = {0x905a0fef,0xbc53,0x11df,{0x8c,0x49,0x00,0x1e,0x4f,0xc6,0x86,0xda}};
static const GUID ocr_bitmap_statics_iid = {0xdf0385db,0x672f,0x4a9d,{0x80,0x6e,0xc2,0x44,0x2f,0x34,0x3e,0x86}};
static const GUID ocr_async_info_iid = {0x00000036,0,0,{0xc0,0,0,0,0,0,0,0x46}};

#define OCR_METHOD(p, n, type) ((type)((*(void ***)(p))[n]))
typedef HRESULT (WINAPI *OcrGetObject)(void *, void **);
typedef HRESULT (WINAPI *OcrGetString)(void *, HSTRING *);
typedef HRESULT (WINAPI *OcrGetU32)(void *, UINT32 *);
typedef HRESULT (WINAPI *OcrNoArgs)(void *);

static void ocr_release(void *object) {
    if (object) OCR_METHOD(object, 2, ULONG (WINAPI *)(void *))(object);
}

static HRESULT ocr_factory(OcrApi *api, const WCHAR *name, const GUID *iid, void **out) {
    HSTRING text = NULL;
    HRESULT hr = api->string_create(name, (UINT32)wcslen(name), &text);
    if (SUCCEEDED(hr)) hr = api->factory(text, iid, out);
    if (text) api->string_delete(text);
    return hr;
}

static BOOL ocr_api_load(OcrApi *api) {
    ZeroMemory(api, sizeof(*api));
    api->dll = LoadLibraryExW(L"combase.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!api->dll) return FALSE;
#define OCR_LOAD(member, export_name) *(FARPROC *)&api->member = GetProcAddress(api->dll, export_name)
    OCR_LOAD(init, "RoInitialize"); OCR_LOAD(uninit, "RoUninitialize");
    OCR_LOAD(string_create, "WindowsCreateString");
    OCR_LOAD(string_delete, "WindowsDeleteString");
    OCR_LOAD(string_buffer, "WindowsGetStringRawBuffer");
    OCR_LOAD(factory, "RoGetActivationFactory");
#undef OCR_LOAD
    if (api->init && api->uninit && api->string_create && api->string_delete &&
        api->string_buffer && api->factory) return TRUE;
    FreeLibrary(api->dll); api->dll = NULL;
    return FALSE;
}

/* Recognize a bounded top-down BGRA image. The caller supplies cancellation.
 * Polling and all WinRT calls occur only on the OCR worker, never navigation.
 */
static HRESULT panel_ocr_pixels(const unsigned char *pixels, UINT32 width, UINT32 height,
                                 BOOL (*cancelled)(void *), void *cancel_data,
                                 WCHAR out[PANEL_OCR_TEXT]) {
    OcrApi api;
    void *statics = NULL, *engine = NULL, *buffer_factory = NULL;
    void *buffer = NULL, *access = NULL, *bitmap_statics = NULL, *bitmap = NULL;
    void *operation = NULL, *info = NULL, *result = NULL;
    unsigned char *bytes = NULL;
    HSTRING text = NULL;
    UINT32 max_size = 0, length = 0, status = 0, i, used = 0;
    ULONGLONG deadline;
    HRESULT hr;
    BOOL initialized = FALSE;
    out[0] = 0;
    if (!pixels || !width || !height || width > 1600u || height > 800u)
        return E_INVALIDARG;
    if (cancelled && cancelled(cancel_data)) return HRESULT_FROM_WIN32(ERROR_CANCELLED);
    if (!ocr_api_load(&api)) return HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED);
    hr = api.init(1); /* private MTA thread */
    if (FAILED(hr)) goto finish;
    initialized = TRUE;
#define OCR_TRY(call) do { hr = (call); if (FAILED(hr)) goto finish; } while (0)
    OCR_TRY(ocr_factory(&api, L"Windows.Media.Ocr.OcrEngine", &ocr_statics_iid, &statics));
    OCR_TRY(OCR_METHOD(statics, 6, OcrGetU32)(statics, &max_size));
    if (width > max_size || height > max_size) { hr = E_INVALIDARG; goto finish; }
    OCR_TRY(OCR_METHOD(statics, 10, OcrGetObject)(statics, &engine));
    if (!engine) { hr = HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED); goto finish; }
    OCR_TRY(ocr_factory(&api, L"Windows.Storage.Streams.Buffer", &ocr_buffer_factory_iid, &buffer_factory));
    OCR_TRY(OCR_METHOD(buffer_factory, 6, HRESULT (WINAPI *)(void *, UINT32, void **))
                         (buffer_factory, width * height * 4u, &buffer));
    OCR_TRY(OCR_METHOD(buffer, 8, HRESULT (WINAPI *)(void *, UINT32))(buffer, width * height * 4u));
    OCR_TRY(OCR_METHOD(buffer, 0, HRESULT (WINAPI *)(void *, const GUID *, void **))
                         (buffer, &ocr_buffer_bytes_iid, &access));
    OCR_TRY(OCR_METHOD(access, 3, HRESULT (WINAPI *)(void *, unsigned char **))(access, &bytes));
    if (!bytes) { hr = E_POINTER; goto finish; }
    memcpy(bytes, pixels, width * height * 4u);
    OCR_TRY(ocr_factory(&api, L"Windows.Graphics.Imaging.SoftwareBitmap", &ocr_bitmap_statics_iid, &bitmap_statics));
    OCR_TRY(OCR_METHOD(bitmap_statics, 10,
        HRESULT (WINAPI *)(void *, void *, int, int, int, int, void **))
        (bitmap_statics, buffer, 87, (int)width, (int)height, 2, &bitmap)); /* BGRA8, Ignore alpha */
    OCR_TRY(OCR_METHOD(engine, 6, HRESULT (WINAPI *)(void *, void *, void **))(engine, bitmap, &operation));
    OCR_TRY(OCR_METHOD(operation, 0, HRESULT (WINAPI *)(void *, const GUID *, void **))
                         (operation, &ocr_async_info_iid, &info));
    deadline = GetTickCount64() + 8000u;
    for (;;) {
        OCR_TRY(OCR_METHOD(info, 7, OcrGetU32)(info, &status));
        if (status != 0) break;
        if ((cancelled && cancelled(cancel_data)) || GetTickCount64() >= deadline) {
            OCR_METHOD(info, 9, OcrNoArgs)(info);
            hr = HRESULT_FROM_WIN32(ERROR_CANCELLED); goto finish;
        }
        Sleep(30);
    }
    if (status != 1) { hr = E_FAIL; goto finish; }
    OCR_TRY(OCR_METHOD(operation, 8, OcrGetObject)(operation, &result));
    OCR_TRY(OCR_METHOD(result, 8, OcrGetString)(result, &text));
    {
        const WCHAR *raw = api.string_buffer(text, &length);
        if (!raw && length) { hr = E_POINTER; goto finish; }
        for (i = 0; i < length && used < PANEL_OCR_TEXT - 48u; ++i) {
            WCHAR c = raw[i];
            if (c < 32u || c == 0x7fu) c = L' ';
            if (c == L' ' && (!used || out[used-1] == L' ')) continue;
            out[used++] = c;
        }
        while (used && out[used-1] == L' ') --used;
        out[used] = 0;
        if (i < length) wcscat(out, L". Dalszy tekst pominięto.");
    }
finish:
#undef OCR_TRY
    if (text) api.string_delete(text);
    if (info) OCR_METHOD(info, 10, OcrNoArgs)(info);
    ocr_release(result); ocr_release(info); ocr_release(operation);
    ocr_release(bitmap); ocr_release(bitmap_statics); ocr_release(access);
    ocr_release(buffer); ocr_release(buffer_factory); ocr_release(engine); ocr_release(statics);
    if (initialized) api.uninit();
    FreeLibrary(api.dll);
    if (FAILED(hr)) out[0] = 0;
    return hr;
}

/* Prototype crops from the independently verified complete 3200x2000 menu.
 * Deliberately decline other sizes; these are image areas, not GUI hit targets.
 * They cannot prove card visibility, identity or activation readiness.
 */
static BOOL panel_ocr_rectangle(unsigned slot, int width, int height, RECT *rect) {
    static const RECT zones[3] = {
        {1485,1599,2207,1970}, {2223,1599,2614,1970}, {2632,1599,3024,1970}
    };
    if (!rect || slot >= 3u || width != 3200 || height != 2000) return FALSE;
    *rect = zones[slot];
    return TRUE;
}

static unsigned char *panel_ocr_capture(unsigned slot, UINT32 *width, UINT32 *height) {
    HWND window = GetForegroundWindow();
    DWORD pid = 0;
    RECT client, rect, screen;
    POINT origin = {0,0};
    HDC source = NULL, dest = NULL;
    HBITMAP dib = NULL;
    HGDIOBJ previous = NULL;
    void *bits = NULL;
    unsigned char *pixels = NULL;
    BITMAPINFO bitmap;
    DPI_AWARENESS_CONTEXT dpi = SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if (!dpi) return NULL;
    GetWindowThreadProcessId(window, &pid);
    if (pid != GetCurrentProcessId() || IsIconic(window) ||
        !GetClientRect(window, &client) || !ClientToScreen(window, &origin) ||
        !panel_ocr_rectangle(slot, client.right, client.bottom, &rect)) goto finish;
    screen.left = GetSystemMetrics(SM_XVIRTUALSCREEN); screen.top = GetSystemMetrics(SM_YVIRTUALSCREEN);
    screen.right = screen.left + GetSystemMetrics(SM_CXVIRTUALSCREEN);
    screen.bottom = screen.top + GetSystemMetrics(SM_CYVIRTUALSCREEN);
    if (origin.x + rect.left < screen.left || origin.y + rect.top < screen.top ||
        origin.x + rect.right > screen.right || origin.y + rect.bottom > screen.bottom) goto finish;
    *width = (UINT32)(rect.right-rect.left); *height = (UINT32)(rect.bottom-rect.top);
    ZeroMemory(&bitmap, sizeof(bitmap));
    bitmap.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bitmap.bmiHeader.biWidth = (LONG)*width; bitmap.bmiHeader.biHeight = -(LONG)*height;
    bitmap.bmiHeader.biPlanes = 1; bitmap.bmiHeader.biBitCount = 32;
    source = GetDC(NULL); dest = CreateCompatibleDC(source);
    if (!source || !dest) goto finish;
    dib = CreateDIBSection(source, &bitmap, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!dib || !bits) goto finish;
    previous = SelectObject(dest, dib);
    if (!previous || previous == HGDI_ERROR) goto finish;
    if (!BitBlt(dest, 0, 0, (int)*width, (int)*height, source,
                 origin.x+rect.left, origin.y+rect.top, SRCCOPY) ||
        !GdiFlush() || GetForegroundWindow() != window) goto finish;
    pixels = HeapAlloc(GetProcessHeap(), 0, (SIZE_T)*width * *height * 4u);
    if (pixels) memcpy(pixels, bits, (SIZE_T)*width * *height * 4u);
finish:
    if (previous && previous != HGDI_ERROR) SelectObject(dest, previous);
    if (dib) DeleteObject(dib);
    if (dest) DeleteDC(dest);
    if (source) ReleaseDC(NULL, source);
    SetThreadDpiAwarenessContext(dpi);
    return pixels;
}
