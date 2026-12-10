# Odmowa drzewa przy nazwie kontynentu — 4 października 2026

## Obserwacja i odczyt

W próbie Core61F9, PID33044/creation134355391246036178, użytkownik otrzymał
„Nie potwierdzono bieżącego drzewa krajów”. Własny log
social-profile-activation-33044-20261003-222135.txt potwierdza callback LIST
id105 na HWND28252 i list_visibility_confirmed72ms później. READid107,
tokens4–5, kończył ACT_STATE_REJECTED2 na tym samym wątku, age47ms.
Nie wywołano wyboru krajuid108 ani rozpoczęcia kampanii.

map-country-tree-failure-33044-20261004.txt: źródło1714, lista known/open,
Vars generation2, surface1, fokus118/120NULL, nativecalls0. To późniejszy
RPM; sam nie dowodzi stanu podczas callbacka. Code2 łączył wiele bramek.

Root zidentyfikował fixedRVA0xB8140 własnego mailboxa61F9 z własnego listingu
kompilatora i unikalnej funkcji0x36260 w własnym PE. Serial41024, count41036,
headercount13224 i first41032 mają niezależne zgodne odniesienia RIP.
tools/Locate-OwnCountryMailbox.py wymaga exactSHA256 i jednej zgodnej
lokalizacji. To analiza własnej DLL, bez kopiowania binariów gry.

native/map_country_mailbox_probe.c odczytuje wyłącznie fixed ownjob po
exactPID/creation, hashach EXE/Core i module size; dwa stabilne odczyty.
Nie wykonuje nativecall, zapisu, injection ani skanu. Treści caption nie
kopiuje: sprawdza jedynie obecność pierwszego codeunit. Nie odczytuje
prywatnych formularzy/konta. Raport country-mailbox-33044-20261004.txt:

- serial2, first0, count16, completed0, ready0;
- cachedMapDocument i SourceHeader dokładnie równe świeżym, zero różnic;
- pierwszy member i geografia current1/known1, countryname obecna;
- continentname i subcontinentname puste, następne elementy nieruszone;
- actual GeoVT+60=6B3090, slot+78 stare gettery, +88 nowe.

To umiejscawia odmowę po udanym odczycie nazwy kraju, podczas kontynentu.
61F9 nie zachowywał wewnętrznego kodu parsera; nie przedstawiać nowej
diagnostyki jako historycznie odczytanego name_failure7.

## Kontrakt i poprawka

Root wykorzystał istniejącą Ghidrę z3października, potem celowaną analizę
zgodnego EXE C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF
w istniejącym TEMP. Bez pełnej autoanalizy, importu gry do workspace i
wywołań funkcji w EU5. Nowe raporty:

- geography-plain-name-ghidra-20261004.txt: stare sloty+78/+80 przechodzą
  przez A6C5D0, który formatuje klucze DESC_KEY/KEY_LOC;
- geography-no-tooltip-ghidra-20261004.txt: pełne funkcje **4B61E70** i
  **4B62AA0**, complete=true; lokalizują sam klucz model+8 przez352CE10;
- continent/subcontinent-no-tooltip-instructions-20261004.txt:
  dokładne130B .pdata, modelRCX, outputRDX zachowany wRBX, wynikRAX=output.

W polskiej i angielskiej game/main_menu/localization/tooltip_structs
linia185/183 zawiera game_continent_struct/game_sub_continent_struct z
`#TOOLTIP:CONTINENT,...` / `#TOOLTIP:SUB_CONTINENT,...`. Stare gettery są
rzeczywistymi getterami nazwy z otoczką, nie zwykłym końcowym podpisem.
Parser ng_plain_rich_text odmawia nieustalonego engine markerTOOLTIP.
Łączny dowód kodu, zasobów i retainedjob wskazuje ten błąd formatu.

Poprawka używa vslot+88 z dokładnymi VT66B62E0/66B2880, sprawdza także
native validator slot60=6B3090. Country3832790 pozostał. Nie wypowiadamy
kluczy lokalizacji i nie rozszerzamy parsera na nieustalone znaczniki.
Nativegettery i cleanup wyłącznie na HWND; freshidentity, focus/pause,
generation, header/member/geography i ownership nadal obowiązują.

Dodane liczbowe batchstage1–26 oraz formatterfailure1–10, kind, length,
tag15. Log tylko przy odmowie, zgodnym serialu i przed ACT_DONE, bez
payloadów; failure formattera interpretować dla batchstage17–19. Nie ma
retry ani częściowego drzewa. Błąd nadal blokuje wybór i podaje instrukcję
Escape do kontrolek mapy. SI_INPUT_ACTIONS_ENABLED=0 zachowany.

## Weryfikacja i instalacja

Core/ProductionProbe Werror, jeden celowany przebieg names85/catalogue42/
transport1464 = **1591 PASS**. Fixtures używają własnych modeli i native
substitutes; rozróżniają odmowy, timeout/fokus, wyjątek i cleanup. Izolowany
namesfixture nie udaje pełnego produkcyjnego parsera. Nie ponawiano
niezmienionych testów drzewa, selekcji ani UI. Review statyczny bez usterek
blokujących. Odczytu wszystkich1714 nazw i NVDA nie potwierdzono jeszcze.

Po „Zamykam” świeży EU5ProcessCount0, exactEXE i manifest4. Sandbox odmówił
zapisu do binaries; Core61F9 i manifest były ponownie zgodne. Zgoda terminalowa
została odrzucona przez użytkownika, a potem ponowiona na jego jawne polecenie.
Updater zachował i zweryfikował backup61F9/manifestu **20261004-004216-021**,
ponownie sprawdził zamkniętą grę i wymienił tylko Core. NowySHA256:
**73789815D35130EA4BC3634CF485AF8C13C60FE9BEDAEE70AA8F5725744349BC**.
Preservedcopy build/EU5AccessCore.7378-country-plain-names.dll. Pozostałe
3pliki i proxy2s/60s narrow zachowane, bez OCR/news/pomocnika.

Pin7378/CheckOnlyPASS. Po świeżej jednorazowej terminalowej zgodzie bez
prefix wystartowałPID22292/creation134355410920430023 o22:44:52.0430023UTC
(00:44Warszawa4października). Proces i zainstalowany7378 ponownie odczytane.
Próba pełnego drzewa i Enterkraju jest oczekiwana. Po wyborze publiczny panel
do pomiaru, bez rozpoczęcia kampanii. Każdy kolejny start ma osobną zgodę.
