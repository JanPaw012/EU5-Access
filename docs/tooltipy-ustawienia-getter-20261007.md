# Tooltip opcji Ustawień — droga od modelu do tekstu, 7 października 2026

Pierwszy zakres nowego zlecenia: opis jednej opcji już dostępnych Ustawień,
bez kampanii, myszy i aktywowania zwykłej akcji. Przygotowano statyczny
kontrakt oraz ograniczoną sondę. Nie wdrożono jeszcze widoku mowy/powrotu.

## Świeża kontrola i źródła

EXE w `C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe`,
FileVersion 1.0, SHA256 C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF.
Odczyt procesów nie wykazał EU5. CheckOnly nowego launchera14 sprawdził
manifest Active i hashe czterech własnych zainstalowanych plików CoreDBED.
Jednorazowa zgoda terminalowa na start została odrzucona; gry nie uruchomiono.
Bez wymiany DLL, zmian konfiguracji lub modów.

Ghidra12.1.4, istniejąca baza `TEMP/eu5-ghidra-static/EU5Static.rep`.
Brakowało pliku znacznika `.gpr`: odtworzono pusty znacznik obok zachowanej
bazy, bez importowania EXE i bez pełnej autoanalizy. Narzędzie cofa transakcję.
Raporty zdekompilowanych ciał pozostają wyłącznie w TEMP:
`settings-tooltip-registration-20261007.txt`,
`settings-tooltip-getter-path-20261007.txt`,
`settings-tooltip-entry-construction-20261007.txt`.
Funkcje raportowane complete=true. Sandbox powodował AccessDenied javac;
celowany przebieg getter-path wykonany poza sandboxem zakończył się poprawnie.

Własne instrukcje/metadane w `build/reports/settings-tooltip-*-20261007.txt`
oraz survey `settings-tooltip-getters-api-20261007.json` to PE/Capstone,
oddzielne od Ghidry. Nie kopiowano plików gry ani ciał funkcji do projektu.

## Kontrakt statyczny

- Definicja EU5 `game/main_menu/gui/settings/setting_types.gui`, typ
  `jomini_setting_title`: źródło `setting_title`, TEXT `PdxSetting.GetTitle`,
  treść podpowiedzi `PdxSetting.GetTooltip`. Tooltip osobno zawiera nagłówek
  zastosowania natychmiast/przy zapisie/po restarcie i warunkowe
  `GetRelationDisabledReason`/`GetBlockedReason`. Sam body nie jest pełnym
  dokumentem podpowiedzi.
- Rejestracja GetTooltip39FC30 wiąże wrapper2B174C0. Wrapper przekazuje
  getter6CAB60 do dispatchera1F61110. Getter jest czystym zwrotem `this+20`.
  Dispatcher opakowuje wskazaną wartość typem93E000→75C4928.
- Metadane PE: 75C4928/VT62B0528 to
  `PdxAnyImpl::SAnyType<CUTF8String>`. To inny descriptor niż zwykły
  CString75C46C8/VT6296788. Wspólny destructor88A880 sprawdza tag bajtu+F
  i zwalnia heap według 16-bajtowego układu używanego przez istniejący
  `pdx_read_utf8`. Nie należy wywoływać dispatchera z wymyślonym writerem
  ani zwalniać alokacji należącej do GUI.
- W istniejącym kontrakcie PdxSetting jest supplied GUI entry1532
  (alias46), z actual CPdxSetting w entry+30. Getter opisuje pole
  **entry+20**, nie actualSetting+20. Powiązanie musi przejść istniejące
  st_item_current: selected page, grupa/członkostwo, typed title/control,
  actual setting i świeża wartość. Sam odczyt adresu lub nazwa nie wystarcza.
- Statyka uzasadnia próbę wąskiego odczytu CUTF8String bez otwierania
  natywnego widgetu. Nie dowodzi niepustej, kompletnej i aktualnie
  sformatowanej treści w żywej sesji. Nie ustalono jeszcze zmian treści
  zależnych od wartości ani wszystkich wrapperów/odnośników.

