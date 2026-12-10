# Projekt adaptera Mode i ograniczonego etapu DB67

11 listopada 2026. Projekt, bez implementacji nowego native, budowy lub zmiany instalacji. Dotyczy wyłącznie EXE `DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33`, build26377361. Produkcyjna bramka nadal dopuszcza tylko C0DB.

Właścicielem porównania funkcji jest [kontrakt Mode](../../build/reports/compat-mode-contract-20261111.md); dowody instrukcji i typów są w [compat-action](../../build/reports/compat-action-20261111.json), [compat-layout](../../build/reports/compat-layout-20261111.json) oraz wskazanych tam receipts Ghidry. Ten dokument określa integrację i odcięcie odbiorców, nie zastępuje raportu statycznego.

[Pomiar menu w sesji65](../../build/reports/compat-probe-runtime-20261111-menu-024416-4593070.json) potwierdził metadane dwóch korzeni, dziesięciu przycisków, publiczne powiązania `button+900` i nagłówki Textbox pod `+3C0`. Oba obiekty Twórców były obecne, a zamknięty Wstecz miał pusty nagłówek. Wynik ma `phase_state_proven=false`. To nie dowód bieżącej aktywności, działania Mode, gotowości TLS, otwarcia/powrotu, odczytu dokumentu ani NVDA. Pusty lub zachowany podpis nie będzie kryterium stanu okna.

## 1. Zakres pierwszego adaptera

Własny adapter zastępuje jedynie brakujący samodzielny odpowiednik C0DB `CE0110`. Ma odtworzyć jego bramkę dla zatwierdzonego modelu pojedynczego przycisku, zachowując natywne predykaty. Nie zastępuje handlera Button, modelu akcji, pickera, modalności ani ACK.

Pierwszy etap wykonawczy ma dokładnie dwie operacje: menu ID8 → Twórcy oraz Wstecz Twórców → menu. Odczyt innych zatwierdzonych publicznych przycisków nie dopuszcza ich aktywacji. Tester OK, Kontynuuj, nowa/wczytana gra, sieć, konto, ustawienia, osiągnięcia, Mody/DLC, mapa, tooltipy i Zasady pozostają poza tym etapem. C0DB zachowuje dotychczasową obsługę. Ograniczenie DB67 musi być jawne dla użytkownika; odmowa pozycji nie oznacza, że sama gra ma ją disabled.

Pełny dokument Twórców wymaga osobnego potwierdzenia pola, dekodera i layoutu. Nie jest zależnością poleceń MCP open/back ani ich ACK. Sterowanie napisami Wolniej/Wstrzymaj/Szybciej nie wraca do nawigacji.

## 2. Kontrakt Mode DB67

| Element | Kontrakt statyczny |
| --- | --- |
| CurrentGUI | Natywny `5AB76E0`; wymagany wynik różny od NULL. |
| Input mask | Natywny `47ADA40`; wynik uint32 jest maską wejścia, nie zegarem. |
| Globalna blokada | Byte pod `base+FBA39D0`; wartość0 pozwala przejść dalej. |
| Manager | Świeże `button+9F8`; adres musi nadal należeć do tego przycisku. Nie zgadujemy exact RTTI managera. |
| Model kind0 | `manager+88+primary*8`; w tym etapie primary0. |
| Model kind1 | `manager+10+primary*28`; w tym etapie primary0. |
| Model i owner | Exact primary vtable `CCEE658`, `model+10 == button`, kanał `model+18 == primary`. `+18` nie jest indeksem deskryptora. |
| Predykaty | VT+80 → `7341C10`, a tylko po true VT+90 → `7341C30`. Wynik bool w AL. Ten sam model i ten sam bufor16B. |
| Bufor modelu | Cztery uint32: `{primary, kind, nativeInputMask(), manager+A0}`. |

Przed wejściem ograniczyć primary do0, kind do0/1, sesję i rodzinę żądania do zatwierdzonych dwóch operacji. Nie przyjmować dowolnych adresów managera/modelu z IPC.

Kolejność odziedziczona z CE0110: CurrentGUI; odmowa przy NULL; przygotowanie bufora z nową maską wejścia i zastanym `manager+A0`; wybór modelu; globalna blokada i obecność modelu; VT80; wyłącznie po true VT90. Nie odwracać kolejności, nie cache'ować wyniku pierwszego predykatu zamiast drugiego i nie współdzielić odczytu maski między wywołaniami kind0/kind1. Brak modelu lub natywne false oznacza niedopuszczenie wariantu; nie uruchamia alternatywnego predykatu.

