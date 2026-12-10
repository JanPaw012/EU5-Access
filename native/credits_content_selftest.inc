/* Host-only fixtures: exact string tags, markup, document boundaries, controls.
 * No game, hooks, speech or activation of external processes. */
static void test_credits_content(void) {
    unsigned char object[0x400]={0}; char bytes[128],repeat[128]; WCHAR text[MAX_TESTER_TEXT]; unsigned length;
    fixture_pdx(object+0x3C8,"12345678901234");
    CHECK(pdx_read_utf8((uintptr_t)object+0x3C8,bytes,repeat,127,&length) && length==14);
    fixture_pdx(object+0x3C8,"123456789012345");
    CHECK(read_text_field((uintptr_t)object,text) && !wcscmp(text,L"123456789012345"));
    fixture_pdx(object+0x3C8,"Zażółć gęślą");
    CHECK(read_text_field((uintptr_t)object,text) && !wcscmp(text,L"Zażółć gęślą"));
    object[0x3D7]=15; CHECK(!read_text_field((uintptr_t)object,text));
    fixture_pdx_heap(object+0x3C8,"Hello");
    uint32_t capacity=0x80000005u; memcpy(object+0x3D4,&capacity,4);
    CHECK(!read_text_field((uintptr_t)object,text));
    fixture_pdx_heap(object+0x3C8,"Hello"); object[0x3D7]=0;
    CHECK(!read_text_field((uintptr_t)object,text));
    fixture_pdx(object+0x3C8,"\xFF"); CHECK(!read_text_field((uintptr_t)object,text));
    fixture_pdx(object+0x3C8,"Hello"); object[0x3CA]=0;
    CHECK(!read_text_field((uintptr_t)object,text));
    /* Force the old heuristic's failure: actual pointer bytes spell AAAAA.
     * The correct tag must decode the payload, never those pointer bytes. */
    uintptr_t desired=0x0000004141410000ULL;
    unsigned char *allocation=VirtualAlloc((void *)desired,65536,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    CHECK(allocation==(void *)desired);
    char *payload=(char *)allocation+0x4141; strcpy(payload,"Actual long PdxString payload");
    fixture_pdx_heap(object+0x3C8,payload);
    CHECK(read_text_field((uintptr_t)object,text) && !wcscmp(text,L"Actual long PdxString payload"));
    CHECK(VirtualFree(allocation,0,MEM_RELEASE));
    CHECK(!read_text_field((uintptr_t)object,text)); /* Dead pointer is rejected. */
    CreditsDocument document={0}; WCHAR storage[1024]; document.text=storage;
    const WCHAR *source=L"\n\n\x15" L"credits_title Tytuł\x15!\r\n\n\x15" L"credits_role Zespół\x15!\n  Sonia Martínez  \nJan #1\n";
    CHECK(credits_parse_lines(&document,source,(unsigned)wcslen(source)));
    CHECK(document.count==4 && document.lines[0].heading && document.lines[1].heading && !document.lines[2].heading);
    CHECK(!wcscmp(storage+document.lines[0].offset,L"Tytuł"));
    CHECK(!wcscmp(storage+document.lines[2].offset,L"Sonia Martínez"));
    CHECK(!wcscmp(storage+document.lines[3].offset,L"Jan #1"));
    CHECK(!credits_parse_lines(&document,L"\x15unknown X",10));
    CHECK(!credits_parse_lines(&document,L"\x15" L"credits_title",14));
    CHECK(!credits_parse_lines(&document,L"A\x01Z",3));
    CHECK(!credits_parse_lines(&document,L"\n \t\r\n",5));
    CHECK(credits_parse_lines(&document,L"One\nTwo",7) && document.count==2);
    CHECK(credits_total(&document)==3);
    document.selection=move_selection(0,NAV_LAST,credits_total(&document));
    CHECK(document.selection==2);
    WCHAR speech[MAX_TESTER_SPEECH];
    CHECK(credits_format_item(&document,FALSE,speech) && wcsstr(speech,L"Wstecz. Przycisk"));
    document.selection=move_selection(document.selection,NAV_PREVIOUS,credits_total(&document));
    CHECK(document.selection==1 && credits_format_item(&document,FALSE,speech) && wcsstr(speech,L"Two. Tekst"));
    document.selection=1; CHECK(credits_format_item(&document,FALSE,speech) && wcsstr(speech,L"Two. Tekst"));
    CHECK(input_context_key(VK_ESCAPE,2) && !input_context_key(VK_RETURN,2) && !input_context_key(VK_DOWN,2));
    document.text=NULL; /* Stack fixture is not heap-owned. */
}