## Przygotowana sonda i sprawdzenie

`native/settings_probe.c` raportuje teraz SETTINGS_TOOLTIP_TEXT dla
rzeczywistych BOOL/INT/FLOAT/ENUM. Dwie próbki body entry+20 oraz
st_item_current przed/po muszą być zgodne. Limit8192 bajtów UTF-8;
przekroczenie limitu odmawia zamiast obcinać. Raport zawiera tylko verified,
długość, liczbę linii i znaczników, bez payloadu. STRING, przypisania oraz
pola konta nie są źródłami tego odczytu. Sonda nie wywołuje getterów,
callbacków, mowy ani setterów; wynik nie staje się bramką obsługi DLL.

Kompilacja Zig z Wall/Wextra/Werror PASS:
`build/EU5AccessSettingsTooltipProbe.exe`. Nie wykonano pomiaru runtime,
fixtures nowej funkcji ani oceny NVDA. Dotychczasowe testy pdx_read_utf8
nie są dowodem treści tooltipu. Produkcyjna CoreDBED pozostaje bez zmian.

Po tym badaniu użytkownik wybrał Alt+T, jeśli nie jest zajęte przez grę,
oraz panel z dwiema listami i stosem zagnieżdżeń. Tab/Shift+Tab przełączają
treść i jej podpowiedzi; Enter otwiera dziecko, Escape wraca o jedną
warstwę, a z ostatniej do źródłowego ekranu/elementu.
[Pełne uzgodnienie](uzgodnienia-obslugi.md#tooltipy--uzgodniony-panel-i-zagnieżdżenia).
To kontrakt planowanej obsługi, nie wdrożenie skrótu lub widoku.

## Alt+T — zakres kontroli przypisań

Odczyt statyczny z 7 października, przy ponownie zgodnym EXE i manifestowym
buildid24187685: sprawdzono8 `.shortcuts`,661 `.gui` i12 `.profile`
w instalacji; plików `.input` nie znaleziono. Brak literalnego Alt+T/T+Alt.
`game/loading_screen/input_profile/default.profile:687–693` wiąże
mapmode_slot_5 ze scancode23/T i modifier=ctrl, czyli Ctrl+T;
T potwierdza `_input_profile.info:108`. Alt w tym profilu występuje
przy C oraz strzałkach. Nie zmieniono żadnego przypisania.

To potwierdza Alt+T jako kandydata, **nie pełny brak konfliktu**.
Historyczny model miał193 akcji mapy wobec86 w profilu domyślnym
(`build/reports/settings-input-contract-20261003.md:17,31`), więc przed
wdrożeniem potrzebny jest wąski odczyt aktywnych przypisań w bieżącym
modelu. Nie odczytywano prywatnych nazw/plików profilu użytkownika ani
nie zgadywano ich ścieżki. `settings_input_io.inc` nie ma dowiedzionego
resolvera ścieżki OS. Dynamiczne skróty modów i konflikty NVDA nie zostały
potwierdzone tą kontrolą.

Własny hook obecnie nie obsługuje T w navigation_key; Alt jest blokującym
modyfikatorem input_key_modifiers. Implementacja wymaga osobnej obsługi
Alt+T i poprawnego down/up, przy zachowaniu skrótów systemu/NVDA,
Ctrl+Shift+F12 oraz kwarantanny przypisań. Nie wystarczy dodanie T do
zwykłych klawiszy nawigacji.

## Jeden następny krok

W uruchomionej za nową zgodą grze lub grze uruchomionej przez użytkownika
otworzyć dostępne Ustawienia i wykonać jeden ograniczony pomiar sondą
z aktualnym PID/creation oraz zgodnym EXE. Bez hover/OCR i zmiany wartości.
Potwierdzić niepusty opis i reprezentatywny format, następnie przygotować
widok treści z nagłówkiem zastosowania, świeżą walidacją źródła, anulowaniem
na zmianę modelu/fokusu/pauzę i zachowaniem pozycji po powrocie. Wyjątek
jednego własnego tooltipu nie rozszerza się na obce popupy/modalność.