`manager+A0` jest zastanym kontekstem warstwy bocznej:0 lewa,1 prawa,2 brak obu. Aktualizuje go natywny press. Adapter nie oblicza ani nie zapisuje tego pola. Nie zastępuje maski przez GetTickCount, GetAsyncKeyState lub0. Dawna nazwa `NativeTick` nie jest właściwą nazwą nowego gettera; własne terminy ważności nadal korzystają niezależnie z GetTickCount.

### Wątek, TLS i skutki

Adapter działa wyłącznie wewnątrz aktora właściwego HWND, po sprawdzeniu `GetCurrentThreadId()==request.thread==activation_thread`, świeżości, sesji, pauzy/generation i pochodzenia żądania. IPC i worker nigdy nie wywołują Mode.

CurrentGUI ma ścieżkę inicjalizacji i assert. Przed jego natywnym wywołaniem potrzebny jest wąski odczyt gotowości TLS bieżącego wątku: indeks modułu pod `FA490B8`, tablica `GS:[58]`, gotowość `TLS+DD0`, signed context-index `TLS+DC8` w zakresie0..15 oraz obsadzony rekord `FB86328+index*10hex`, byte+8. Indeksy i wskaźniki muszą być odczytane z kontrolą zakresu i niezmienności. Nie inicjalizować, nie przestawiać i nie naprawiać TLS; brak dowodu kończy się odmową bez wywołania gettera. Samego odczytu tabeli korzeni z zewnętrznej sondy nie traktować jako pomiaru TLS aktora.

Pozostawić natywny CurrentGUI także po tym preflight. Stare CE0110 sprawdzało jego niezerowość, a nie równość z kontekstem przycisku. `CurrentGUI==button.context` może być osobną dodatkową bramką dopiero po uzasadnieniu i pomiarze; nie przedstawiać jej jako odziedziczonego warunku.

Mode nie jest pure-read. Predykaty mogą zmieniać natywne cache deskryptora i czasowo wybór modelu. Nie wolno wywoływać ich podczas pasywnego statusu, strzałek lub sondy tylko do odczytu. Przed pierwszą aktywacją trzeba związać dozwoloną rodzinę deskryptorów z konkretnymi przyciskami: `button+A00/count+A0C`, stride270hex, ograniczony count, tag+268 i używany subkind. Nieznany tag może prowadzić do assert. Nie odtwarzać w adapterze reverse-order selektora lub dynamicznych predykatów z samych bitów. Nieznana rodzina oznacza odmowę, a nie próbę natywnego wywołania „na sprawdzenie”.

## 3. Miejsce integracji

Punktem integracji jest [menu_checked_call_inner](../../native/menu_activation.inc), w miejscu inicjalizacji `NativeMode` oraz dwóch wywołań `single=mode(manager,0,0)` i `confirm=mode(manager,0,1)`. Zachować ich pozycję po świeżym bindingu, kontroli drzewa, transformacji współrzędnych, pickerze i natywnym blocked, przed końcową walidacją bindingu i zdarzeniem.

Proponowany prywatny interfejs: `db67_mode_check(request, binding, kind, out_enabled)`. Zwraca osobno powodzenie kontroli i wynik natywnej bramki; błąd tożsamości/odczytu/TLS nie może być sukcesem z częściowo ustawionym `out_enabled`. Wyjście zerować przed pracą. Wewnętrzne wywołania mają jawne typy: CurrentGUI → pointer, InputMask → uint32, predykat → byte/AL z `(model, uint32[4])`. Szczegóły ABI pozostają przypięte do profilu DB67.

C0DB nadal używa własnego natywnego CE0110. W DB67 nie ma fallbacku do starego RVA, vslot+E0, manager invoke ani bezpośredniego Show/Hide. Podstawienie adaptera Mode nie dopuszcza pozostałych starych adresów w tej funkcji: transformacje, picker, blocked, event, listy, pola button/manager i sloty muszą pochodzić z osobno zatwierdzonego kontraktu DB67. Tworzyć tylko potrzebne wskaźniki operacji; nie wypełniać niepotwierdzonej części profilu adresami C0DB.

Dla pierwszych dwóch operacji wymagany jest single=true i confirm=false. Jeżeli pomiar pokaże inny wariant, etap zatrzymuje się do wyjaśnienia. Gałąź ręcznej aktywacji confirm oraz jej bezpośredni model+E8 pozostaje niedostępna dla DB67; nie kopiujemy jej jako skrótu do uruchomienia Twórców. Istniejące dodatkowe wywołania Mode w tej gałęzi pozostają drogą C0DB.

Po predykatach ponownie sprawdzić świeżość i tożsamość button→manager→model→owner/VT. Oddzielić niezmienną tożsamość od natywnie aktualizowanych cache; nie wymagać niezmienności pola, które zweryfikowany predykat sam zmienia. Przed każdym kolejnym wywołaniem odrzucić podmieniony model, slot, manager lub sesję. Nie ponawiać predykatów po odmowie. Nie dodawać I/O plikowego między ostatnimi bramkami a zdarzeniem.

