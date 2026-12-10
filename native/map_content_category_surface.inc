#ifndef EU5ACCESS_MAP_CONTENT_CATEGORY_SURFACE
#define EU5ACCESS_MAP_CONTENT_CATEGORY_SURFACE
/* Exceptional focus fallback only: a mouse-selected category button may
 * remain the GUI focus. Build a full current typed source and prove that
 * exact live button with its complete event/ancestry. Ordinary arrows and
 * the existing NULL/Back/List focus route never enumerate this source. */
static BOOL mcc_map_focus_allowed(const MapDocument *doc,uintptr_t focus) {
    if(!doc || !doc->loaded || !ld_pointer(focus)) return FALSE;
    MpCountrySource *source=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*source));
    if(!source) return FALSE;
    MpContentCategoryBinding binding={0};BOOL ok=mp_country_source_load(doc,source) &&
        mcc_focus_button_sample(doc,source,focus,&binding) && binding.event.button==focus &&
        mp_country_source_header_current(doc,source) && mp_document_current(doc);
    SecureZeroMemory(&binding,sizeof(binding));SecureZeroMemory(source,sizeof(*source));
    HeapFree(GetProcessHeap(),0,source);return ok;
}
#endif
