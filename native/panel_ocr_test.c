/* Windows OCR integration on saved evidence, without EU5 or NVDA. */
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wincodec.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "panel_ocr.inc"

static BOOL cancel_always(void *unused) { (void)unused; return TRUE; }
int wmain(int argc, WCHAR **argv) {
    IWICImagingFactory *factory = NULL;
    IWICBitmapDecoder *decoder = NULL;
    IWICBitmapFrameDecode *frame = NULL;
    IWICFormatConverter *converter = NULL;
    HRESULT hr;
    UINT width = 0, height = 0;
    unsigned slot;
    RECT rect;
    unsigned char dummy[4] = {0};
    WCHAR text[PANEL_OCR_TEXT];
    BOOL passed = TRUE;
    if (argc != 2) return 2;
    if (panel_ocr_rectangle(3, 3200, 2000, &rect) ||
        panel_ocr_rectangle(0, 1600, 1000, &rect) ||
        panel_ocr_pixels(dummy, 0, 1, NULL, NULL, text) != E_INVALIDARG ||
        panel_ocr_pixels(dummy, 1, 1, cancel_always, NULL, text) != HRESULT_FROM_WIN32(ERROR_CANCELLED)) return 3;
    hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(hr)) return 4;
#define TEST_TRY(call) do { hr = (call); if (FAILED(hr)) { passed = FALSE; goto finish; } } while (0)
    TEST_TRY(CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER,
                              &IID_IWICImagingFactory, (void **)&factory));
    TEST_TRY(IWICImagingFactory_CreateDecoderFromFilename(factory, argv[1], NULL,
                  GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder));
    TEST_TRY(IWICBitmapDecoder_GetFrame(decoder, 0, &frame));
    TEST_TRY(IWICBitmapFrameDecode_GetSize(frame, &width, &height));
    TEST_TRY(IWICImagingFactory_CreateFormatConverter(factory, &converter));
    TEST_TRY(IWICFormatConverter_Initialize(converter, (IWICBitmapSource *)frame,
                    &GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, NULL, 0.0,
                    WICBitmapPaletteTypeCustom));
    for (slot = 0; slot < 3u; ++slot) {
        WICRect area;
        unsigned char *pixels;
        UINT stride, bytes;
        if (!panel_ocr_rectangle(slot, (int)width, (int)height, &rect)) { passed=FALSE; break; }
        area.X=rect.left; area.Y=rect.top; area.Width=rect.right-rect.left; area.Height=rect.bottom-rect.top;
        stride = (UINT)area.Width*4u; bytes = stride*(UINT)area.Height;
        pixels = HeapAlloc(GetProcessHeap(), 0, bytes);
        if (!pixels) { passed=FALSE; break; }
        hr = IWICFormatConverter_CopyPixels(converter, &area, stride, bytes, pixels);
        if (SUCCEEDED(hr)) hr = panel_ocr_pixels(pixels, (UINT)area.Width, (UINT)area.Height, NULL, NULL, text);
        HeapFree(GetProcessHeap(), 0, pixels);
        wprintf(L"panel=%u hr=%08lX OCR=%ls\n", slot+1u, (unsigned long)hr, text);
        if (FAILED(hr) || !text[0] ||
            (slot == 0 && !wcsstr(text, L"ROADMAP")) ||
            (slot == 1 && !wcsstr(text, L"DISCORD")) ||
            (slot == 2 && !wcsstr(text, L"AVAILABLE"))) passed=FALSE;
    }
finish:
    if (FAILED(hr)) printf("WIC/OCR error=%08lX\n", (unsigned long)hr);
    if (converter) IWICFormatConverter_Release(converter);
    if (frame) IWICBitmapFrameDecode_Release(frame);
    if (decoder) IWICBitmapDecoder_Release(decoder);
    if (factory) IWICImagingFactory_Release(factory);
    CoUninitialize();
    puts(passed ? "panel OCR integration passed: 3 saved crops, bounds, cancellation" : "panel OCR integration failed");
    return passed ? 0 : 1;
}