Końcowa akcja nadal przechodzi pełne natywne zdarzenia Button12/13, z dotychczasowym sprawdzeniem consumed i tożsamości pomiędzy nimi. Mode true, consumed oraz dispatch nie są sukcesem użytkowym. ACK musi niezależnie od dokumentu potwierdzić oba człony Twórców: otwarcie odkrywa oba; powrót wymaga ukrycia tych samych obiektów. Zmiana tożsamości lub timeout oznacza wynik niepotwierdzony bez automatycznej korekty/powtórzenia.

## 4. Minimalne odcięcie nieprzeniesionych odbiorców

Sama blokada Entera lub pominięcie `mp_step` nie wystarczy. Najmniejsza czytelna granica to osobny, ograniczony dispatcher/worker DB67 wybrany po przyszłym dopuszczeniu profilu, przed wejściem w pełny `EU5AccessAutoRun`. Stary worker C0DB pozostaje oddzielny. Poniższe punkty są wymaganym zamknięciem tej granicy, a nie listą nowych funkcji do wdrożenia teraz.

| Miejsce | Zachować dla DB67 | Nie dopuścić przed pierwszym odczytem/wywołaniem |
| --- | --- | --- |
| AutoRun: inicjalizacja, pętla i zakończenie | Własność DLL, mowa, pauza/stop, dozwolony hook, ograniczony kontekst menu/Twórców, transport MCP | Wszystkie kontrolery konta/ustawień/load/new/map/DLC/tooltip; także ich cleanup, recovery i background poll. Nie wejść w pełną pętlę, a potem udawać ich nieaktywności. |
| Początek iteracji | Jeden `poll_ok_activation`; `db_worker_tick` rozdzielający własny wynik przed fizycznym wynikiem; stop/pauza i brak capture przy MCP | `si_capture_wake`, `tt_transport_wake` i cudze `*_result`. Oczekiwanie/ACK nie może zjadać wyniku innego pochodzenia. |
| Discovery/recovery | Ograniczone korzenie i zatwierdzone role z profilu DB67; utrata tożsamości unieważnia kontekst | Obecne `discover_context` wywołuje tester i `ng_frontend_identity`, a później może skanować stertę; nie stosować go wprost. Bez scan_objects, quick_find_loading_probe i starego fallbacku single-context. |
| Warunki czytnika menu | Świeża rodzina korzeni, Settings/Osiągnięcia jako powierzchnie blokujące, publiczne role i stan | Nie usuwać tych bramek tylko dlatego, że ich pełne kontrolery są poza zakresem. Przenieść ich minimalny kontrakt stanów albo odmówić całego kontekstu. Kontynuuj pozostaje osobnym wariantem; bez jego payloadu zapisu. |
| Przed zwykłym menu | Wąski odczyt menu/Twórców | `tta_step`, `mp_step`, pozostałe `*_step`, wykrywanie konta, backend phase, Mody/DLC, automatyczne probe informacji/loading. Te wywołania istnieją także bez Entera. |
| Prezentacja menu | Zachowane ID/kolejność wyłącznie potwierdzonych publicznych pozycji; własna nawigacja | Nie dokładać wpisów konta/mods/informacji bez ich osobnych kontraktów. Czysty `menu_entries_build` można wykorzystać bez konta/dodatków, ale nie uruchamiać czytników tych pól, aby dopiero potem je pominąć. |
| `keyboard_proc` / `input_thread` | Fizyczny foreground, pauza Ctrl+Shift+F12 i sparowane key-up, rzeczywista kolejka/nawigacja, skróty NVDA/systemu, zwolnienie klawiszy po utracie kontekstu | Osobna gałąź przed `tt_input_observe_alt`, `tt_input_event`, `si_capture_event`, syntetycznymi regułami NG i trybami map/settings/rules. Nie uzbrajać Alt+T, Tab/Space ani nieprzeniesionych trybów. Nie pochłaniać całej klawiatury. |
| Żądanie i aktor HWND | Dopuszczenie tylko dokładnej pary ID8/menu oraz Back/Twórcy, z odrębnym pochodzeniem physical/diagnostic | Odrzucić mieszane flagi i inne ID jeszcze przed `menu_entry_button`, `menu_label_matches`, `menu_action_state`, logiką testera oraz dispatch ternary do cudzych aktorów. `activation_message_proc` ma też bezwarunkowe `si_capture_safety_on_hwnd`: DB67 nie może go wywołać. |
| `native_surface` i pomocniki fokusu | Dotychczasowe bramki disabled/modal/focus/capture/picker i dokładne dozwolone obiekty menu/Back | W nowym ograniczonym wariancie nie wchodzić w fallbacki konto/mods/settings/achievements/new/map. Każdy nieznany fokus/modal odmawia. Dzisiejszy `db_public_scope` chroni tylko diagnostykę; fizyczny DB67 wymaga równie ścisłego zakresu publicznego, bez udawania pochodzenia MCP. |
| MCP i zakończenie | Istniejący protokół, same-user, sesja, request_id, brak powtórzeń, jeden worker, porządek stop/join i własność modułu | Nie dodawać opcji arbitralnego ID/adresu/Mode. Nowy hash w Pythonie/instalatorze dopiero wraz ze sprawdzonym ograniczonym Core; zgodność serwera nie dopuszcza gry. |

