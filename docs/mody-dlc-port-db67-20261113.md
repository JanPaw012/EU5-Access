# Port otwierania i odczytu Modów/DLC DB67 — 13 listopada 2026

Faza pomiarowa zakończona; port DLL pozostaje w toku. Użytkownik rozszerzył
zakres z pozycji menu na **otwieranie i odczyt całego panelu**.
Edycja zestawów, pobieranie, zapisywanie,
Zastosuj i operacje konta nie należą do tego zlecenia. Zainstalowany Core2307
nadal przedstawia Mody i DLC odczytowo w menu; nie zawiera jeszcze tego portu.

[Zbiorczy wynik](../build/reports/mods-db67-measurements-20261113.json)
wiąże najważniejsze próbki i receipts hashami. Potwierdzono zwykłą drogę
UI: Mody → DLC → menu, wiązanie jednego wariantu przycisku i metadane
źródeł list. Nie jest to pełny odczyt panelu ani dowód działania nowego
aktora DLL/MCP. Gra nie jest już potrzebna do tej zakończonej fazy pomiarów.

## Deklaracje i istniejąca próbka

[Profil mods](../tools/eu5_gui_mods_profile.py), wywoływany przez wspólny
[punkt wejścia](../tools/Inspect-EU5GuiContract.py), korzysta z tego samego
sprawdzonego parsera, rozwijania using/block, kontroli plików i porównania
struktury. Lista klas jest jawna i lokalna dla profilu; nie rozszerza
dopuszczenia prostego menu/Twórców. Atrybucja CK3/MIT pozostaje w module
wspólnym. Archiwalny Text nie jest używany w tym profilu.

[Porównanie](../build/reports/gui-contract-mods-db67-20261113.json) względem
próbki20260927-142039: zgodny zewnętrzny CPdxGuiWindow/mods_gui, brak pełnego
pokrycia poddrzewa i tekstu; stan i akcje niepotwierdzone. Jeden stary
mods_gui_button wobec dwóch deklarowanych wariantów daje dwa optymalne
przypisania. Nie wybierać pierwszego pasującego przycisku. Dynamiczne
active_item/item dropdownu i wyrażenia modelu wymagają osobnego pomiaru;
parser nie oblicza ich wartości.

Bieżący mods_gui ma zakładki Mods/DLC, pole mods_search_editbox i inny
układ niż [historyczne cztery obszary](mody-dlc-odczyt-20261006.md).
Stary kontrakt pól C0DB nie jest automatycznie przyjęty. Dwa warianty
button_dlc_mods to ToggleOpenMods i złożone ustawienie żądania DLC
z ToggleOpenDLCs. Wspólna nazwa techniczna nie dowodzi tej samej akcji.

[Testy offline](../build/reports/gui-contract-offline-tests-20261113.json):
13/13 PASS. Dodano kontrolę lokalnej listy klas profilu i niejednoznaczności
bez odczytu archiwalnego Text. Pierwszy przebieg odmówił zapisu fixtures
w sandbox TEMP; poza sandboxem przeszedł, bez zmiany plików gry.

## Statyka obecnego EXE

EXE DB67/build26377361, SHA256
`DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33`.
[PE/RTTI i instrukcyjne wskazania rejestracji](../build/reports/mods-db67-static-20261113.json):
CFrontEndMainView VT CC722A8, CModsGui@NPdxModsGui VT CF091E8.
Pierwszy kandydat nazwy bez przestrzeni NPdxModsGui był odrzucony jako
missing_type, bez zastąpienia domyślnym adresem.

Ghidra w istniejącym TEMP, bez pełnej autoanalizy, eksportu ciał do projektu
lub kopiowania EXE:

- [Rejestracje](../build/reports/compat-ghidra-compat-db67-20261113-054331-34ed1306b8764612812c1769a8930cde.json):
  duży FrontendRegistration przekroczył45s dekompilacji; jego instrukcje
  pozostały dostępne. ModsGuiRegistration complete=true. Nie traktować
  timeoutu pierwszej funkcji jako kompletnej dekompilacji.
- [Sześć małych funkcji](../build/reports/compat-ghidra-compat-db67-20261113-054832-eaa1dc705d1f42f7b511f8bfd18b0dce.json):
  ToggleOpenMods wrapper6AE3E60, ToggleOpenDLCs6AE4190, IsModsOpen6AE48E0,
  SelectedPlaysetId94479D0, ClearSearchString9449790 i Show94438A0.
