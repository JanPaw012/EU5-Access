/* One lazy worker for selected news areas. Immutable GUI snapshot per request;
 * cancellation on navigation, pause, focus loss or context loss. No text cache.
 */
#include "panel_ocr.inc"
typedef struct PanelOcrJob { LONG token; unsigned slot; Menu menu; MenuNews news; } PanelOcrJob;
static SRWLOCK panel_ocr_lock = SRWLOCK_INIT;
static volatile LONG panel_ocr_token;
static HANDLE panel_ocr_event, panel_ocr_thread;
static PanelOcrJob panel_ocr_job;
static LONG panel_ocr_result_token;
static HRESULT panel_ocr_result_hr;
static WCHAR panel_ocr_result_text[PANEL_OCR_TEXT];

static BOOL panel_ocr_context(const PanelOcrJob *job) {
    WCHAR labels[MENU_COUNT][64];
    return !InterlockedCompareExchange(&stop_requested, 0, 0) &&
        !InterlockedCompareExchange(&navigation_paused, 0, 0) &&
        own_window_foreground() && read_menu(&job->menu, labels) == CONTEXT_MENU &&
        menu_news_read(&job->news);
}
static BOOL panel_ocr_cancelled(void *data) {
    const PanelOcrJob *job = data;
    return job->token != InterlockedCompareExchange(&panel_ocr_token, 0, 0) ||
           !panel_ocr_context(job);
}
static void panel_ocr_invalidate(void) {
    InterlockedIncrement(&panel_ocr_token);
}

static DWORD WINAPI panel_ocr_worker(void *unused) {
    LONG processed = 0;
    (void)unused;
    for (;;) {
        PanelOcrJob job;
        WCHAR text[PANEL_OCR_TEXT];
        unsigned char *pixels = NULL, *after = NULL;
        UINT32 width = 0, height = 0, after_w = 0, after_h = 0;
        HRESULT hr = E_FAIL;
        WaitForSingleObject(panel_ocr_event, INFINITE);
        if (InterlockedCompareExchange(&stop_requested, 0, 0)) break;
        AcquireSRWLockShared(&panel_ocr_lock);
        job = panel_ocr_job;
        ReleaseSRWLockShared(&panel_ocr_lock);
        if (job.token == processed || panel_ocr_cancelled(&job)) continue;
        processed = job.token;
        text[0] = 0;
        pixels = panel_ocr_capture(job.slot, &width, &height);
        if (!pixels) hr = HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED);
        else if (!panel_ocr_cancelled(&job)) {
            hr = panel_ocr_pixels(pixels, width, height, panel_ocr_cancelled, &job, text);
            /* Reject changed pixels: a carousel transition must never leave
             * the text of its previous card attached to the current panel. */
            if (SUCCEEDED(hr) && !panel_ocr_cancelled(&job)) {
                after = panel_ocr_capture(job.slot, &after_w, &after_h);
                if (!after || width != after_w || height != after_h ||
                    memcmp(pixels, after, (SIZE_T)width * height * 4u)) {
                    hr = HRESULT_FROM_WIN32(ERROR_RETRY);
                    text[0] = 0;
                }
            }
        }
        if (pixels) HeapFree(GetProcessHeap(), 0, pixels);
        if (after) HeapFree(GetProcessHeap(), 0, after);
        if (panel_ocr_cancelled(&job)) continue;
        AcquireSRWLockExclusive(&panel_ocr_lock);
        panel_ocr_result_hr = hr;
        wcscpy(panel_ocr_result_text, text);
        panel_ocr_result_token = job.token;
        ReleaseSRWLockExclusive(&panel_ocr_lock);
    }
    return 0;
}