W aktorze odcięcie musi następować również przed post-dispatch obsługą wyników mapy/kategorii i przed cleanup, nie tylko w samym wyborze `menu_checked_call`. Minimalny worker nie może odziedziczyć `tta_stop`, `mp_clear`, `st_clear` lub innych ścieżek wymagających nieprzeniesionych obiektów. Wspólne czysto lokalne algorytmy mogą pozostać współdzielone, lecz każde ich wywołanie otwierające drogę do RPM/native wymaga sprawdzonej zależności.

Fizyczna nawigacja zachowuje wymaganie aktywnego okna gry. Diagnostyczny wariant w tle zachowuje osobny resident ticket i jednoznaczny HWND/PID/thread, bez fake key_tick i bez automatycznego focus_game. Przeniesienie Mode nie potwierdza samo tego wariantu.

## 5. Sprawdzenia przed dopuszczeniem

Fixtures adaptera mają atrapę odczytu i natywnych wywołań; nie uruchamiają gry. Rejestrują kolejność, argumenty, liczbę wywołań i brak wywołań po odmowie. Konieczne przypadki:

- kind0/kind1, primary0; odrzucenie innych indeksów/rodzin przed jakimkolwiek wywołaniem; null-model i global block; zero/false nie staje się częściowym sukcesem;
- dokładnie CurrentGUI → InputMask → VT80 → warunkowo VT90, bufor16B i te same cztery pola; różne świeże maski dla dwóch Mode; zastane A0 bez własnego zapisu;
- VT80=false zatrzymuje VT90, VT90=false odmawia, oba true dopuszczają tylko dany wariant; brak dodatkowego E0/invoke/event;
- błędny/podmieniony manager, owner, vtable lub slot; zmiana modelu pomiędzy predykatami i przed eventem; obcy wątek, sesja, pauza/generation, HWND i wygasły request;
- niegotowy TLS, nieobsadzony slot i signed index poza0..15: zero native getter/init/assert; odmowa nie produkuje zgodnego wyniku;
- nieznany descriptor tag/subkind/count odmawia przed natywnym predykatem; znane natywne zmiany cache nie są mylone ze zmianą tożsamości;
- integracja: tylko ID8/Back; wszystkie inne ID i mieszane flagi dają zero odczytów/wywołań nieprzeniesionych modułów, także w idle/pauzie/fokusie/recovery/cleanup oraz Alt+T/SI inputhook;
- ACK obu powierzchni niezależny od dokumentu, brak ACK jednej części, podmiana obiektu, timeout i utrata odpowiedzi; brak ponowienia; fizyczny wynik nie jest przejmowany przez MCP;
- regresja C0DB przez obecne fixtures/proof542F; układ badawczy DB67 nie może osłabić starej ścieżki ani dopuścić nieznanego EXE.

Po fixtures potrzebny jest celowany pomiar na właściwym wątku HWND, początkowo tylko metadanych: TLS/CurrentGUI readiness bez uruchamiania niegotowego gettera, button→manager→model→owner, sloty, rodziny deskryptorów, global block i stan powierzchni. Zewnętrzna sonda RPM z sesji65 tego nie zastępuje. Wywołanie Mode nie należy do sondy read-only.

Dopiero po tych dowodach: jedna jawna aktywacja otwarcia z pełnym zdarzeniem i świeżym ACK, jedna powrotu z zachowaniem obu tożsamości, osobno Escape, a następnie próba wariantu MCP bez foreground i ocena NVDA w potwierdzonym zakresie odczytu. Zmiana stanu przed wykonaniem unieważnia żądanie. Po odmowie zachować metadane przyczyny, bez wartości konta/zapisów i bez automatycznych prób.

Gotowość bieżąca: projekt adaptera oparty na statyce oraz metadata menu65. Niegotowe: nowy aktor/TLS, Mode w grze, stan odwrotny obu powierzchni, pełny publiczny odczyt, ACK i NVDA. W tym dokumencie nie ma dopuszczenia pełnego portu ani nowej funkcji do próby.