- [Leaf otwarcia i wrapper pomocniczy](../build/reports/compat-ghidra-compat-db67-20261113-055328-7979927cc99c430eb5943e90f5f88ea6.json):
  Frontend **+88** wskazuje CModsGui (stary kontrakt miał+80); okno pozostaje
  pod kontroler+28. Toggle rozróżnia Show/Hide i może wejść w potwierdzenie
  przy stanie zmian zestawu. Nie zastępować pełnego zdarzenia samym Show/Hide.
  Brak unwind dla leaf Hide pozostaje osobną luką; nie zgadywano jego długości.

[RTTI callbacku zmierzonego runtime](../build/reports/mods-db67-callback-type-20261113.json):
VT CCF3F38, rodzina SActionTooltipData::SCallbackImpl::SetCallback/lambda1,
metoda10=73C6440. To inna rodzina niż callback animacji CB665F8.
Pierwsza sonda poprawnie odmówiła porównania z animacją przed odczytem
wnętrza nieznanego callable. Układ capture i wiązanie ustalono poniżej.

## Sonda i sesja pomiarowa

[Kolektor](../native/db67_mods_metadata.inc) i [sonda](../native/db67_mods_probe.c)
zbierają wyłącznie ograniczone metadane publicznych widgetów/callbacków.
Nie czytają zastosowanych podpisów, wartości edytorów, nazw zestawów,
konta, SDK ani zapisów. Nie wywołują gry, nie wysyłają klawiszy i nie
dopuszczają akcji. Wynik częściowy callbacku jest oddzielony od complete
inwentarza okna. Nie interpretować action_ready=false jako gotowego adaptera.

[Końcowy build](../build/mods-probe/20261113-070311-1694931/receipt.json):
**80 kontroli PASS/-Werror**: kolektor14, binder46, katalog20. Sprawdzają
rzeczywiste funkcje na własnych fixtures: duplikaty przycisku/okna/dziecka,
obcy kontekst, złą klasę, callback i model/owner, błędną pojemność listy,
przesłanianie typed rekordu, zmianę źródła i zerowanie wyniku po odmowie.
Zatrute prywatne pola pozostają nieodczytane; game_calls/input=0.

[Build ostatniej sondy runtime](../build/mods-probe/20261113-065954-9676568/receipt.json)
miał78 kontroli. Późniejsza zmiana dotyczyła wyłącznie fixture katalogu
(dwie kontrole błędnej pojemności DLC); hashe źródeł sondy i jej modułów
pozostały zgodne. Binaria obu buildów mają osobne hashe; końcowego binarium
nie uruchamiano ponownie na grze. Wcześniejsze receipts14/46/18 zachowano.

Po zgłoszeniu „Zamykam” świeży MCP potwierdził game_not_running.
Osobno zatwierdzono [jeden nowy start](../build/reports/mods-read-start-20261113-01.json)
z niezmienionym Core2307: PID21056/creation01DD73344BD43864,
sesja4d9c1b21aab74684a673b76796d4b1c5. Pierwszy pomiar060054 nastąpił
przed utworzeniem GUI (44 odczyty); nie jest dowodem braku panelu.

[Zamknięty panel](../build/reports/mods-probe-runtime-20261113-060156-9999998.json):
155 węzłów, znormalizowane flagi26038, dwa przyciski w menu. Screen Computer
Use wykazał tester sprzętu; próba kliknięcia OK była odrzucona z powodu
lokalnego wejścia. Przy kolejnym odczycie ekran pokazywał już menu, bez
nowej akcji asystenta — nie przypisywać zamknięcia tej odrzuconej próbie.

Jedno zwykłe kliknięcie dolnego przycisku Modów przez Computer Use otworzyło
panel; kolejna obserwacja wykazała „Mody i DLC”. [Otwarty panel](../build/reports/mods-probe-runtime-20261113-060552-6119207.json):
359 węzłów, te same okno/kontekst, flagi26020. Nie wykonywano zmian zestawu.
To dowód zwykłej drogi UI i odczytu metadanych, **nie ACK MCP/nowego aktora**.
[Doprecyzowanie odmowy callbacku](../build/reports/mods-probe-runtime-20261113-060631-8454814.json)
wykazało CCF3F38 w obu przyciskach. Mierzone metadane nie zawierają ich treści.