/* Called only after the selected entry's normal announcement succeeds. */
static void panel_ocr_selected(int id, const Menu *menu, const MenuNews *news) {
    LONG token;
    panel_ocr_invalidate();
    if (id < MENU_ENTRY_NEWS_MAIN_ID || id > MENU_ENTRY_NEWS_SECONDARY_2_ID ||
        !news || !menu_news_read(news)) return;
    if (!panel_ocr_thread) {
        panel_ocr_event = CreateEventW(NULL, FALSE, FALSE, NULL);
        if (panel_ocr_event) panel_ocr_thread = CreateThread(NULL, 0, panel_ocr_worker, NULL, 0, NULL);
        if (!panel_ocr_thread) {
            if (panel_ocr_event) CloseHandle(panel_ocr_event);
            panel_ocr_event = NULL;
            core_status(L"Nie uruchomiono wątku próbnego OCR paneli.");
            return;
        }
    }
    token = InterlockedCompareExchange(&panel_ocr_token, 0, 0);
    AcquireSRWLockExclusive(&panel_ocr_lock);
    panel_ocr_job.token = token;
    panel_ocr_job.slot = (unsigned)(id-MENU_ENTRY_NEWS_MAIN_ID);
    panel_ocr_job.menu = *menu;
    panel_ocr_job.news = *news;
    panel_ocr_result_token = 0;
    ReleaseSRWLockExclusive(&panel_ocr_lock);
    SetEvent(panel_ocr_event);
}

static void panel_ocr_poll(Speech *speech, int id, BOOL ready) {
    WCHAR value[PANEL_OCR_TEXT], text[PANEL_OCR_TEXT+256u];
    HRESULT hr;
    LONG token = InterlockedCompareExchange(&panel_ocr_token, 0, 0);
    BOOL pending;
    if (!ready || id < MENU_ENTRY_NEWS_MAIN_ID || id > MENU_ENTRY_NEWS_SECONDARY_2_ID) {
        panel_ocr_invalidate(); return;
    }
    /* A queued navigation key takes priority over an arriving OCR result. */
    AcquireSRWLockShared(&input_lock);
    pending = queue_count != 0;
    ReleaseSRWLockShared(&input_lock);
    if (pending) return;
    AcquireSRWLockExclusive(&panel_ocr_lock);
    if (!panel_ocr_result_token || panel_ocr_result_token != token) {
        ReleaseSRWLockExclusive(&panel_ocr_lock); return;
    }
    hr = panel_ocr_result_hr;
    wcscpy(value, panel_ocr_result_text);
    panel_ocr_result_token = 0;
    ReleaseSRWLockExclusive(&panel_ocr_lock);
    if (!own_window_foreground() || InterlockedCompareExchange(&navigation_paused, 0, 0) ||
        token != InterlockedCompareExchange(&panel_ocr_token, 0, 0)) return;
    if (hr == HRESULT_FROM_WIN32(ERROR_RETRY))
        wcscpy(text, L"Obraz panelu zmienił się podczas OCR. Wybierz panel ponownie.");
    else if (FAILED(hr))
        wcscpy(text, L"Próbny OCR panelu niedostępny. Wymaga rozmiaru okna 3200 na 2000 i języka OCR Windows.");
    else if (!value[0])
        wcscpy(text, L"Próbny OCR nie rozpoznał tekstu w obszarze panelu.");
    else
        swprintf(text, sizeof(text)/sizeof(text[0]),
                 L"Panel aktualności %u. Wynik OCR, może zawierać błędy: %ls", (unsigned)(id-MENU_ENTRY_NEWS_MAIN_ID+1), value);
    (void)say(speech, text);
}

static void panel_ocr_shutdown(void) {
    panel_ocr_invalidate();
    if (panel_ocr_thread) {
        /* stop_requested is set before joining; no worker survives unload. */
        InterlockedExchange(&stop_requested, 1);
        SetEvent(panel_ocr_event);
        WaitForSingleObject(panel_ocr_thread, INFINITE);
        CloseHandle(panel_ocr_thread); CloseHandle(panel_ocr_event);
        panel_ocr_thread = panel_ocr_event = NULL;
    }
}