[Ghidra callbacku](../build/reports/compat-ghidra-compat-db67-20261113-060816-36b6ba43f7fe4241b8fca073ae9cfad8.json)
potwierdziła capture+8 widget i+10 wejście do5B8D580. Próba061138 odczytała
te pola, ale założone dawne offsety wrappera/type/kind zwróciły zera:
**nie jest to potwierdzony układ statementu ani callbacku działania**.
W tym raporcie complete callbacku oznaczało tylko wykonanie odczytów;
nie używać zawiniętego RVA powstałego z zera. Sondę poprawiono, aby adres
wrappera poza obrazem dawał odmowę. Następne pomiary wykonano po przebudowie.

Po wznowieniu Computer Use i zgodzie użytkownika na krótkie wstrzymanie
lokalnego wejścia przełączono zakładkę DLC, a następnie zamknięto panel
zwykłym dolnym przyciskiem Modów. Ekran i niezależne metadane potwierdzają:

| Próbka | Węzły panelu | Flagi, dolne20 bitów (hex) | Potwierdzenie |
| --- | ---: | --- | --- |
| [Początkowo zamknięty](../build/reports/mods-probe-runtime-20261113-060156-9999998.json) |155|26038| brak otwartego panelu |
| [Mody](../build/reports/mods-probe-runtime-20261113-060552-6119207.json) |359|26020| panel po zwykłym kliknięciu |
| [DLC](../build/reports/mods-probe-runtime-20261113-062338-3984031.json) |411|26020| zakładka DLC po jednym kliknięciu |
| [Powrót do menu](../build/reports/mods-probe-runtime-20261113-062528-8776802.json) |411|26038| menu po zwykłym kliknięciu |

Adres okna i kontekst pozostały te same. **Zamknięte okno zachowało411
węzłów**; liczba dzieci ani obecność modeli nie dopuszczają odczytu treści.
Wcześniejsza próba zamknięcia z odrzuconym screenshotId i pomiar062400
pokazują nadal otwarty panel; nie są dowodem powrotu. Nie zapisano obrazów
ani wartości prywatnych. Obserwacja ekranu nie jest ACK nowego aktora.

## Potwierdzone wiązanie callbacku i modelu

[Ghidra statementu](../build/reports/compat-ghidra-compat-db67-20261113-061246-116bb12d557944409faca6dbe94a6ec6.json),
[ewaluacji primary](../build/reports/compat-ghidra-compat-db67-20261113-061927-fb7f4638c1eb4102acaf1648d6b434b6.json)
i [prepare/resolvera](../build/reports/compat-ghidra-compat-db67-20261113-062832-7f24e085844046f3a5f4a8b39acbe792.json):
capture+10 wskazuje cały SPdxDataStatement, a wyrażenie primary znajduje się
pod statement+248. W nim D0=liczba przekazanych argumentów, D4=kind,
D8=wrapper, F0=required type, F4=flaga i FC=indeks zależności. Statement
ma osobno wektor funkcji+0/stride110, literałów+380/stride30 i zależności
typów+468/stride8. Stary układ nie obowiązuje.

[Końcowa próbka](../build/reports/mods-probe-runtime-20261113-070001-9124464.json):

- Przycisk indeks0: jeden descriptor, dwa callbacki — ustawienie zmiennej
  wrapper7B92F80/typeUINT32_MAX oraz ToggleOpenDLCs6AE4190/type983/kind3.
- Przycisk indeks1: jeden descriptor i jeden ToggleOpenMods6AE3E60/type983/kind3.
  Tylko ten wariant przechodzi przygotowany binder; indeks nie jest regułą
  identyfikacji ani trwałą pozycją menu.

[Binder](../native/db67_mods_binding.inc) wymaga dokładnej rodziny callable,
metody i ownera, pustych argumentów/literałów, pojedynczej zależności oraz
jednoznacznego typed źródła. Widget+E8 prowadzi do store: rekordy+90,
stride40, type+38, tag+30, wartość+0, redirect+110. Wąski wariant obsługuje
tylko tag1 i fizyczną ścieżkę; pierwszy typed rekord przesłania przodków.
Nie omija tag0 ani obcego/zdublowanego rekordu przez szukanie wyżej.

Frontend exact VT CC722A8, owner+28=mainmenu_panel, +88=CModsGui exact
CF091E8, +28=to samo mods_gui. Dawna kontrola nazwy modelu pod+40 była
niezgodnym założeniem i została usunięta; pole nie jest czytane. Dokładna
tożsamość i owner pozostają wymagane. Wiązanie opisuje źródło także po
zamknięciu okna; **samo bound=true nie dopuszcza publikacji ani aktywacji**.

## Źródła katalogów i graf przycisku

[Gettery i wiązanie typu](../build/reports/compat-ghidra-compat-db67-20261113-063408-16ac195845074ed999c28bf7ff670fe5.json)
oraz końcowa próbka potwierdzają:

- CModsGui+78: nagłówek LocalMods, count3. Stride lokalnego rekordu pozostaje
  niezmierzony; sonda nie czyta jego elementów.
- CModsGui+C8: wektor wskaźników zestawów, stride8/count3. CPlayset VT CF098B0,
  ID+78; wybrany ID+104, fallback+F8, zastosowany zestaw+108. W tej sesji
  wybrany i zastosowany są tym samym obiektem.
- CPlayset+38: wektor3 modów, źródło getter9452080; +50: wektor4 DLC.
  Elementy mają odpowiednio VT CF09890/CF098A0 i owner+10=CModsGui.
  Dawna hipoteza owner=CPlayset dała false w065714; końcowa070001 potwierdziła
  owner=CModsGui dla wszystkich7 elementów. Nazw i stanów nie odczytywano.

[Kandydat GetGameOrderedDlcs](../build/reports/mods-db67-catalog-leads-20261113.json)
był jedynie wynikiem heurystyki instrukcyjnej. [Ghidra wrappera](../build/reports/compat-ghidra-compat-db67-20261113-064535-ef131cbc971c46ea8bc38a9eaecf9301.json)
i [celu5682970](../build/reports/compat-ghidra-compat-db67-20261113-064838-dd16ff243dfe4c168d0f28192a431928.json)
wykazały, że5682CD0 prowadzi do **pomocnika zbiorczego przełączania**, który
może zmieniać stan. Etykieta w surowych eksportach nie jest potwierdzoną
semantyką. Nigdy go nie wywołano; statyczny odczyt jego pętli potwierdził
wektor+50, lecz nie kolejność GetGameOrderedDlcs. Właściwy getter kolejności
pozostaje do analizy offline.

[Metadane katalogu](../native/db67_mods_catalog_metadata.inc) ponownie wiążą
źródło, kontrolują typy/ID/duplikaty/nagłówki i zerują wynik po odmowie.
Okno, callback, binder, katalog, elementy i graf mają **oddzielne zakresy
RDS**. Ich wyniki są diagnostyką, nie jednym atomowym czytnikiem treści.

Graf właściwego przycisku ma6 przodków włącznie z nim i6 węzłów poddrzewa.
Zewnętrzny Button ma manager i jeden descriptor; wewnętrzny Button nie ma
managera ani descriptorów. Oba: state97, propagate1/receive1; blocked0/0,
primary_mask15 dla zewnętrznego. Ogólna kontrola metadanych widgetu przeszła,
ale obecna produkcyjna propagacja dopuszcza inne zmierzone kształty ID8/16.
Ten nowy kształt nie może odziedziczyć dopuszczenia przez podstawienie ID8.
Nie zmierzono jeszcze jego pełnego NativePick, animacji, eventu i ACK.

## Pozostała praca

Przygotować osobny adapter pełnego zdarzenia otwarcia/powrotu z bramkami
HWND/Mode/pickera/propagacji/animacji i niezależnym ACK. Nie wywoływać samego
Toggle ani Show/Hide. Zakładki mają własne zdarzenia. Następnie powiązać
publiczną treść, stany, aktywną zakładkę i kolejność list z rzeczywistym
GUI/modelami, z wąską walidacją i odmową publikacji zamkniętego panelu.
Kontrolki edycji pozostają poza zleceniem. Po celowanych testach, kompilacji
i instalacji przy zamkniętej grze potrzebna będzie osobna próba DLL/NVDA.

**Gra nie jest już potrzebna do zakończonej fazy pomiarowej.** Użytkownik
otrzymał informację, że może zamknąć ją zwykłym sposobem; nie potwierdzano
jeszcze zamknięcia procesu. Na tym etapie nie zmieniono DLL, plików gry
ani konfiguracji użytkownika. Nie dodano jeszcze nowej funkcji do próby
klawiaturą; bieżący zakres instalacji pozostaje w STATUS.
