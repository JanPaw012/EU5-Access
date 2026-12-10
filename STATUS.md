# Status EU5 Access — 10 grudnia 2026

## Core 3F6C z angielskim odczytem zainstalowany na 5427

Adaptacyjny czytnik rozpoznaje angielskie i polskie podpisy.
Menu weryfikuje język spójny dla rozpoznanych pozycji. Tester
porównuje tytuł, wstęp i przycisk w jednym języku. W próbie 7E7E
gra pokazała angielski interfejs. Sonda wykryła wspólną bramkę pustych
dialogów, która nadal wymagała starej tablicy metod. Po poprawce
sonda przypisała dziewięć angielskich podpisów i potwierdziła tryb menu
w sesji 20356. 146 kontroli Core i 42 menu. Kopia 7E7E jest dostępna.

Przed startem zmieniono wyłącznie `System.language` na `l_english`.
Gra zapisała wersję ustawień bez jawnego klucza języka i wyświetliła
angielski tester oraz menu. Gra jest zamknięta. Następny krok to
odsłuch NVDA po zwykłym uruchomieniu wersji 3F6C.
[Kontrakt i próby](docs/odczyt-adaptacyjny-20261210.md#odczyt-po-angielsku) ·
[Instalacja i kopia](build/reports/core-adaptive-english-dialog-install-20261210.json).

## Pierwszy adaptacyjny Core 06C2 na 5427

DLL próbuje rozpoznać typy GUI i rejestr kontekstów przy starcie.
Na 5427 test pliku odnalazł wymagane typy i trzy kandydatury
rejestru. W grze dwa zgodne konteksty z korzeniami i korzeniami
tooltipów muszą wskazać jeden rejestr. Kompilacja przeszła 135 kontroli
Core i 42 menu. Kopia 0AA6 jest dostępna. Gra była zamknięta przy
instalacji. Następny krok to próba odczytu w grze na 5427.
[Mechanizm i wyniki](docs/odczyt-adaptacyjny-20261210.md).

## Diagnoza utraty odczytu po aktualizacji

Steam wskazuje build 27086590, a zainstalowany EXE ma SHA-256
`54277FB590B96577C3E9DF92F9B9EDD5BA308583518464850008F003E7059B73`.
Core 0AA6 i komplet własnych plików są zgodne z manifestem dla
build 26655995, EXE `5D52`. Log proxy z 10 grudnia, 21:21 czasu
polskiego, potwierdza załadowanie DLL. Migawka procesu potwierdziła
zamkniętą grę. Sprawdzenie SHA-256 kończy uruchamianie czytnika przed
instalacją nawigacji. Próba poprawek 0AA6 w grze pozostaje otwarta.

Istniejący warsztat offline znalazł 16 z 16 typów RTTI. Wszystkie
główne tablice metod zmieniły RVA. Katalog wykazał 20 zmienionych
plików GUI, trzy odmowy parsera oraz 15 powierzchni do ponownego
sprawdzenia. Pakiet kandydatów nie przeszedł jeszcze weryfikacji pól,
ABI ani działania w grze. Następny krok to potwierdzenie fundamentu
odczytu menu na 5427, przed oddzielnym dopuszczeniem akcji.
[Porównanie buildów](build/reports/gui-update-27086590-20261210.json) ·
[Procedura aktualizacji](docs/metoda-kontraktow.md#po-aktualizacji-exe).

## Core 0AA6D8F939D3 z próby na EXE 5D52

Przywrócono zastosowane podpisy stopki i wiązanie czystego „Zamknij”.
Sonda Grafiki potwierdziła również powiązania i warunki sprawdzenia
trafienia pola wyboru, listy i suwaka. 122 kontrole Core i 42 menu.
Zachowano kopię 0A1C. Ostatnie sprawdzenie objęło lokalne kontrole
i odczyt metadanych. Aktualizacja EXE przerwała próbę z NVDA.
[Wyniki pomiarów](docs/wspolny-frontend-5d52-20261209.md#poprawka-odczytu-i-edycji-ustawień) ·
[Instalacja i kopia](build/reports/core-5d52-settings-repair-install-20261209.json).

## Poprzedni Core 0A1C6CCB9EFD

Sonda w sesji PID 21164 potwierdziła, że podczas pokazywania Twórców
gra ukrywa panel menu. Poprawiona kolejność rozpoznania zachowuje
odczyt i Wstecz w Twórcach. Odczyt menu może korzystać ze świeżych
podpisów także przy odmowie rozpoznania opcjonalnego celu akcji.
Do Entera podłączono zmierzone „Ustawienia”, „Osiągnięcia” i „Wczytaj
grę”. 121 lokalnych kontroli Core i 42 menu. Kopia ECD7 jest dostępna.
Użytkownik potwierdził Twórców oraz otwieranie, odczyt i zmianę kart
Ustawień. Edycja wartości i stopka wymagały poprawki.
[Wyniki pomiarów](docs/wspolny-frontend-5d52-20261209.md#poprawka-menu-i-twórców) ·
[Instalacja i kopia](build/reports/core-5d52-menu-repair-install-20261209.json).

## Poprzedni Core ECD7B186EDA4

Wspólny kolektor drzewa zastępuje osobne czytniki treści czterech ekranów.
Kandydat dodaje Lewą/Prawą dla zwykłego suwaka float i standardowego
selektora, Enter dla grup osiągnięć i zapisów, filtr wersji zapisu
oraz wybór rekomendowanego kraju. Grupy zapisów czytają rzeczywiste
widoczne wiersze po kolejności. Kompilacja z Werror przeszła 111
kontroli Core i 42 menu. Instalacja na EXE 5D52 została zweryfikowana
9 grudnia. Zachowano kopię Core 2776 i poprzedniego manifestu.
[Zakres i dowody](docs/wspolny-frontend-5d52-20261209.md#wspólny-kolektor-i-edycja-wartości) ·
[Instalacja i kopia](build/reports/core-5d52-unified-frontend-install-20261209.json).

## Kandydat 8569FAF726EE

Zbudowano próbną edycję pól wyboru, natywne „Odrzuć” i „Zapisz”,
filtry i zamknięcie Osiągnięć oraz „Wstecz” na obu ekranach zastępujących
menu. Kompilacja z Werror przeszła 102 kontrole Core i 42 menu.
Na tym etapie kandydat pozostał w projekcie, a instalacja zawierała Core 2776.
Suwaki, listy rozwijane, rozwijanie grup, obsługa zapisów i wybór
rekomendowanych krajów wymagają dalszych wiązań. Następny krok to wspólna
próba nowego kandydata po jego instalacji. [Zakres i dowody](docs/wspolny-frontend-5d52-20261209.md#próbna-edycja-i-akcje-frontendu).

## Poprzedni Core 2776

**Core 2776739DCF77 był zainstalowany na EXE 5D52 / build 26655995.**
Wspólna kontrola trafienia obejmuje dokładny typ paska przewijania
użyty w zakładkach. Sonda przed poprawką odmawiała na tej klasie,
a po poprawce potwierdziła całą ścieżkę trafienia karty Dźwięk.
Budowa dała 88 kontroli Core i 42 menu. Kopia 80E3 jest dostępna
do wycofania. Następny krok to fizyczna próba Entera na karcie.
[Dowody](docs/wspolny-frontend-5d52-20261209.md#stan-pól-wyboru-karty-i-zamknięcie-ustawień).

## Bazowy Core 80E33D0F4187

Użytkownik potwierdził odczyt stanu pola wyboru w 4451. Obie akcje
Enter zostały odrzucone przed naciśnięciem. W 80E3 dopuszczono jawnie
dwa wiązania Ustawień we wspólnej bramce i potwierdzono ich materiał
oraz dźwięk krzyżyka. Budowa dała 87 kontroli Core i 42 menu.
Kopia 4451 jest dostępna do wycofania. Użytkownik potwierdził zamknięcie
panelu, a Core potwierdził wynik GUI. Zmiana karty zatrzymała się na
wspólnym sprawdzaniu trafienia. [Dowody](docs/wspolny-frontend-5d52-20261209.md#stan-pól-wyboru-karty-i-zamknięcie-ustawień).

## Bazowy Core 44519ABC0856

9 grudnia przygotowano stan pól wyboru, Enter na kartach Ustawień
i zamknięcie czystego panelu. Sonda potwierdziła dwa stany checkboxa,
zmianę aktywnej karty z Grafiki na Dźwięk i wiązania sześciu kart
oraz krzyżyka. Budowa dała 87 kontroli Core i 42 czytnika menu.
Kopia 712B jest dostępna do wycofania. Start po jednorazowej zgodzie
potwierdził obecność Core i klienta NVDA. [Dowody](docs/wspolny-frontend-5d52-20261209.md#stan-pól-wyboru-karty-i-zamknięcie-ustawień).

## Bazowy Core 712B7A406D3D

9 grudnia dodano odczyt treści Ustawień i Osiągnięć oraz ekranów
Wczytaj grę i Rekomendowane kraje. Sonda potwierdziła dwa warianty
Ustawień, oba filtry Osiągnięć i oba ekrany zastępujące menu.
Budowa dała 81 kontroli Core i 42 czytnika menu z `-Werror`.
Instalator zachował kopię 2706, a start potwierdził obecność 712B
i klienta NVDA. Użytkownik potwierdził odczyt treści Ustawień i zgłosił
brak stanu pól wyboru oraz aktywacji kart i zamknięcia.
[Zakres i dowody](docs/wspolny-frontend-5d52-20261209.md).

## Bazowy Core 27069669E479
9 grudnia próba dodała odczyt nagłówka i zakładek Ustawień oraz Osiągnięć
wspólnym czytnikiem. Budowa dała 69 kontroli Core i 42 czytnika menu
z `-Werror`. Instalator zachował kopię FF90. Start potwierdził obecność
2706 i klienta NVDA. Sonda potwierdziła siedem zakładek Ustawień i dwie
zakładki Osiągnięć oraz odmowę odczytu Osiągnięć pod testerem sprzętu.
Użytkownik potwierdził Home, dół i End z NVDA w obu oknach. Mysz i sonda
potwierdziły, że Wczytaj grę i rekomendacje zastępują menu, a powitanie
Nowej gry otwiera się w jego poddrzewie.
[Zakres i dowody](docs/wspolny-frontend-5d52-20261209.md).

## Bazowy Core FF9014C091C4

9 grudnia użytkownik potwierdził przejście menu → Twórcy → menu
klawiaturą. Niezależny odczyt potwierdził powrót do menu przez ACK.
FF90 obsługuje także Escape z Twórców, bez osobnego odbioru tego klawisza.
Budowa dała 60 kontroli Core i 42 czytnika menu z `-Werror`.
Kopia CDD7 jest dostępna do wycofania. [Dowody](docs/tworcy-aktywacja-5d52-20261202.md).

## Bazowy Core CDD70D912805

9 grudnia użytkownik potwierdził odczyt testera, zamknięcie go przez
Enter na „OK” i przejście do odczytu menu. Core potwierdził skutek,
a sonda w tej samej sesji odnalazła 9 zwykłych przycisków menu.
Kopia AFFA jest dostępna do wycofania.
[Zakres i dowody](docs/wspolna-nawigacja-5d52-20261208.md).

**9 grudnia — wspólne rozpoznawanie okien przed kampanią.** Nowa sonda
odczytuje korzenie i warstwy na 5D52. W osobnych sesjach odróżniono
priorytet testera od podłączonego menu i kontenera ładowania bez wymiarów.
Kolektor sprawdzono offline na złożonym przycisku Twórców, 250 kontroli.
Mysz potwierdziła menu → Twórcy → menu w jednej sesji 5D52. Sonda
odnalazła złożony „Wstecz” i potwierdziła oba przejścia. Ten wynik
posłużył do weryfikacji warunków próbnego aktora FF90.
[Wyniki i ograniczenia](docs/wspolny-frontend-5d52-20261209.md).

## Bazowy Core AFFA0CD98658

Nawigacja obejmuje dodatkowe pozycje menu: Kontynuuj, Mody i DLC, pozycje
widocznego wariantu konta, wersję i sumę kontrolną. Budowa: 43 kontrole
Core i 42 czytnika menu, `-Werror`. Instalator zweryfikował EXE,
cztery własne pliki i kopię 4EA3 do wycofania.
[Kontrakt, pomiar i instalacja](docs/zamykanie-testera-5d52-20261202.md).

Użytkownik potwierdził zamknięcie przez Escape i odczyt menu na 4EA3
oraz zamknięcie przez Enter na OK i odsłuch Kontynuuj, wersji i sumy
kontrolnej na AFFA.

Rozpoczęto [port aktywacji Twórców](docs/tworcy-aktywacja-5d52-20261202.md).
W odsłoniętym menu sonda potwierdziła podpis, model, prosty deskryptor,
geometrię, trzy ścieżki pickera, stan zdarzenia i animacji oraz HWND,
TLS i gotowość wejścia. Następny krok to próba pełnej aktywacji Twórców
z potwierdzeniem obu powierzchni. Gra nie jest potrzebna do zakończonych
pomiarów.

**8 grudnia — przegląd nawigacji gomods1/ck3_access.** Kod commitu
`62a0c00c` potwierdza wspólny kolektor pozycji dla zwykłych okien oraz
wyjątki dla HUD i mapy. Przegląd statyczny, bez prób w CK3, EU5 i NVDA.
Ocena wskazała publiczną sekcję Ustawień jako możliwą próbkę porównawczą.
[Ocena i źródła](docs/ocena-gomods-ck3-nawigacja-20261208.md).

**8 grudnia — próba wspólnej nawigacji testera i menu.** Offline kolektor
odnalazł 1 przycisk testera i 9 przycisków menu, 210 sprawdzeń. W 5D52
potwierdzono powiązanie „OK” po usunięciu popupu przez odsunięcie wskaźnika.
Po zamknięciu testera w tej samej sesji potwierdzono 9 przycisków menu,
ich źródła podpisów i kolejność. Próbny Core CDD7 przeszedł 50 + 42
sprawdzenia z `-Werror` i został zainstalowany przy zamkniętej grze.
[Zakres i dowody](docs/wspolna-nawigacja-5d52-20261208.md).

## Potwierdzony odczyt 5D52 w CCDC

Przywrócono odczyt testera, dziewięciu publicznych podpisów i 2312 wierszy
Twórców. Sonda potwierdziła także odmowę po zamknięciu dokumentu, a
użytkownik potwierdził odsłuch testera w nowej instalacji. Budowa: 29
kontroli PASS/-Werror. Instalator zweryfikował EXE, cztery własne pliki
i kopię Core2307. Nowa DLL oraz klient NVDA zostały załadowane.
[Port odczytu i zakres prób](docs/port-odczytu-5d52-20261202.md).

Góra/Dół i Home/End służą do odczytu, Ctrl+Shift+F12 przełącza pauzę.
W tej wcześniejszej wersji Enter i Escape pozostawały po stronie gry.

## Stan przed instalacją CCDC

**Core2307 niezgodny z bieżącym EXE 5D52.** Świeżo sprawdzono SHA256
czterech własnych plików i bramkę DB67. Narzędzia aktualizacji zastosowano
do 13 wcześniej badanych powierzchni przed kampanią. Trzy mają celowane
porównania offline, pozostałe aktualne kotwice lub wersjonowany dowód
historyczny. Potwierdzono ponownie 16 wspólnych i 4 dodatkowe kandydaty
RTTI oraz statycznego świadka Textbox `+3C0`. Zgodność pól na żywych
obiektach i aktywacja pozostają otwarte. [Wynik i dowody](docs/weryfikacja-frontendu-5d52-20261202.md).

W tej wcześniejszej fazie DLL i jej bramki pozostały bez zmian. Późniejsze
pomiary w grze są opisane powyżej.

**Katalog GUI i mechanizm porównywania po aktualizacji gotowe.** Lokalny
Steam build 26655995 / EXE **5D52D6329A34**: 690 plików, 340 kandydatów na
samodzielne okna, 14 powiązanych wpisów historycznej obsługi i 3 odmowy
parsera. Tester sprzętu ma osobny wpis. Porównanie statyczne z DB67
potwierdziło przesunięcie 16/16 tablic RTTI przy zachowaniu typów
i hierarchii. 8 testów katalogu i porównań oraz 4 testy RTTI przeszły.
[Katalog, wyniki i polecenia](docs/katalog-i-aktualizacje-gui.md).

Poniżej stan wcześniejszego profilu DB67.

# Status EU5 Access — 13 listopada 2026

## Zainstalowany dokument Twórców i uzupełnienia menu

**13 listopada — faza pomiarowa Modów/DLC zakończona.** Po osobno
zatwierdzonym starcie PID21056/Core2307 zmierzono zwykłe otwarcie, zakładkę
DLC i powrót do menu przez Computer Use oraz niezależną sondę metadanych.
To samo okno: zamknięte155 → Mody359 → DLC411 → zamknięte411 węzłów;
zachowane dzieci nie dowodzą otwartego panelu. Potwierdzono jednoznaczny
callback/model i źródła list:3 wybrane mody i4 DLC, bez odczytu ich treści.
[Raport właścicielski](docs/mody-dlc-port-db67-20261113.md),
[zbiorcze dowody i hashe](build/reports/mods-db67-measurements-20261113.json).

Warsztat: profil offline13 PASS; kolektor, binder i metadane katalogu
**80 kontroli C PASS/-Werror**. Moduły badawcze nie są włączone do Core.
Nie potwierdzono jeszcze pełnego odczytu panelu ani natywnego aktora/MCP
Modów. **Nie wymieniono DLL w tej fazie.** Gra nie jest już potrzebna
do zakończonych pomiarów i można ją zamknąć zwykłym sposobem; nie
potwierdzano jeszcze zamknięcia procesu po tym komunikacie.

**Core2307941AC9ED**, EXE DB67/build26377361. Przywrócono pełny dokument
Twórców oraz odczyty Kontynuuj, publicznego GUI konta, Modów i DLC,
wersji i sumy kontrolnej. Konto tylko w prywatnej mowie, bez wartości
w logach/sondach. Natywne akcje menu nadal ograniczone do Twórcy/Wstecz;
wersja i suma mają własne kopiowanie Enterem. Pozostałe okna czekają na port.
[Kontrakt, dowody i granice](docs/tworcy-menu-odczyt-db67-20261112.md).

Runtime poprzedniej BBFD: **MCP otworzył Twórców w tle z ACK**. Powrót MCP
odmówił przed zdarzeniem; zwykły Wstecz przez Computer Use wrócił do menu.
Sonda wskazała własny zwykły tooltip Back w context+1CC. Nowy wąski wariant
dopuszcza tylko taki potwierdzony popup; NativePick i pozostałe bramki nadal
obowiązują. Dokument zmierzono:2312 wierszy, po zamknięciu odmowa. Dodatki
menu potwierdzono odczytowo, konto wyłącznie metadanymi, bez jego wartości.
Nie jest to jeszcze odbiór NVDA ani dowód fizycznej aktywacji nowej DLL.

[Budowa](build/db67-stage-20261112/20261112-171221-642/receipt.json):
**69465 PASS /13 fixtures /-Werror**, audyt/link tego samego IR; MCP28 PASS.
[Instalator](build/reports/db67-stage-install-20261112.json) sprawdził
zamkniętą grę, EXE i4 własne pliki; wymienił tylko Core.
Kopia BBFD: `build/inprocess-backups/20261112-161310-3380182-db67`.

Następny krok: **przygotować adapter otwarcia/powrotu Modów i czytnik
nowego układu**, zaczynając od analizy brakujących źródeł offline.
Pełne zdarzenie, picker, potwierdzenie wyniku i odmowa odczytu zamkniętego
panelu wymagają osobnej próby nowej DLL. Odbiór NVDA Core2307, fizyczne
Twórcy/Wstecz/Escape i prywatny odsłuch dodatków menu również pozostają
do potwierdzenia. Nie trzeba powtarzać udanego odczytu testera.

Poniżej pozostaje historyczny stan instalacji z 11 listopada.

# Status EU5 Access — 11 listopada 2026

## Zainstalowany ograniczony Core DB67

**Core362D98CD7381 zainstalowany** dla Steam build26377361 / EXE DB67ACCA.
Przy zamkniętej grze sprawdzono EXE i cztery własne pliki, wymieniono tylko
Core0217, zweryfikowano kopię i nowy manifest. [Receipt instalacji](build/reports/db67-stage-install-20261111.json).
Kopia Core0217 i pozostałych własnych plików: `build/inprocess-backups/20261111-093324-7924921-db67`.
Proxy, Controller Client i licencja mają poprzednie hashe.

Zakres: odczyt menu **ID1–9**, aktywacja **Twórcy/Wstecz**, fizyczny
Enter/Escape oraz diagnostyczne MCP bez wymogu OS foreground. Pozostałe
akcje menu i okna oraz pełny dokument Twórców **nie są jeszcze przeniesione**.
Klawisze: Góra/Dół, Home/End; Enter na Twórcach/Wstecz; Escape w Twórcach;
Ctrl+Shift+F12 pozostaje pauzą. Po ACK: „Twórcy otwarci” albo „Powrót do menu
potwierdzony”. Inne akcje dają jawną informację o ograniczeniu etapu.

[Budowa Core](build/db67-stage-20261111/20261111-101714-004/receipt.json):
**68178 PASS / 9 fixtures / -Werror**, audyt definicji IR i link tego samego IR.
Pointowy preflight kontroluje tylko gałęzie możliwe dla rzeczywistego punktu;
NativePick nadal musi trafić właściwy przycisk. Getter animacji obsługuje
zmierzony pusty batch158 przez natywny alokator, z proof źródła pomiędzy
press/release. Zachowane bramki stanu, modalności, fokusu, wątku, TTL i ACK.
[Pełny raport i ograniczenia](docs/zgodnosc-eu5-db67-20261111.md).

Serwer ma profile par EXE/tag C0DB i DB67: **28/28 testów PASS**, w tym
własny named pipe, bez kontaktu z EU5. Świeży proces kodu MCP potwierdził
pochodzenie nowej instalacji. Proces serwera uruchomiony przed zmianą źródeł
musi je wczytać ponownie; dostępny jest też jednorazowy klient STDIO.
**Nie wykonano jeszcze startu, aktywacji DLL/MCP w grze ani odbioru NVDA.**
Nie deklarować ukończenia całego portu lub działania wszystkich okien.

Pomiary sesji65 potwierdziły odczyt9 podpisów oraz Twórcy otwarci → zamknięci
przez Computer Use/Wstecz. Natywny Escape nie zamknął panelu w jednej próbie
bez tej DLL. To wcześniejsze dowody GUI, nie odbiór Core362D.
Narzędzia offline i [wyniki CK3](docs/ck3-zgodnosc-aktualizacje-20261111.md) pozostają.

Następny krok: osobna próba uruchomienia Core362D — menu, Twórcy, Wstecz,
Escape oraz MCP w tle i ocena NVDA. Każdy start asystenta wymaga nowej,
jednorazowej zgody terminalowej. **Gra jest obecnie zamknięta i nie jest
potrzebna do zakończonej instalacji.** Nie uruchomiono jej automatycznie.

### Stan instalacji przed portem

11 listopada: sześć narzędzi MCP jest dostępnych bezpośrednio w Codex.
Na początku etapu `eu5_status` odpowiedział `game_not_running`; ten wynik poprzedza start sesji65.
Odczyt instalacji wykazał nowy Steam build **26377361**, EXE **DB67ACCA…**
(272090232 B, FileVersion 1.0). Dotychczasowy kontrakt i manifest wymagają
builda 24187685 / **C0DB888D…**. Wywołanie samej kontroli pochodzenia
`Provenance.install()` poprawnie odmówiło `exe_hash_mismatch`.
[Raport pomiaru](build/reports/mcp-check-20261111.json).

Zainstalowany Core **0217A895BEA7** zawiera czytnik 542F i przygotowany
wariant MCP bez OS foreground. Cztery własne pliki zgadzają się z manifestem.
Budowa z 28 października: `-Werror`, **4500 sprawdzeń PASS**, zgodność
czytnika z bazą 542F. To wyniki historycznych fixtures; sterowanie w tle
nie zostało jeszcze potwierdzone w grze. Próba startu 64 została przerwana,
bez znacznika wykonania i bez raportu startu. [Właściciel kontraktu MCP](docs/mcp-diagnostyka-542f-20261028.md).

Zgody na edycje projektu i używanie MCP podczas zleconych prac pozostają
zapisane w AGENTS. Narzędzia offline i procedura kolejnych okien pozostają.
Powyższe sprawdzenie instalacji wykonano przed uruchomieniem sesji65, bez akcji, wymiany DLL lub testu NVDA.
Zakończone sprawdzenie samej instalacji nie wymagało gry; bieżący port ma odrębny pomiar runtime opisany powyżej.
Dalsza próba MCP w tle wymaga gotowego, sprawdzonego etapu DB67 i osobnego
wdrożenia. Sama zmiana hasha nie potwierdza układów ani wywołań.

## Zakończone badanie powtórzeń — kandydat93E3, zainstalowany BE00

28 października: usunięto powielone odczyty typu/rodzica/przodków
w `read_menu()` ID1–9, pokryte przez dwa niezmienione snapshoty bindera.
Zachowano osobno czytelność D8 Textbox, pierwszą nazwę mainmenu_panel,
zgodność zachowanych łańcuchów i wszystkie bramki ekranu/akcji; ID0 bez zmian.
[Dowód, źródła i wyniki](docs/menu-usuniecie-powtorzen-20261028.md).

Core93E3 z `-Werror`,4294 PASS, w tym35 nowych sprawdzeń odmowy/wyzerowania.
Wspólny benchmark7 rund: BE00 →93E3,0,552 →0,460ms (**−16,7%**),
1428 →1194 RPM (−16,4%),15838 →13814B. To produkcyjne funkcje na fixture
własnego procesu, bez globalnych korzeni/gry/NVDA.542F:0,192ms/499 RPM;
kandydat nadal kosztuje więcej ze względu na dodatkowy zakres dowodu.

Kandydat zarchiwizowany i gotowy do dalszego wdrożenia; **nie zainstalowany**.
Manifest i plik instalacji nadal BE00. Bez startu EU5 i nowego odbioru NVDA;
gra nie jest potrzebna do zakończonego badania. Następny krok:
instalacja kandydata i krótka próba menu/Twórców, jeśli ma wejść do użycia.

## Pierwszy pomiar BE00 — koszt menu i dalsze adaptery

28 października: porównano produkcyjne funkcje542F/BE00 na identycznym
grafie testowym, z rzeczywistym RPM własnego procesu. Mediana7 rund:
`read_menu()`0,186ms →0,540ms,499 →1428 odczytów; wiązanie już znalezionych
obiektów0,120ms →0,679ms. **Brak potwierdzenia przyspieszenia runtime.**
Nowy czytnik wykonuje więcej kontroli. To fixture bez globalnych korzeni,
pełnego discovery, gry i mowy; nie czas reakcji NVDA.
[Pomiar, narzędzie i przegląd okien](docs/menu-koszt-odczytu-i-dalsze-adaptery-20261028.md).

Procedura i wspólne narzędzia nadają się do kolejnych okien; nie zmierzono
jeszcze oszczędności czasu ich przygotowania. Przegląd wykazał różne kształty
podpisów i źródła modelowe; brak podstaw do masowej migracji jako optymalizacji.
Zainstalowany BE00 bez zmian; bez uruchamiania gry i nowej próby NVDA.
Gra nie była potrzebna. Kandydatem do późniejszego ponownego użycia
prostego adaptera pozostaje +908/Wstecz w Wczytaj grę.

## Zakończony plan BE00 — podpisy menu i Twórców

24 października wdrożono i zainstalowano wspólny czytnik podpisów dziewięciu
prostych przycisków menu i Wstecz Twórców. Identyfikacja ich Textbox nie
wymaga polskiego literału; Kontynuuj zachowuje osobny wariant. Narzędzie
offline ma profile menu/Twórców, a procedura trafiła do metodologii,
AGENTS, mapy kontraktów i API. [Raport właścicielski](docs/podpisy-przyciskow-wdrozenie-20261024.md).

Pomiar bazowy61 przy542F potwierdził +908 dla9 przycisków i Wstecz oraz
odmowę stanu zamkniętych Twórców pomimo zachowanego tekstu. Core BE00:
4259 sprawdzeń PASS i budowa z `-Werror`; narzędzie offline11/11 PASS.
Przed instalacją sprawdzono zamkniętą grę, EXE i manifest własnych plików;
kopię542F zachowano w `build/inprocess-backups/20261024-042410-778`.
28 października ponownie potwierdzono zgodność zainstalowanego BE00
z artefaktem i manifestem.

28 października użytkownik potwierdził poprawną nawigację po menu
i Twórcach, działanie Wstecz i Escape, a następnie poprawny odczyt tekstu
przez NVDA oraz Home/początek i End/końcowy Wstecz. **Odbiór przewidziany
w planie zakończony pomyślnie.** To potwierdzenie użytkownika; nie wykonano
dodatkowej sondy nowej DLL. Start asystenta62 pozostał niewykonany.
Końcowy przegląd:420 źródeł zgodnych z manifestem budowy, archiwum BE00,
cztery zainstalowane własne pliki, EXE1.0 i kopia542F zgodne z zapisami.
Bez zmiany kodu, ponownej budowy lub ponawiania udanych testów.
Nie deklarujemy pełnej wielojęzyczności ani przyspieszenia.
Gra nie jest już potrzebna do tego etapu; można zamknąć ją zwykłym sposobem.
Osobna blokada ExtraTooltipInfo/ContextMenu po wyborze kraju pozostaje
otwartym tematem opisanym niżej.

## Osobny otwarty temat: 542F — próba60 zatrzymana przez popup postaci

24 października: użytkownik po wyborze Anglii zgłosił odmowę kontrolek
mapy i wstrzymanie nawigacji. Wybór został potwierdzony w grze;
Alt+T/dziecko Religii nie zostały wykonane. Nie klasyfikować tego jako
odmowy nowego ScrollVBox. Log wskazuje surface6/popup clause16,
czyli niezerowy origin; nie historyczną clause22 nazwy politycznego popupa.
[Dane, pochodzenie i granice](docs/tooltipy-escape-zasady-20261020.md#sesja60--blokada-po-wyborze-kraju).

Odczytowa sonda:2 spójne próbki/final2,219ms/8598 RPM/92040B.
Okno to exact Container656D6E8, publiczny CharacterTooltip; source TEXT
ma fizyczną ścieżkę21 węzłów do aktualnego ownera lobby, poza Listą.
Brak cache definition i redirectu typowych dla znanego popupu wiersza.
To inna rodzina; bez nowego dopuszczenia powierzchni, wejścia lub DLL.
Jedna próba Alt+Tab/powrót/Tab nie przywróciła nawigacji; świeży log
zachował surface6/clause16. Brak prób tooltipu i nowych wyników NVDA czytnika.
**Faza60 zakończona. Gra nie jest potrzebna i można ją zamknąć zwykłym
sposobem; nie potwierdzono zamknięcia.** Następny krok: przygotować wąski
pomiar wspólnego ExtraTooltipInfo/ContextMenu → candidate/source/owner,
według istniejącej pełnej Ghidry; tych pointerów sonda60 nie odczytała.
Nie zastępować ich samą nazwą CharacterTooltip i nie ponawiać wyboru kraju.

## Przekazanie badania CK3 Access

24 października: [rozszerzenie próby menu](docs/proba-ck3-menu-dziesiec-20261024.md)
offline:10/10 zewnętrznych przycisków w grupach6+4,9/9 prostych poddrzew
(18 węzłów) i9/9 podpisów PL zgodnych z archiwum27 września.
Kontynuuj: zgodny zewnętrzny przycisk, jawna odmowa flowcontainer;
wariant podpisu nierozstrzygnięty. Brak/powtórzenie w grupie6 daje po6
optymalnych przypisań. Zawężono kotwicę przodkiem, jawnie wydzielono expand.
Celowany przebieg PASS, hashe GUI/zasobów/EXE; bez gry, runtime/NVDA lub DLL.
Brak nowej funkcji do próby; gra nie jest potrzebna. Następny krok:
offline struktura warunkowego Kontynuuj z granicą danych zapisu.

24 października: [lokalizacja podpisu menu](docs/menu-lokalizacja-podpisu-20261024.md)
wyjaśniona dla4 kluczy: parser328A6A0 →kompilator3289220
→352D9E0/357C660 →obiekt VT657D1F8/wykonanie3289870 →wartość text
→znany setter. Observer328A050 ponownie kompiluje po zmianie języka.
Statyka Ghidra12.1.4/C0DB i instrukcje;3 polskie zasoby zgodne4/4
z archiwum, reader1 dodatni/4 odmowy PASS. raw_text ma wspólny kompilator;
nie zakładać dosłownego obejścia lokalizacji. Bez gry, nowego runtime/NVDA,
DLL lub funkcji do próby; gra nie jest potrzebna. Następny krok:
offline pozostałe6 publicznych przycisków menu.

24 października: [przekazanie podpisu](docs/proba-ck3-menu-offline-20261024.md#przekazanie-podpisu-przycisku-do-dziecka)
sprawdzone w celowanej Ghidrze12.1.4 i instrukcjach zgodnegoC0DB:
text8F →32929C0 →dedykowane dziecko button+908/slot248 →323AFE0
→slot280/3233680 →Textbox3C8. Brak text na dziecku guimap nie oznacza
braku podpisu.14 celowanych dekompilacji; manifest/hash11 instrukcji.
Nie odtworzono pełnej lokalizacji klucza ani symbolicznej nazwy fabryki;
bez nowego runtime/NVDA, gry, zmiany DLL lub funkcji do próby.
Gra nie jest potrzebna. Ówczesny następny krok: wcześniejsza ocena klucza text
do zlokalizowanego ciągu, bez automatycznego startu.

24 października: [rozwinięcie using/block](docs/proba-ck3-menu-offline-20261024.md#druga-próba-rozwinięcie-deklaracji)
tych samych4 przycisków:8/8 węzłów z dziećmi zgodnych z archiwum,0 luk
i jeden wariant w badanym fragmencie. Wykonano przejrzany podzbiór guimap
ceb082e/MIT,8 lokalnych plików/18 zależności; fixtures i porównanie PASS.
Dodano odmowę niedomkniętych klamer (parser CK3 przyjmuje EOF w bloku).
Podpis dziecka nadal bez wyjaśnionej propagacji buttonText; brak dowodu
widoczności/aktywacji. Bez gry, nowego runtime, DLL lub klawisza do próby;
gra nie jest potrzebna. Następny krok: offline pozostałe6 przycisków menu,
szczególnie warunkowe warianty Kontynuuj.

24 października: [pierwsza próba offline](docs/proba-ck3-menu-offline-20261024.md)
potwierdziła przydatność archiwum27 września (Complete/2315/0 odrzuceń,
kolejność FIFO). Cztery dolne przyciski:4/4 zgodne podpisy,3/3 nazwane;
brak/powtórzenie dają po4 optymalne warianty. Zalecenie: dostosować metodę
z jawną niejednoznacznością. Własny wąski parser i sprawdzenia offline PASS;
bez pełnego rozwijania using/block, gry, pamięci procesu lub zmiany DLL.
Brak nowej funkcji do próby; gra nie jest potrzebna. Ówczesny następny krok:
rozwinąć deklaracje i porównać dzieci tych samych4 przycisków offline.

24 października: przygotowano [osobny punkt wejścia nowego czatu](docs/przekazanie-ck3-access-20261024.md)
na podstawie zapisanej oceny i manifestu34 źródeł. Ówczesny następny krok:
ocenić istniejącą próbkę publicznego menu do porównania parsera GUI
i dopasowania strukturalnego. Wtedy przydatność próbki była niepotwierdzona;
wynik późniejszej próby jest powyżej.
Wyłącznie dokumentacja i kontrola odnośników, bez testów technicznych,
gry lub zmiany DLL; brak nowej funkcji do próby. Bieżący etap tooltipów
i jego następna czynność pozostają opisane powyżej.

## Wspólny ScrollVBox — poprzednia wersja 542F

Przegląd referencyjny24 października: [CK3 Access](docs/ocena-ck3-access-20261024.md),
HEADceb082e z23 października,153 commity od lokalnej3c8e605,34 pliki/MIT.
Czytnik live istnieje, Enter aktywacji nadal planem. Przydatne są parser GUI,
strukturalne dopasowanie, derive i audyt pokrycia; brak gotowej naprawy
pełnych zagnieżdżeń EU5. Tylko przegląd kodu/dokumentacji i pochodzenia,
bez nowych testów, runtime, zmiany DLL lub klawiszy. Brak nowej funkcji
do próby; nie zmienia to poniższej fazy60 i jej następnej czynności.

21 października: pełna GhidraDB2240:2E9 i niezależne instrukcje
potwierdziły przewijany VBox z odmowy59. Czytnik wymaga exact VT/apply;
pięć własnych właściwości sprawdza pasywnie przez zastosowany stan,
dziedziczone3310/3A2F przez układ VBox. Bez evaluatorów, payloadu lub
wywołań gry. Źródło, final2, limity i jedna synchronizacja bez zmian.
[Kontrakt i dowody](docs/tooltipy-escape-zasady-20261020.md#przygotowanie-po-sesji59--przewijany-vbox).

Core `542F33BEA9505FE965B58D03BB0C8324C656756EB74A56B9A359F821B9525C9B`,
image9895936, Werror;18 zestawów C15612 + parser567 + zachowany RDS416 =
**16595 PASS**. Reader520: root/inner, pięć właściwości, inherited string,
zmiany stanu/VT, nieczytelność, prywatność, brak pointee i odrzucenie final2.
Niezmienione poprawne receipts zweryfikowano bez ponawiania.
[Artefakt](build/reports/lobby-stabilization-artifact-542F33BEA950-20261020.json)
SHAFA40A47F9C8DFBBD5B238DB8160B9FE00F5541B800AE60053A4F60D7B64C5E48;
[audyt449/38 + RDS416](build/reports/tooltip-scroll-container-audit-542F33BEA950-20261020.json) PASS.
Audit/Install-EU5TooltipScrollContainer-20261021.ps1 i oddzielny
Start-EU5TooltipScrollContainerTrial-20261021-60.ps1 przejrzane/AST PASS.
Instalacja03:56 lokalnie po osobnej zgodzie: fresh closed/EXE1.0/C0DB/
manifest4/files4 PASS. Kopia CD80:
`build/inprocess-backups/20261021-035600-616-tooltip-scroll-container-22579f4b/`.
Instalator nie uruchomił gry. **542F zainstalowana, nowego odczytu NVDA brak.**
Osobny start60 po nowej jednorazowej zgodzie: 23 października23:46:19 UTC,
czyli24 października01:46:19 lokalnie. [Raport startu60](build/reports/tooltip-scroll-container-start-20261021-60.json):
PID33068/creation134372727812195154, loaded542F/files4 PASS,
EXEbase140698559512576/Corebase140713117024256/image9895936.
Bez wejścia lub kampanii. Nazwa pliku launchera jest historyczna;
rzeczywisty czas wynika z raportu.60 zużyty, następny61 wymaga nowego
launchera i osobnej jednorazowej zgody bez prefix_rule.
Próba60 zakończona powyżej przed Alt+T; nowy czytnik pozostaje nieodebrany.
Nie ma oczekującej próby użytkownika ani potrzeby utrzymywania gry.
Nie ponawiać CD80 ani zużytego start59. Powroty obu okien nadal wymagają pracy.

## Zakończona faza59: pojemność zależności synchronizacji — CD80

21 października: **CD80 zbudowana, zainstalowana i uruchomiona**.
Odtworzono odmowę58: sync PRE_READ/OWN_ID_READ przy8192 zależnościach RDS.
Pakowanie wyłącznie ID znanych list zmniejsza liczbę rekordów, zachowując
każde ID i oba świeże final2, bez payloadu. Zwykłe odczyty pozostają stride0;
limity, termin, jedna synchronizacja i bind/Show bez zmian. Próbka zachowuje
konkretny powód RDS przed cleanup.
[Kontrakt i dowody](docs/tooltipy-escape-zasady-20261020.md#przygotowanie-po-sesji58--zależności-id-list).

Core `CD80A9EC3AC8C4A9959A05E80E16FA28B20A20F741942159F5E84A855C0EA15C`,
image9895936, Werror;18 zestawów C15451 + parser567 + osobny RDS416 =
**16434 PASS**. Frame779: stara droga odmawia8192/reason2, pakowana
przechodzi4110; boundary357 zachowuje reason2; niezmienione receipts
zweryfikowane bez ponawiania. [Artefakt](build/reports/lobby-stabilization-artifact-CD80A9EC3AC8-20261020.json)
SHA9FFF2A97E2499061850D7B4BABD2EC579F4816E433936711C02B75743C4B0F48;
[audyt449/38 + RDS416](build/reports/tooltip-sync-id-batches-audit-CD80A9EC3AC8-20261020.json) PASS.
Instalacja03:12 lokalnie po osobnej zgodzie: fresh closed/EXE1.0/C0DB/
manifest4/files4 i kopia7F78 PASS:
`build/inprocess-backups/20261021-031243-289-tooltip-sync-id-batches-d869184a/`.
Instalator bez startu. Osobny [start59](build/reports/tooltip-sync-id-batches-start-20261021-59.json)
po nowej jednorazowej zgodzie01:14:11 UTC/03:14 lokalnie: loadedCD80/
files4 PASS, PID16420/creation134370188531554442, EXEbase140700125233152,
Corebase140713117876224/image9895936. Bez wejścia lub kampanii.
59 zużyty; następny60 wymaga nowego launchera i osobnej zgody bez prefix_rule.
Religia59: CHILD3584 TT_UNSUPPORTED/2000ms, sync state31/rearmed,
max_ranges2000 zamiast odmowy8192. Nowy POST epoka1 doszedł do node26/
ScrollVBox630CA38/applyDB2240, CLASS/reader_step9. Nie jest to timeout lub
ponowny błąd BlockList. Prepare20.98ms/1 proof/18 memo, rodzic zachowany.
[Raport/hash i granice](docs/tooltipy-escape-zasady-20261020.md#sesja59--cd80-dziecko-religii).
**Faza59 zakończona. Gra nie jest już potrzebna i można ją zamknąć zwykłym
sposobem; nie potwierdzono zamknięcia procesu.** Następny krok: pełna Ghidra
apply ScrollVBox i wspólny pasywny wariant; nie ponawiaćCD80.
Ruch/Tab7F78 potwierdzone NVDA; pełne zagnieżdżenia i Escape obu okien nadal braki.

## Zakończona faza58: ruch panelu i relokacja list — 7F78

21 października: **7F78 zbudowana, zainstalowana i uruchomiona**. Ruch/Tab panelu MAP
korzysta z jednego read_once/final2 na tymczasowym stosie; pozycja i mowa
nie przechodzą nieudanej końcowej kontroli. Każdy klawisz ma własny bounded
profil, także po spóźnionym jobie, bez dziedziczenia ROOT/CHILD. Synchronizacja
może potwierdzić własny wpis po natywnej relokacji tablicy wyłącznie przez
ten sam owner/indeks, unikalne ID i pełnego odbiorcę. Zwykłe guardy pozostają
ścisłe, jeden bind/Show i pierwotny termin bez zmian.
[Zakres, Ghidra/instrukcje i testy](docs/tooltipy-escape-zasady-20261020.md#przygotowanie-po-sesji57--ruch-panelu-i-relokacja-list).

Core `7F78BF83B73F224ABDA3473EDBB4F4A597784E959573B9E8F2CE200EF2420B8D`,
image9887744, Werror;18 zestawów C15429 + parsery567 = **15996 PASS**.
Frame765/provider832/boundary4004/nav1468; poprawne niezmienione receipts
zweryfikowane bez ponawiania. [Artefakt](build/reports/lobby-stabilization-artifact-7F78BF83B73F-20261020.json)
SHA043D48D3B4916D7369245E9EEF682CBD228E65E1E063CEE3C9F0CB51D49E8FFF;
[audyt449/38](build/reports/tooltip-panel-key-sync-audit-7F78BF83B73F-20261020.json) PASS.
Instalacja02:38 lokalnie po osobnej zgodzie: fresh closed/EXE1.0/C0DB/
manifest4/files4 i kopia1E68 PASS:
`build/inprocess-backups/20261021-023828-020-tooltip-panel-key-sync-8951245b/`.
Instalator bez startu. Osobny [start58](build/reports/tooltip-panel-key-sync-start-20261021-58.json)
po nowej jednorazowej zgodzie00:39:16 UTC/02:39 lokalnie: loaded7F78/
files4 PASS, PID34180/creation134370167587376524, EXEbase140700125233152,
Corebase140713952739328/image9887744. Bez wejścia lub kampanii.
58 zużyty; następny59 wymaga nowego launchera i osobnej zgody bez prefix_rule.
Kategoria58: **NVDA potwierdza treść i listę odnośników bez timeoutu**.
Raport PRE/POST PASS,33 profile klawiszy committed1/result0, job46–78ms,
1 proof/zakres plus2–4 świeże kontrole poza nim. ROOT TT_OK; nie przypisywać
jego liczników ruchowi. [Raport/hash i granice](docs/tooltipy-escape-zasady-20261020.md#sesja58--7f78-treść-i-lista-odnośników).
Religia58: CHILD3739 TT_UNSTABLE/1625ms, sync PRE_READ/OWN_ID_READ,
8192 zależności w zakresie — pełny RDS_RANGE_LIMIT. Nie dotarł do modelu
BlockList. Przygotowanie21.95ms/1 proof/18 memo, rodzic zachowany.
[Raport/hash i następny krok](docs/tooltipy-escape-zasady-20261020.md#dziecko-religii58-i-zakończenie-fazy).
**Faza58 zakończona. Gra nie jest już potrzebna, można ją zamknąć zwykłym
sposobem; nie potwierdzono zamknięcia procesu.** Następny krok: własny
fixture dużych list i dokładna przyczyna limitu przy kwalifikacji sync.
Nie ponawiać7F78; pełny odbiór zagnieżdżeń, Escape obu okien i mapa nadal braki.

## Zakończona faza57: publikacja i model bloków — 1E68

21 października: **1E68 zbudowana, zainstalowana i uruchomiona**. Sesja56 wykazała
gotowy dokument Dyplomacji i TIMEOUT własnej publikacji500ms. Preflight,
parse i completion panelu MAP mają teraz jeden zakres na tymczasowym
stosie; final2 poprzedza commit, prywatna mowa następuje poza RDS.
BUSY zachowuje ticket; po niespójności rodzic i pozycje pozostają. Limit bez zmian.
Pełna Ghidra i instrukcje powiązały model399 z SBlockList; wspólny reader
exact TitleDesc/BlockList wymaga własnych descriptor/getter/VT/type,
bez payloadu, evaluatorów lub dopuszczenia przez RTTI.
[Dowody i zakres](docs/tooltipy-escape-zasady-20261020.md#przygotowanie-po-sesji56--publikacja-i-wspólny-model-bloków).

Core `1E68A466235BC9A3CD8DB6C001E0BE2B953330D9F9E5C45F8FB02CEE40215A8C`,
image9863168, Werror;18 zestawów C14426 + parsery533 = **14959 PASS**.
Boundary3095: jeden proof także przy128 odnośnikach, oba końcowe race,
zachowanie rodzica, BUSY i mowa poza RDS. Reader359: obie rodziny,
korzeń/wnętrze/inline/indirect i odmowa pomieszanych getterów. Nav1464.
Niezmienione receipts zweryfikowane, bez zbędnego powtarzania testów.
[Artefakt](build/reports/lobby-stabilization-artifact-1E68A466235B-20261020.json),
SHA B4BFBF6EFAEE9BDF4CA7E4CC7C84A9271EF5955E5D2E0DF85D9C2D7C4C4FEFB3;
[audyt448/38](build/reports/tooltip-publication-family-audit-1E68A466235B-20261020.json) PASS.
Instalacja01:48 lokalnie po osobnej zgodzie: fresh closed/EXE1.0/C0DB/
manifest4/files4 i backupF27D PASS:
`build/inprocess-backups/20261021-014853-232-tooltip-publication-family-ae66728e/`.
Instalator nie uruchomił gry. Osobny [start57](build/reports/tooltip-publication-family-start-20261021-57.json)
po nowej jednorazowej zgodzie23:50:07 UTC/01:50 lokalnie: loaded1E68/files4
PASS, PID38408/creation134370138095117691, EXEbase140700125233152,
Corebase140713952739328/image9863168. Bez wejścia lub kampanii.
Start57 zużyty; następny58 wymaga nowej jednorazowej zgody bez prefix_rule.
Faza56 zakończona. Kategoria57: **treść czytana przez NVDA**, lecz strzałki
czasem mają timeout, a Tab daje timeout i zamknięcie panelu. ROOT1528/1544
TT_OK,133 znaki/2 fragmenty/1 odnośnik, UI109/94ms zamiast500ms/BUSY.
Publikacja1 zakres/1 proof/59 memo;55–58 proofów całego żądania. Nie ma
osobnego pełnego profilu późniejszych strzałek/Tab — nie używać dla nich
profilu ROOT. [Raport/hash i luka](docs/tooltipy-escape-zasady-20261020.md#sesja57--1e68-kategoria-dyplomacji).
Religia57: CHILD3050 TT_UNSTABLE/1610ms, pierwsza PRE zmieniła listę
(BASELINE136), sync odmówił POST_READ/ENTRY_BELOW. To nie wynik testu
BlockList: semantyczny POST nie dotarł do modelu. Przygotowanie dziecka
18.3ms/1 proof/18 memo;46 proofów całej operacji. Raport/hash u właściciela.
**Faza57 zakończona. Gra nie jest teraz potrzebna i można ją zamknąć
zwykłym sposobem; nie potwierdzono zamknięcia procesu.** Następny krok:
spójny odczyt ruchu/Tab z własnym profilem klawisza i kwalifikacja tożsamości
list przy zmianie tablicy. Nie ponawiać prób1E68. Pełny odbiór tooltipów,
Escape obu okien i mapa nadal niepotwierdzone.

## Poprzednia wersja: oczekiwanie synchronizacji i wspólne kontenery — F27D

Przegląd porównawczy21 października: [WH40KRTAccess i tooltipy](docs/ocena-rtaccess-tooltipy-20261021.md),
commit50a95a2,11 plików/licencjaMIT, tylko odczyt kodu i dokumentacji.
Fabryka gry/odroczone dzieci/stos mają już odpowiedniki w EU5; nowy wniosek
to analiza granicy publikacji i audyt wspólnych modeli. Osobno model399
Religii i TIMEOUT publikacji kategorii z istniejących raportów poniżej.
Bez zmiany kodu/DLL, testów lub nowego runtime/NVDA; brak nowej funkcji
do próby. Nie zmienia to bieżącej fazy56 i jej następnej czynności.

21 października: **F27D zbudowana, zainstalowana i uruchomiona**. Po sesji55
usunięto pełny odczyt bez postępu w oczekiwaniu na własny deferred Remove.
Wąska podwójna próbka listy/odbiorcy służy tylko do dalszego oczekiwania;
przed Add/ARM wraca pełny proof. Fokus, anulowanie i pierwotny termin
pozostają bieżące. Liczniki registration_polls/skipped mają wersjonowany
numeryczny zapis, bez dziedziczenia profilu poprzedniego żądania.
Wspólna właściwość3310/3A2F obsługuje osobne, dowiedzione układy
UberWidget oraz VBox/HBox; pełna Ghidra i instrukcje potwierdziły konsumenta
E26310 oraz pola3B0/3E0/400. Bez evaluatorów lub dopuszczenia przez samo RTTI.
[Kontrakt i dowody](docs/tooltipy-escape-zasady-20261020.md#przygotowanie-po-sesji55--f27d).

Core `F27D8DA2BE8056E85E0279207A78FA9DEE63DC7B9D457FF4A6499B840CE8FDD2`,
image9859072, Werror;18 zestawów C12252 + parsery533 = **12785 PASS**.
Provider832, reader315, nav1464. Niezmienione receipts zweryfikowane.
[Artefakt](build/reports/lobby-stabilization-artifact-F27D8DA2BE80-20261020.json),
SHA0C8AACDD01C1A5A8B4E23B8E619B30C519FD0D0E9695C71EB6669B8C9BB2E883;
[audyt448 źródeł/38 checkpointów](build/reports/tooltip-sync-family-audit-F27D8DA2BE80-20261020.json) PASS.
Pełna treść oraz czas w grze/NVDA nadal nie są potwierdzone.

Instalacja01:12 lokalnie po osobnej zgodzie: świeże closed, EXE1.0/C0DB,
manifest4/pliki4 i backupDF4E PASS:
`build/inprocess-backups/20261021-011216-450-tooltip-sync-family-1f160d0a/`.
Instalator nie uruchomił gry. Osobny [start56](build/reports/tooltip-sync-family-start-20261021-56.json)
po nowej jednorazowej zgodzie23:15:10 UTC (01:15 lokalnie): loadedF27D/
pliki PASS, PID48772/creation134370117128222623,
EXEbase140700125233152, Corebase140713980198912/image9859072.
Bez wejścia lub kampanii. Start56 zużyty; następny57 wymaga nowej
jednorazowej zgody bez prefix_rule. **Faza56 zakończona. Gra nie jest teraz
potrzebna; można zamknąć ją zwykłym sposobem.** Nie potwierdzono zamknięcia procesu.
Religia56: CHILD2315 zakończony1875ms/UNSUPPORTED. Synchronizacja state31,
polls4/skipped1; pełnej treści nadal brak. POST po sync dotarł do node23/
VBox/model399 tag2 final1, descriptor75EE0E8/getterEB3120, step38.
Child_prepare21.9ms/1proof/memo18/queued1;56 proofów w całej operacji.
Raport/hash u właściciela. Kategoria3201: engine TTE_OK,30 węzłów/2 segmenty/
133 znaki, ale UI publication TIMEOUT (1job/500ms/BUSY).100 proofów,
68 poza zakresami; odbioru NVDA brak. Relacja4666: engine TTE_OK,
30 węzłów/2 segmenty/2135 znaków, ten sam TIMEOUT publikacji UI500ms/BUSY,
100 proofów/68 poza zakresami; kompletny31-wierszowy raport/hash u właściciela.
Następny krok: objąć czystą prezentację jednym zakresem z tymczasowym
stosem/final2 i mową poza zakresem; osobno ustalić pełną rodzinę modelu399.
Powroty Escape i polityczna podpowiedź mapy pozostają nierozwiązane.

## Poprzednia wersja: przygotowanie dziecka i renderer ikon — DF4E

21 października: **DF4E zbudowana, zainstalowana i uruchomiona**. Enter na
odnośniku MAP (także rodzic LEGACY) używa jednego spójnego zakresu
przygotowania na HWND; wynik jest tymczasowy do final2. Worker wysyła
dziecko dopiero po drain, ze świeżą kontrolą źródła i konkretnego odnośnika.
Osobny intent/log opisuje koszt przed transportem, bez dziedziczenia ROOT.
Pełna Ghidra zmierzonego renderera i instrukcje potwierdziły Icon19F:
pasywny stamp zastosowanego wskaźnika tekstury, bez gettera lub payloadu.
Limit, bind/Show i warunki aktywacji bez zmian. [Kontrakt i dowody](docs/tooltipy-escape-zasady-20261020.md#przygotowanie-po-sesji54--21-października).

Core `DF4EB2408EE159B7FD6878357A943F99D3E515C350F59F54F4324E7EB312B47E`,
image9859072, Werror;18 zestawów C11653 + parsery521 = **12174 PASS**.
Czytnik251, actual Enter + memo/final2 w granicy965, nawigacja1353.
Niezmienione wyniki zachowano po kontroli receipts. [Artefakt](build/reports/lobby-stabilization-artifact-DF4EB2408EE1-20261020.json),
SHA3D96D5592B66D8AF6D4FD6E749E9625FA55062C0F2DB77F46877A90261C11CD1;
[audyt447 źródeł/38 checkpointów](build/reports/tooltip-child-renderer-audit-DF4EB2408EE1-20261020.json) PASS.
To wyniki techniczne, bez potwierdzenia pełnej treści w grze/NVDA.

Instalacja00:21 lokalnie po osobnej zgodzie: fresh closed, EXE1.0/C0DB,
manifest4/pliki4 i backup2A20 PASS:
`build/inprocess-backups/20261021-002102-529-tooltip-child-renderer-72d18a74/`.
Instalator nie uruchomił gry. Odrębny [start55](build/reports/tooltip-child-renderer-start-20261021-55.json)
po nowej jednorazowej zgodzie22:33:48 UTC: loadedDF4E/pliki PASS,
PID31324/creation134370092305257690, EXEbase140700125233152,
Corebase140713980198912/image9859072. Bez wejścia lub kampanii.
Start55 zużyty; następny56 wymaga nowej jednorazowej zgody bez prefix_rule.
Sesja54 zakończona, raporty poniżej.
Religia55: użytkownik TIMEOUT. Child prepare1 wykonał jeden proof/memo18,
25.25ms/key_age125ms i zakolejkował CHILD1863. Timeout nastąpił później,
po odmowie listy POST i niedokończonej synchronizacji (state7);55 proofów
w wielu zakresach. Pełnej treści nadal nie odczytano. Raport/hash u
[właściciela](docs/tooltipy-escape-zasady-20261020.md#sesja55--df4e-dziecko-religii).
Kategoria Dyplomacji3097: UNSUPPORTED/859ms. Icon19F przeszedł do
node21/VT630FE00/property3310/step26, poza dotychczasowym exact UberWidget.
Raport zachował pierwszą odmowę,44 proofy/27 poza zakresami.
Relacja3723 powtórzyła ten sam node21/VT630FE00/property3310/step26,
UNSUPPORTED/953ms. Obie próby przeszły nowy renderer19F do wspólnej odmowy.
**Faza55 zakończona. Gra nie jest teraz potrzebna i można ją zamknąć
zwykłym sposobem; nie potwierdzono zamknięcia procesu.** Następny krok:
koszt SYNC_PAIR oraz pełna delegacja VBox630FE00/właściwości3310 w Ghidrze.
Powroty Escape i polityczna podpowiedź mapy pozostają nierozwiązane.

## Poprzednia wersja: model Religii i wspólna właściwość — 2A20

20 października: **2A20 zbudowana, zainstalowana i uruchomiona** po osobnych
zgodach. Sesja54: rodzic Religii odczytany, dziecko TIMEOUT przed kolejką
transportu (stage6/500ms); nowy model nie został w tej próbie sprawdzony.
Dyplomacja przeszła właściwość korzenia, odmówiła Icon19F; dwie próbki
zachowały renderer VT65824E0/metodę32B4500. Z sesji53/ED18 ustalono TPdxRef<CReligion>
oraz wspólną właściwość3A2F obu próbek Dyplomacji. Celowana Ghidra i
pełne instrukcje powiązały descriptor/getter/rejestrację/resolver bazy
oraz deklarację/apply/konsumenta właściwości. Nowe warianty czytają
wyłącznie metadane referencji i zastosowanego stanu, bez evaluatorów.
Limit, final2, bind/Show i aktor bez zmian. Powroty Escape oraz polityczna
podpowiedź mapy pozostają nierozwiązane. [Dowody i implementacja](docs/tooltipy-escape-zasady-20261020.md#celowana-statyka-i-przygotowany-odczyt-po-sesji53).

Core `2A20AECAE2D38F598A150D8CEF67D52A076B94B1838901ABA2D158495FC6F847`,
image9830400, Werror;18 zestawów C11366 i parsery504 = **11870 PASS**.
Czytnik215 obejmuje root/inner, inline/indirect, pełny ID/DB, zmianę stanu
przy tym samym body oraz odmowy innych klas/modeli. Niezmienione wyniki
zachowano po kontroli receipts. [Artefakt](build/reports/lobby-stabilization-artifact-2A20AECAE2D3-20261020.json),
SHA `03F91F88A5762C9CF898F6A72AF4EC3390607A44D3EAE9EF3F7CA559A776CC62`;
[audyt445 źródeł/38 checkpointów](build/reports/tooltip-model-state-audit-2A20AECAE2D3-20261020.json) PASS.

Instalacja23:36 lokalnie po osobnej zgodzie: świeże closed, EXE1.0/C0DB,
manifest4/pliki4 oraz kopia ED18/manifestu PASS:
`build/inprocess-backups/20261020-233651-292-tooltip-model-state-d6739eb1/`.
Instalator nie uruchomił gry. AST i piny instalatora/start54 przejrzane.
Osobny [start54](build/reports/tooltip-model-state-start-20261020-54.json)
21:38:50 UTC: loaded2A20/pliki PASS, PID12868,
creation134370059326987019, EXEbase140700125233152,
Corebase140713117941760/image9830400. Bez wejścia lub kampanii.
Start54 zużyty; następny55 wymaga nowej jednorazowej zgody bez prefix_rule.
**Faza pomiarów54 zakończona. Gra nie jest teraz potrzebna i można ją
zamknąć zwykłym sposobem; nie potwierdzono zamknięcia procesu.** Następny
krok: koszt wspólnego przygotowania dziecka i pełny przepływ zmierzonego
renderera Icon19F. Raporty/hash u właściciela. Brak nowego odczytu body.
Nie ponawiać ogólnych prób Escape bez przygotowanego pomiaru konkretnej luki.

## Poprzednia wersja: wspólny model tooltipów — ED18

20 października: **ED18 zbudowana, zainstalowana i uruchomiona** po osobnych zgodach.
Po zakończonej sesji52/AD9C dodano pasywny czytnik wspólnego modelu
TitleDescTooltip użytego w obu próbkach Dyplomacji oraz trwały zapis
pierwszej szczegółowej odmowy i metadanych brakującego modelu Religii.
Nie zmieniono limitu, bind/Show, NativePick lub warunków aktora.
Powroty Escape i odczyt nowej treści nadal nie są odebrane w NVDA.
Sesja53: dziecko Religii2211 odmówiło MODEL86/tag3/final1; zapisano
dokładny descriptor75ED540/getter41AD770. Kategoria Dyplomacji3396 przeszła
model do odmowy property3A2F/VT6315CE8,1031ms; to nie timeout.
Osiem wstrzymań Entera było przed otwarciem Listy, przy rozpoznanym
CountryMapTooltip_political; późniejszy wybór Anglii potwierdzony.
[Implementacja, pomiary i konkretne luki](docs/tooltipy-escape-zasady-20261020.md).

Core `ED18F6A464093AA57C3E8C23AFD797A0582F128922F861877744F35879C568DD`,
image9826304, Werror;18 zestawów C11281 + parsery504 = **11785 PASS**.
Niezmienione jednostki zachowano po weryfikacji receipts. Osobny pełny
engine636 i trace126/parser39 były celowanymi sprawdzeniami, nie doliczać
ich drugi raz. [Artefakt](build/reports/lobby-stabilization-artifact-ED18F6A46409-20261020.json),
SHA `2C469933DDE9A1DA0A1B39AF26EA18D5C6B22E2EA2F124D6C166D8B9356274E6`;
[audyt445 źródeł/38 checkpointów](build/reports/tooltip-models-audit-ED18F6A46409-20261020.json) PASS.

AD9C: Grafika odczytana, Religia odmówiła MODEL86/tag3 po przejściu
kontenera, obie próbki Dyplomacji zatrzymał wspólny model393/tag2.
RulesClose przeszedł admission, odmówił dopiero Mode/block1. Rzeczywisty
CUIActionMessagePopup ma DialogConfig wskazujący pole model+70; poprawiono
samplery diagnostyczne, lecz najwyższa warstwa i binder Anuluj nadal
wymagają pomiaru. Zestawy: NativePick nadal trafia button lobby;
MRI52 potwierdził konteksty przed/po stosem, nie końcowego zwycięzcę Escape.
Mapa: klauzula22 wskazała CountryMapTooltip_political, publiczny zasób GUI;
brak nowego dopuszczenia powierzchni. Profil Religii:60 pełnych proofów,
w tym14 poza zakresem; koszt treści nadal nie odebrany.

Instalacja23:02 lokalnie po osobnej zgodzie: closed/EXE1.0/C0DB/
manifest4/pliki4 oraz kopia AD9C i manifestu PASS:
`build/inprocess-backups/20261020-230232-510-tooltip-models-b41d6661/`.
Instalator nie uruchomił gry. AST i przegląd pinów instalatora/start53 PASS.
[Start53](build/reports/tooltip-models-start-20261020-53.json) po osobnej
jednorazowej zgodzie21:04:59 UTC: loaded ED18 i pliki PASS. PID32352,
creation134370039017618506, EXEbase140700125233152,
Corebase140713952804864, image9826304. To identyfikacja sesji, nie odczyt GUI.
Start52/53 zużyte; następny54 wymaga nowej jednorazowej zgody bez prefix_rule.
**Faza pomiarów53 zakończona; gra nie jest teraz potrzebna i można ją
zamknąć zwykłym sposobem.** Relacja6617 powtórzyła dokładnie property3A2F
kategorii,954ms/UNSUPPORTED; raport i kompletność u właściciela.
Nie potwierdzono zamknięcia procesu. Następny krok: pełny przepływ
dokładnego modelu Religii i wspólnej właściwości w Ghidrze/instrukcjach;
nie powtarzać ogólnych pomiarów Zestawów.


## Poprzednia wersja i pomiar: AD9C

20 października: **AD9C zbudowana i zainstalowana**. Łączy7883
z osobnymi spójnymi zakresami ARM/synchronizacji/odczytu/końcowej kontroli,
unieważnieniem niespójnego snapshotu bez fałszywej zmiany źródła oraz
przygotowaniem powrotu z Zasad przez maksymalnie300ms od klawisza.
Odmowa akcji nie jest ponawiana. [Implementacja i pozostałe luki](docs/tooltipy-escape-zasady-20261020.md).

Core `AD9C3D7C076E6AB6662ACED87D7525E5FABFCDE53CB4E95542B3F4F4D287551B`,
Werror;18 zestawów C11234 i parsery503 = **11737 PASS**.
[Artefakt](build/reports/lobby-stabilization-artifact-AD9C3D7C076E-20261020.json),
[audyt441 źródeł/38 checkpointów](build/reports/tooltip-rules-admission-audit-AD9C3D7C076E-20261020.json).
Zachowano sprawdzone wyniki niezmienionych jednostek. NVDA AD9C: użytkownik
potwierdził odczyt tooltipu w Grafice. [Raport19:44:55 UTC](build/reports/tooltip-read-cost-evidence-7088-134369989602564875-20261020-194455-1216965-ff9a9191cda74b56809558916b54c385.txt)
potwierdził tę samą sesję52, EXE/manifest4/pliki4/loaded AD9C przed i po;
dwa zakończone ROOT106/111:672/625ms,32 węzły,2 segmenty,100 znaków.
To regresja Ustawień; zerowe liczniki pełnych proofów MAP nie mierzą
przyspieszenia źródeł lobby. Wyniki pozostałych prób i ich odmów opisano powyżej.

Celowana Ghidra uzupełniła selektor GUI i konteksty przed/po stosem.
Zestawy nadal nie mają pełnego dowodu odbiorcy klawiatury; NativePick
nie został ominięty. Dyplomacja wymaga zapisanych pomiarów renderer21/model20.
Mapa: diagnostyka przy rzeczywistym wystąpieniu, bez nowego dopuszczenia.
E18C jest wcześniejszym punktem porównania; sesja AD9C jest zakończona.

Wymiana20 października21:30 lokalnie po osobnej zgodzie: świeże closed,
EXE1.0/C0DB, manifest4/pliki4 oraz kopia E18C i manifestu PASS:
`build/inprocess-backups/20261020-213056-581-tooltip-rules-admission-cb01d921/`.
Instalator nie uruchomił gry. AST i przegląd pinów obu skryptów PASS.
[Start52](build/reports/tooltip-rules-admission-start-20261020-52.json)
po osobnej jednorazowej zgodzie19:42:38 UTC: loadedCore AD9C i pliki PASS.
PID7088, creation134369989602564875, EXEbase140700125233152,
Corebase140713952804864, image9822208. To identyfikacja sesji, nie odczyt GUI.
Start52 zużyty; następny53. Próba Grafiki zakończona, nie powtarzać.
Faza przygotowania zakończona; gra nie była do niej potrzebna.
Sesja52 jest zakończona; nie ponawiać zużytego startu52. Bieżący krok
i potrzeba gry są opisane w najwyższej sekcji.

## Poprzedni kandydat: wspólny czytnik tooltipów — 7883

20 października: **7883 zbudowana, niezainstalowana**. Zawiera rozpoznany
CPdxGuiContainer z pomiaru Religii, pomijanie pełnych snapshotów niegotowego
POST, rozróżnienie BUSY/tożsamości/formatu i wąską diagnostykę modelu oraz
odbiorcy property19F Dyplomacji. Nie odnawia terminu, bind ani Show; final2
i zachowanie rodzica po odmowie dziecka pozostają. Nie naprawia jeszcze
powrotów Escape. [Kontrakt, audyt klas i luki](docs/tooltipy-wspolne-klasy-20261020.md).

Core `7883695DE6BD0D267C5A2685A2A1C93F5548A7C18BFE44C11F5A27D561331960`,
Werror,18 zestawów C11020 i parsery503 = **11523 PASS**. Niezmienione
sprawdzenia zachowano po kontroli hashów. Audyt440 źródeł/38 checkpointów
PASS. [Artefakt](build/reports/lobby-stabilization-artifact-7883695DE6BD-20261020.json),
[audyt](build/reports/tooltip-common-class-audit-7883695DE6BD-20261020.json).
Zbiorczy odczyt PE/RTTI78 klas wskazał67 rodzin metod;21 przechodzi samą
kontrolę metod, bez dowodu właściwości/modelu lub użycia w tooltipie.
55 brakujących apply nie oznacza55 niedziałających tooltipów. Nie dopuszczano
ich automatycznie. Ghidra kontenera i ikony w istniejącym TEMP; instrukcje
kontenera potwierdzone niezależnie. Fixtures sprawdzają tę samą klasę także
jako wewnętrzny kontener oraz zmianę dozwolonego VT.

Ostatnia zainstalowana i zmierzona DLL to E18C, nie7883. Jej faza pomiarów
zakończona: Grafika odczytana, Religia/Dyplomacja timeout, Zestawy RootPick
trafia inny widget, Zasady Escape zatrzymany przed requestem przez frame BUSY.
Użytkownik nie usłyszał ostrzeżenia niepotwierdzonych kontrolek w tym wejściu;
historyczny popup klauzuli22 nadal niezidentyfikowany. Szczegóły poniżej.
Nowa treść/NVDA7883 niepotwierdzona. Następny krok: przygotowanie pojedynczego
Escape Zasad po odczytowym BUSY w pierwotnych300ms, przed wspólną instalacją.
Następny pomiar tooltipów ma rozstrzygnąć konkretny model/tag oraz odbiorcę19F,
nie powtarzać ogólnej diagnostyki. Gra do obecnej pracy nie jest potrzebna;
można zamknąć ją zwykłym sposobem. Zamknięcia procesu nie potwierdzono.
Instalacja i każdy start wymagają osobnych zgód; start51 zużyty, następny52.

## Zakończona diagnostyka E18C

20 października: użytkownik zlecił implementację planu napraw tooltipów,
powrotów i gotowości lobby. Powstaje pierwsza wspólna DLL diagnostyczna
na bazie17D9, bez zmiany warunków aktywacji. Pomiary rozdzielają koszt
zakresów, pierwotną odmowę i final2; identyfikują zamiar przed requestem,
trafienie NativePick oraz popup mapy.
[Zakres i format](docs/diagnostyka-szczegolowa-tooltipow-lobby-20261020.md).
**E18C zbudowana i zainstalowana** po osobnej zgodzie20 października18:14
lokalnie. Core Werror, 18 zestawów C10851 i parsery500: razem11351 PASS.
Audyt: 440 hashów źródeł, 38 checkpointów zgodnych; bez ponawiania
niezmienionych sprawdzeń. Wymiana: closed/EXE1.0/C0DB/manifest4/pliki4
oraz kopia17D9 i manifestu PASS:
`build/inprocess-backups/20261020-181446-556-tooltip-detail-86980dcc/`.
[Start51](build/reports/tooltip-detail-start-20261020-51.json) po osobnej
jednorazowej zgodzie20 października17:30:38 UTC; loadedCoreE18C/EXE/manifest4/
pliki4 PASS. PID13884, creation134369910404139888, Corebase140713952804864,
image9818112. Start51 zużyty; nie powtarzać. To identyfikacja sesji,
nie wynik odczytu GUI lub NVDA. Testy techniczne zakończone. NVDA E18C: użytkownik potwierdził
odczyt treści tooltipu w Grafice. Odczyt logów17:35:28 UTC potwierdził
loadedE18C/EXE/manifest4/pliki4 przed i po, bieżący PID14832,
creation134369911951335912 (osobna tożsamość od PID raportu start51).
Trzy zachowane ROOT200/228/244 zakończone poprawnie, elapsed719/469/422ms;
trzy kompletne raporty v2. [Wynik](docs/diagnostyka-szczegolowa-tooltipow-lobby-20261020.md#pierwsza-próbka-runtime--grafika).
Faza pomiarów E18C zakończona; gra nie jest już potrzebna i użytkownik
może zamknąć ją zwykłym sposobem. Nie jest to potwierdzenie zamknięcia procesu.
Religia CHILD3116 timeout: 81 pełnych proofów/355 memo, max1 na zakres,
19 poza zakresem; POST odrzuca VT656D6E8, reader CLASS/step9 (metoda
aktualizacji spoza listy). Dyplomacja ROOT4734/4736: timeout,126/147 proofów,
POST model/property; klauzule i pozostałe luki w raporcie poniżej.
Zestawy: OPEN1 z dispatch/świeżym ACK; CLOSE2 RootPick trafia inny widget,
VT631BF20, osiem przodków do root lobby; bez dispatch. Powrót awaryjny
potwierdzony przez użytkownika. Zasady Escape: intent3/request0, serial1
zgodny z job1, focus1, BUSY1; final2 reason6/index967/pass2, przed akcją.
To rozpoznany BUSY, nie historyczna odmowa Mode. Odczyty17:42:23–17:46:23
UTC potwierdziły tę samą sesję E18C i pliki przed/po.
NVDA przy obecnym wejściu do lobby: tylko krótkie oczekiwanie na przyciski,
bez ostrzeżenia o niepotwierdzonych kontrolkach; nie dowodzi naprawy wszystkich
epizodów. Następny krok: naprawa zbędnych snapshotów niegotowego POST oraz
kontrakt rozpoznanej klasy, potem przygotowanie Escape po BUSY w300ms.

## Poprzedni etap: zbieranie danych z 17D9

20 października: użytkownik polecił na razie wyłącznie zbierać dane;
przed kolejnymi poprawkami przejdziemy do planowania ich implementacji.
Faza prób17D9 została zakończona. Zapisane dane wystarczają do planowania;
bieżąca uruchomiona gra nie jest już potrzebna i użytkownik może ją zamknąć.
To informacja o braku potrzeby dalszych pomiarów, nie potwierdzenie zamknięcia procesu.
NVDA17D9: dziecko Religii podstawowej i tooltipy Dyplomacji nadal przekraczają limit czasu.
Odczyt logów15:06:23 UTC potwierdził sesję50, loaded17D9, EXE, manifest
i cztery pliki przed/po. Dwa żądania CHILD1504/1508: 66/59 pełnych proofów,
342/247 memo hits, walidacja źródła884/720ms; sync31 doszedł do rearm.
Końcowe oczekiwanie na gotowość klatki, PRE/POST odmowa identity5;
szczegółowa klauzula tej odmowy nie jest potwierdzona. [Dane i granice](docs/tooltipy-koszt-i-powroty-20261020.md#runtime-17d9--wyłącznie-zbieranie-danych).
Odczyt15:10:16 UTC tej samej sesji/pliki przed/po PASS: ROOT3925/3927
Dyplomacji, 120/140 pełnych proofów, źródło532/555ms. PRE0 = OK,
POST20 = UNSUPPORTED; końcowe WAIT_WITNESS, timeout READ_TIME. Konkretna
klauzula UNSUPPORTED i rozkład kosztu między zakresami nadal nieznane.
Zestawy: NVDA „Kontrolka zestawów jest zasłonięta”. Odczyt15:12:30 UTC
tej samej sesji/pliki przed/po PASS: OPEN token24 przyjęty; po Escape
token25 odmowa RootPick, native_rejection5/result3, trafiono inny widget
niż Close. Wiek31ms, dispatch nie nastąpił. To nie timeout ani odmowa Mode;
tożsamość trafionego widgetu i przyczyna geometrii/kolejności niepotwierdzone.
Użytkownik potwierdził awaryjny powrót z Zestawów do Zasad przez
Ctrl+Shift+F12 → Escape → Ctrl+Shift+F12 i Tab. To obserwacja NVDA,
nie sukces odrzuconego żądania CLOSE25. Pojedynczy Escape samych Zasad:
NVDA „Nie potwierdzono możliwości powrotu z zasad gry. Akcja nie została
wykonana”. Logi15:16:44 UTC sesja/pliki przed/po PASS, bez nowego requestu
RulesClose. Unikalny komunikat pochodzi z guardu kontrolera przed postowaniem;
Mode i nowa telemetria popupu nie zostały osiągnięte. Dokładna klauzula guardu
nieznana; nie przypisywać tej próby historycznemu block1.
Mapa17D9: użytkownik potwierdził jedno ostrzeżenie o niepotwierdzonych
bieżących kontrolkach przy pierwszym wczytaniu lobby. Ponowna analiza
raportu15:16:44 wskazała klauzulę22/node3 — niedopasowanie identyfikatora
popupa. Jego tożsamość i znaczenie pozostają nieznane. Nie ponawiano
ładowania; wynik nie dowodzi modalności ani ładowania.
Nie zmieniono kodu, nie kompilowano i nie wymieniano DLL w tym etapie.

20 października: użytkownik zlecił implementację planu jednej pełnej walidacji
źródła na zakres, pomijania wybudzeń bez postępu, synchronizacji PRE/POST oraz
powrotów i gotowości lobby. **17D9 jest zbudowana i zainstalowana**:
Core Werror oraz 10 595 sprawdzeń PASS (14 zestawów C i parser logów),
20 października o 03:04:28 UTC. [Artefakt](docs/tooltipy-read-cost-17D9-20261020-artefakt.md).
Zachowano wyniki niezmienionych modułów C473 po kontroli hashów; zmienione
zależności skompilowano i sprawdzono ponownie. Audyt PASS: 432 hashe,
closure206, 30 checkpointów; 9 kompilacji i 10 testów z C473 zgodne.
Wymiana20 października05:10 lokalnie po osobnej zgodzie terminalowej:
closed/EXE1.0/C0DB/manifest4/pliki4/backup PASS. Kopia94AD i manifestu:
`build/inprocess-backups/20261020-051021-424-tooltip-read-cost-07cee31d/`.
[Start50](build/reports/tooltip-read-cost-start-20261020-50.json) wykonano
20 października15:01:15 UTC po osobnej jednorazowej zgodzie. PID49028,
creation134369820776835771, Core17D9/base140713952870400/size9764864,
EXE/manifest4/pliki4/loadedCore PASS. Start50 zużyty; nie powtarzać.
Wynik NVDA dziecka Religii i logi z tej sesji opisano powyżej.
Zawiera zakresy odczytu, pomijanie wybudzeń bez postępu, synchronizację
PRE/POST, odczytowe admission otwarcia Zestawów oraz diagnozę i zapowiedzi
mapy. Powroty Escape nadal wymagają kontraktu globalnego odbiorcy i dialogu
potwierdzenia; nie przedstawiać ich jako naprawionych. Pierwsza próba
runtime/NVDA nowego kodu nadal kończy się timeoutem. Ograniczona telemetria po rzeczywistej
odmowie RulesClose bada właściciela popupów; nie zmienia wyniku akcji.

[Start49](build/reports/tooltip-sync-scope-start-20261020-49.json) wykonano
20 października o 01:00:56 UTC po osobnej zgodzie. PID41124/creation134369316560886153,
załadowana94AD; start49 zużyty i nie wolno go powtarzać. Ostatni odczyt własnych
logów potwierdził tę sesję i pliki przed/po; nie jest nowym pomiarem procesu.
NVDA94AD: dziecko Religii i Dyplomacja nadal unstable/timeout; pierwsze
otwarcie Zestawów bywa odrzucane, oba powroty Escape niestabilne, ostrzeżenie
mapy nadal występuje. [Bieżąca naprawa i dowody](docs/tooltipy-koszt-i-powroty-20261020.md).
Zestawy zostały ponownie otwarte przez użytkownika. Pomiar MRK o 01:58 UTC
potwierdził pełne źródło/final2, lecz zero odbiorców Escape w GUI registry.
MRG o 02:27:58 UTC potwierdził tę samą sesję 94AD, pięć przypisań Escape
w profilu i brak rozpoznanego dialogu potwierdzenia w bieżącym root przy
block0. Celowana Ghidra wykazała, że zmierzona lista context+1D8 obsługuje
tooltipy; wcześniejsza hipoteza globalnego rejestru klawiatury była błędna.
Nie jest to dowód odbiorcy Escape. [Kontrakt dialogu](docs/potwierdzenie-anuluj-kontrakt-20261020.md).
MRI20 o 03:02 UTC: dwie próbki/final2, pełne otwarte MRW; aktywny stos
zawiera jeden kontekst, bez close_window w jego 193 akcjach. Profil ma
przypisany Escape, lecz nie potwierdzono odbiorcy. Właściciel lobby ma
zero modeli popupu przy block0. Wynik nie wyjaśnia historycznego block1.
Następny krok: na polecenie użytkownika zaplanować implementację po przejściu
do trybu planowania. Bieżący zbiór wyników zapisany; bez dalszych prób i poprawek;
ustalenie pełnej drogi close_window oraz Anuluj pozostaje otwarte.
Kampanii nie uruchamiano; instalacja i start wymagają
osobnych zgód. Pełne operacje zestawów pozostają za stabilnymi powrotami.

## Poprzedni zapis przygotowania 94AD

[94AD](build/reports/lobby-stabilization-artifact-94AD2D442E31-20261020.md)
zbudowana 20 października o 00:49:58 UTC: Core Werror i **2769 PASS**
(transport 1073, actual-Core retired 55, nawigacja 1290, parser 351).
Niezależny audit 437 SHA PASS, 418 wejść przed/po/obecnie zgodnych,
closure 181 i 408 pozostałych bazowych C/H/INC bez zmian.
**Zainstalowana 20 października o 02:59 lokalnie**, po osobnej zgodzie na
wymianę: zamknięta gra, EXE 1.0/C0DB, manifest i cztery pliki zgodne.
Kopia 76DA i manifestu: `build/inprocess-backups/20261020-025948-775-tooltip-sync-scope-de096d5b/`.
Start49 został następnie wykonany; aktualny wynik opisano powyżej.
Zachowuje zakres czystego odczytu i sześć liczb
synchronizacji z AFAF (3594 PASS), dodając nieblokujący progress oraz
pojedynczy końcowy wpis po utracie biletu UI. Escape/invalidate bez wyniku
nie udają udanego otwarcia. Nie zmienia terminów, nie ponawia akcji i nie
otwiera panelu po czasie. Runtime skuteczności i szybkości czeka na próbę.

Pomiar RPH20 na 76DA: po BUSY jeden kolejny przebieg dał dwie pełne,
spójne próbki z final2 (313 ms, 49 414 RPM, 528 966 B). Trafiony element
jest przyciskiem lobby poza MRW/Zasadami, pod tym samym korzeniem; Close
ma pełną ścieżkę i poprawny canvas. To nie nowy NativePick ani dowód
historycznej tożsamości. Celowana Ghidra dwóch funkcji pozycjonowania
nie wykazała błędu ABI. Osobny ograniczony CFG testu kontenerów potwierdził
zwykłe granice prostokąta. Szczegóły: [raport](docs/stabilizacja-lobby-tooltipy-20261020.md#dalsze-rozróżnienie-timeoutu-i-geometrii--20-października).
Świeży RPG20 o 00:45 UTC potwierdził kolejność: MRW layer slot 1, lobby slot 2,
przegląd od końca, bez aktywnej trasy modalnej/priorytetowej. Przycisk lobby
obejmuje punkt zamknięcia MRW. Jedna pełna spójna próbka/final2 w 8 cyklach,
500 ms, 44 422 RPM, 488 470 B; reszta BUSY. Nie ma podstaw do pominięcia
RootPick. Bramek nie osłabiono. Następny krok: domknąć kontrakt osobnego
klawiaturowego close_window przed dalszym rozszerzaniem Zestawów.

[76DA](build/reports/lobby-stabilization-artifact-76DAAF4D79A8-20261020.md)
zbudowana19 października23:36:40 UTC (20 lokalnie), Core Werror i **5909 PASS**.
415 hashów przed/po/current, closure194,23 jawne zmiany,387 pozostałych
bazowych C/H/INC zgodne; niezależny audit/reviews PASS. Pierwszy build
odmówił na linku przed testami, drugi na nowej fixture mapy; finalny przeszedł.
Po dokumentacji testów nie ponawiać.

[Implementacja planu](docs/stabilizacja-lobby-tooltipy-20261020.md): jeden
ściśle potwierdzony PRE append może odtworzyć własnego obserwatora bez
drugiego bind/Show i odnowienia czasu. Profil ma bieżący serial/valid,
busy/drain daje niedostępne zera. Nowy komunikat niestabilnej treści nie
zamyka poprawnego rodzica. Dodatkowe numeryczne dane rozdzielają Mode117,
MRW Pick i pierwszą klauzulę popupstage6, bez zmiany bramek gry.

76DA **zainstalowana20 października01:47 lokalnie**, po odpowiedzi użytkownika
o zamykaniu gry i nowej jednorazowej zgodzie terminalowej bez prefix_rule.
Świeży closed/EXE1.0/C0DB/manifest4/pliki4/backup PASS. Kopia6C7C+manifest:
`build/inprocess-backups/20261020-014748-119-lobby-stabilization-97debeb1/`.
[Start48](build/reports/lobby-stabilization-start-20261020-48.json): jeden
request19 października23:47:49 UTC, PID23452/creation134369272711482984,
loadedCore76DA/base140714560323584/size9744384; EXEbase140700125233152/
size144310272, pliki i sesja przed/po zgodne. Zero wejścia/kampanii.
48 zużyty; nie używać ponownie zapisanej reguły/launchera.
Natywne zamykanie Zestawów i Zasad wymaga rozstrzygnięcia w grze;
edycja/zapis/zastosowanie/nadpisanie/usuwanie zestawów pozostają za tym etapem.
Próba NVDA76DA: Dyplomacja nadal niestabilna/timeout, dziecko Religii
podstawowej timeout. Świeże własne logi: ROOT1924 ponownie PRE136, nadal
nierozdzielona kwalifikacja sync/ponowna zmiana; timeout1926 ma poprawne
valid0/zera,1928 własny profil READ_TIME. MRW Close11–18 trafia w inny
element; reported powrót po wielu Escape nie ma MRW dispatch/ACK w tym
przedziale. RulesClose19 ma poprawne Mode i zamknięcie potwierdzone przez
użytkownika. Szczegóły i logi w raporcie implementacji powyżej.
Metadane trafionego elementu odczytano jak opisano w RPH20 wyżej.
AFAF ma zbudowane latch sync i wąski pure readscope; runtime jeszcze czeka.
Bez kampanii.
Każdy późniejszy start wymaga NOWEGO launchera i jednorazowej zgody;
historycznych48/47/45 nie używać.

## Poprzedni etap: BFA0 gotowa; powrót z Zestawów nadal badany

[BFA0](build/reports/preset-return-access-artifact-BFA09C0DB5AE-20261020.md)
zbudowana 19 października, 22:41 UTC (20 lokalnie): Core Werror,
kontroler842/aktor118/diagnostyka22/nawigacja1253 — **2235 PASS**.
408 źródeł przed/po, closure182, poza jawną deltą399 bazowych C/H/INC zgodne.
Pierwsza próba odmówiła na kolejności deklaracji przed testami; poprawiona
przez czysty forwarder, bez rozszerzenia rodziny diagnostyki. BFA0 nie jest
zainstalowana. Dokańcza czysty odczyt MRW po BUSY w pierwotnych300ms
i zapisuje wynik jednego istniejącego Pick. Nie jest jeszcze naprawą
natywnego trafienia ani potwierdzonym powrotem.

[Wspólna6C7C](build/reports/preset-diplomacy-access-artifact-6C7C72DBEB34-20261019.md)
zbudowana 19 października, 02:52 UTC: Core Werror i10 suite, **6708 PASS**.
Niezależny review potwierdził405/405 źródeł przed/po/current,379 bazowych
C/H/INC poza allowlist bez zmian, closure192, archiwum i10 logów zgodne.
Dwie wcześniejsze
próby poprawiły wyłącznie nową fixture (link parsera i trigger overlap16/8);
produkcja pozostała zamrożona. Nie ponawiać testów po dokumentacji.

Zestawy mają Informacje/Katalog/Powrót i prywatny odczyt jednej nazwy.
Tab zmienia obszar, strzałki/Home/End przeglądają, Escape lub Enter na Powrocie
żąda zamknięcia samych Zestawów; próba obecnej6C7C odmawia. Edycja, wybór
i zapis nadal niepodłączone.
Dyplomacja ma pozycyjne etykiety kategorii/relacji/organizacji i osobne źródło
Alt+T, z model/member/path/definition proof i ROOT noAction dwóch klas.
V45c potwierdził15/15 źródeł w otwartej Dyplomacji na91C9, nie treść body.

6C7C **zainstalowana 19 października, 02:59 UTC**, po zwykłym zamknięciu
przez użytkownika i świeżej jednorazowej zgodzie require_escalated bez
prefix_rule. Guard closed/EXE1.0/C0DB/manifest4/pliki4 i kopie PASS.
Rollback Core91C9+manifest:
`build/inprocess-backups/20261019-045909-171-preset-diplomacy-access-9fadaf45/`.
[Start47](build/reports/preset-diplomacy-start-20261019-47.json): jeden request,
PID13076/creation134368523522028800, loadedCorebase140714754244608,
size9732096; EXE/manifest/pliki zgodne. Zero wejścia/kampanii.
Niezależny odczyt raportu47 i kopii/displaced potwierdził old91C9,
identyczny stary manifest i fixed3, bez ponownego odczytu procesu lub testów.
47 zużyty,46 odłożony,43/45 zużyte; każdy późniejszy start wymaga nowego
launchera i nowej jednorazowej zgody. Nie używać zapisanej reguły47 ponownie.

20 października użytkownik potwierdził odczyt okna Zestawów; katalog jest
pusty, więc rzeczywiste nazwy pozostają niesprawdzone. Escape odmawia
naprzemiennie z powodu zasłonięcia kontrolki lub niepotwierdzonego okna.
Świeży odczyt własnego logu, 19 października 22:23 UTC (20 lokalnie),
potwierdził inną sesję: PID16276/creation134369197415506678, Core6C7C,
EXE/manifest4/pliki4/moduły przed i po PASS. Nie używać PID47 jako bieżącego.
Wszystkie15 żądań Close mają ACT_OCCLUDED/native_rejection5: root Pick
nie zwraca exact Close, przed kontrolą Mode; thread i wiek15–46ms poprawne.
Log nie zawiera zwróconego widgetu lub geometrii.
[ReturnV1](docs/zasady-zestawy-powrot-20261020.md) z22:30 UTC: trzy cykle,
jeden pełny NAV_BACK/final2 w4ms, dwa cykle odmawiają przez jawny context-update
BUSY. Spójne metadata: binder/enabled/modal/surface/path1, brak dzieci Close;
bez dowodu NativePick, fokusu lub historycznej intencji.360ms, zero callów/wejścia.
20 października użytkownik potwierdził awaryjne wyjście z Zestawów
przez Ctrl+Shift+F12 → Escape → Ctrl+Shift+F12. Wyjście z samych Zasad
nadal było niestabilne. To ocena obecnej6C7C, nie próba BFA0; nie ponawiać
udanego wyjścia awaryjnego. Nie wykonywano nowego pomiaru procesu lub testów.
Następny krok: odczyt pozycji Dyplomacji i jeden Alt+T na źródle relacji
na obecnej DLL, przed kolejną wymianą. Przy odmowie nie ponawiać akcji.
Zagnieżdżony tooltip i Escape samych Zasad nadal niepotwierdzone.
Edycja/zapis pozostają niepodłączone. Nowa funkcja BFA0 dopiero po wymianie.

## Poprzedni etap: odczyt Zestawów i źródła tooltipów Dyplomacji przed wspólną wymianą

[DLL 0969](build/reports/tooltip-witness-list-diag-artifact-096985099AF7-20261019.md)
zbudowana 19 października, 01:45 UTC: Core Werror, klatka 360/360,
provider 81/81, schema 64/64 — **505 PASS**. Źródła przed/po i archiwum
zgodne, niezależny review PASS. Zawiera poprawkę osobnych warstw Zestawów
z 917B i [diagnostykę pierwszej klauzuli odmowy listy](docs/tooltipy-lista-witness-diagnostyka-20261019.md).
Brak nowych odczytów gry, zmian guardów, waitability, TTL lub natywnych akcji.
Nie powtarzać testów po samych zmianach dokumentacji.

Ostatnia potwierdzona instalacja to 91C9/start45, PID45604,
creation134368441771887268; to historyczny pomiar, nie świeża kontrola procesu.
Użytkownik nadal zgłasza wielokrotne Escape z Zasad i odmowę dziecka tooltipu.
V45 wskazuje LIST_CHANGED na LISTS_BEFORE; konkretna klauzula jeszcze nieznana.
[Escape Zasad](docs/zasady-escape-mode-20261019.md) odmawia na obu natywnych Mode;
to odrębne od naprawionego warunku warstw Zestawów. Nie omijać tej bramki.
Edycja i zapis zestawów nadal niepodłączone; bez kampanii.

Użytkownik **odłożył wymianę**: prosi najpierw o wstępną obsługę okna
Zestawów oraz dostęp do ikon z tooltipami w Dyplomacji kraju. Nie potwierdził
zamknięcia; pozostawił Dyplomację otwartą do odczytowego pomiaru.
[Odczyt Zestawów](docs/zasady-zestawy-odczyt-20261019.md) jest przygotowany:
Informacje, Katalog i Powrót, prywatna mowa jednej nazwy, osobne pozycje,
bez draftu/edycji/zapisu. Produkcja i fixture przeszły review; jeszcze bez
kompilacji i próby. Source.inc pozostaje bez zmian; testowy guard main pozwala
nowemu reader testowi współdzielić rzeczywiste źródło i RDS fixture.

Pomiar Dyplomacji V45 z 19 października, 02:11 UTC, potwierdził świeżą
sesję45/EXE/manifest4/pliki4/Core przed i po, dwie spójne próbki i final2.
191 węzłów zawiera 15 źródeł CUSTOM z dwóch klas non-button.
[V45c z02:33 UTC](docs/dyplomacja-zrodla-tooltipow-20261019.md) potwierdził
15/15 członkostw i indeksów: jedna organizacja, trzy kategorie, 11 relacji.
Dwie spójne próbki/final2, exact pre/post PASS, 282ms; bez nazw/body/callów.
V45b miał błąd tablicy ścieżki w sondzie i odmówił przed modelami; zachowany.
Celowana Ghidra 7/7 oraz metadane instrukcji ustaliły dekodowanie rekordów.
[ROOT noAction dla tych dwóch klas](docs/tooltipy-zrodla-kontenery-20261019.md)
jest przygotowany i niezależnie przejrzany, bez nowych odczytów lub osłabienia
pozostałych guardów; typed dziecko pozostaje TEXT-only. Jeszcze bez builda.
Następny krok: dopiąć osadzone proofy źródeł do nawigacji i wykonać jeden
wspólny celowany build. To nie potwierdzenie odczytu body ani NVDA.
0969 i nowe skrypty46 pozostają zamrożoną, nieużytą bazą; nie instalować
ani nie uruchamiać gry. Skrypty45 zużyte;44 odłożony, nie używać.
Readery V45 i ich istniejące raporty zachować. Każdy późniejszy start wymaga
NOWEJ jednorazowej zgody terminalowej bez prefix_rule i świeżego guardu.

## Poprzedni etap: 917B gotowa; doprecyzowanie odmowy listy callbacków tooltipu

[91C9](build/reports/preset-keyboard-surface-artifact-91C925237B4D-20261019.md)
jest zainstalowana po guardzie closed/EXE/version/manifest4/pliki4 i kopii.
Zawiera diagnostykę tooltipu i mapy. Core/source943/actor118 PASS;
szczegóły wcześniejszej odmowy i poprawki skryptu wymiany7 PASS w
[raporcie instalacji](build/reports/preset-keyboard-install-attempt44-20261019.md).
Kopia do7D02 z manifestem:
`build/inprocess-backups/20261019-024253-977-preset-keyboard-81283fef/`.
Nowa jednorazowa zgoda bez prefix_rule uruchomiła [start45](build/reports/preset-keyboard-surface-start-20261019-45.json):
requested00:42:55.3060798Z, PID45604/creation134368441771887268,
start00:42:57.1887268Z, loadedCorebase140714561568768/size8478720;
EXE C0DB/version1.0/manifest4/pliki4 zgodne. Jeden start, bez wejścia/kampanii.

Użytkownik otworzył Zestawy dopiero za drugim razem; pierwsza próba dała
aktualizację GUI. Jeden Escape odmówił przed dispatch. [V45/V45b](docs/zasady-presety-kontrakty-20261018.md#91c9-start45--otwarcie-i-odmowa-powrotu)
potwierdziły pełne źródło/final2 i błędny wymóg równości warstw Rules i lobby
przy tym samym root/context. Nie ponawiać nieudanej akcji na91C9.
[Gotowa917B](build/reports/preset-separate-layers-artifact-917BECEFD01E-20261019.md):
Core Werror/source1038/actor118=1156 PASS, źródła przed/po zgodne, review PASS.
V45c: poprawiony helper workspace ma1 spójną parę metadanych/final2,
actual/split surface1 i dalsze guardy1, nadal przy installed91C9.
Bez ponawiania udanego pomiaru.917B niezainstalowana. Użytkownik odzyskał
powrót do Zasad przez pause → nativeEscape → unpause → Tab; to nie próba
nowej DLL. Changed32BEB70 tylko ustawia flagę; edited3163520/editor
to evaluator captured expression, nie dowód aktualizacji draftu. Edycja
i zapis nadal niepodłączone; bez odczytu nazwy/payloadu lub zmian.

Tooltip dziecka na91C9 odmawia format/źródło lub timeout. [Nowy log45](docs/tooltipy-witness-i-gotowosc-mapy-20261019.md):
parent inline OK, oba child Show→fatalny WAIT_WITNESS6, witness_result7 =
TNF_LIST_CHANGED, stage5 = LISTS_BEFORE; przed ready/semantyką. Pierwszy
request obserwował oba callbacki na HWND13564, drugi miał TID0; to nie dowód
zmiany wątku. Root konkretniejszej klauzuli listy jeszcze nie zna.
Pierwszy TooltipChildEvidenceV45 ma pełny pre/post PASS; fixedruntime/
preparation reports istnieją — nie uruchamiać go ponownie/nadpisywać.
Przygotowywana consumer-only diagnostyka list_kind/reason/mask z istniejących
odczytów, bez zmiany guardów/waitability. Ownlog45
potwierdził dwa epizody ostrzeżenia mapy na stage6 (cały popup proof),
recovery766ms/3219ms. Nie dowodzi to widocznego popupa ani konkretnej
rodziny; list_visible0. Dokładniejszy podetap wymaga latch podczas epizodu.

Escape z Zasad nadal wymagał wielu prób. Ownlog45: id117/token9..18 to
ACT_DISABLED9/native_rejection2 (oba Mode FALSE), token19 dispatch7;
bez dedykowanego CLOSED_ACK. To odrębna bramka od MRW layer. ABI i tag0
z istniejącej Ghidry/instrukcji poprawne; konkretne TLS/global/D0 niezmierzone.

Następny krok: zamknąć review diagnostyki listy i rzeczywistego schema fixture,
potem jeden celowany build/test.917B pozostaje do wspólnej wymiany; nie prosić
jeszcze o restart ani kolejną próbę tooltipu/klawiszy użytkownika.
Readery V45 mają atomowe NoClobber, AST/review PASS; pomiar pre/post exact
sesja/EXE/manifest4/pliki4/Core/archive i źródła PASS. DLL/testów C nie
ponawiać. Launchery43 i45 zużyte;44 nieużyty, odłożony z powodu zapisanej
przez UI reguły allow. Każdy kolejny start wymaga nowej jednorazowej zgody.
Bez kampanii i zapisu. Następny start tylko po nowej jednorazowej zgodzie.

## Poprzedni etap: AE34 gotowa; warianty Zasad potwierdzone na E136

Użytkownik na E136 nadal otrzymuje timeout dziecka. Świeży pinned41 odczyt
własnych logów potwierdził pełną zgodność sesji/EXE/manifest4/pliki4/Core
przed/po. `tooltip-runtime-requests-38388-134368328510748134.txt`:
root OK, child timeout2421ms/stage131;11 zakończonych boundary/1738773us,
factory0. To log podczas resident BUSY: providerNULL daje phase/ledger0,
profil source/actor pozostał z rodzica; nie interpretować jako terminalnej
fazy START albo czasu buildera/factory. [Dowody i kontrakt optymalizacji](docs/tooltipy-dziecko-wynik-w-zakresie-20261018.md).

[Gotowy AE34](build/reports/tooltip-source-memo-artifact-AE342EF85652-20261018.md)
współdzieli wynik pełnego frozen MapSource proof tylko w exact owner/TLS/
RDS/epoch. Obie próbki/final2/live guards/TTL/native bez zmian; osobne
body/link/ancestor proofy pozostają. Review poprawił zbyt szeroki expected
key na adapter-owned origin/pins; mieszane źródła przodków mają test.
Core Werror/271+473+1253=1997 PASS;10odwołań daje1pełny snapshot/2samplery.
Źródła przed/po identyczne, review bez blockerów. To nie runtime/NVDA dziecka.

Na E136 użytkownik potwierdził otwarcie Zasad oraz „Zmiany są dokonywane
i potwierdzane” po odwracalnej próbie wariantu trudności. Nie powtarzać
tej udanej próby. AE34 niezainstalowana; nadal E136/start41.
InstallerAE34/launcher42 gotowe, nieużyte. Użytkownik odłożył zamknięcie,
aby dokończyć inne próby obecnej E136.19 października potwierdził zmianę
Ironmana, ale nieprzewidywalny Enter/minimum3naciśnięcia. Nie uznawać UI
za ukończony ani ponawiać zmiany. Pinned41 activation-only pre/post PASS:
ostatnie dwa id118/token25,26 dispatched7/native0/62ms; nie są ACK.
Kod ujawnił silent innerPanelBUSY, post-RPC300ms arm loss i silent rearm
przy mismatch; poprawka własnego UI w przygotowaniu, jeszcze bez builda.
AE34 nie zawiera tej kolejnej poprawki. Minimalne otwarcie Zestawów przez
End→Góra→Enter odmówiło: „Nie potwierdzono możliwości wykonania akcji...”.
Świeży activation-only41 (raport221252) nie zawiera nowego wywołania po
token26. To nie rozstrzyga konkretnej bramki przed postem; nie ponawiać
Entera ani zakładać otwartego okna. Jeden następny krok: rozdzielić źródło
i przygotowanie tej odmowy oraz dokończyć poprawkę potwierdzenia panelu.
Bez zapisu, resetu lub kampanii.
Wymiana AE34 nadal wymaga zwykłego zamknięcia, pełnego guardu i kopii;
nowy start42 osobnej jednorazowej zgody bez prefix_rule.

## Poprzedni etap: instalacja E136 i start41

Na ECFF/start39 użytkownik potwierdził Lista→Anglia→Tab, rodzica Alt+T
i powrót Escape oraz otwarcie/powrót Zasad. Nie powtarzać tych prób.
Dziecko tooltipu daje timeout BIND; [diagnoza i poprawka08F8](docs/tooltipy-dziecko-timeout-bind-20261018.md).
Wariant Zasad nadal bez potwierdzenia: częsty globalny unavailable Enter.
[Log i pomiar39](docs/zasady-enter-bramka-20261018.md): brak id118,
frame/update BUSY, jeden final2 spójny binder obu strzałek. Powrót z Zasad
zadziałał; możliwy początek odmowy kontrolek po powrocie pozostaje zgłoszeniem.

[Gotowy E136](build/reports/tooltip-rules-input-artifact-E1361F223F82-20261018.md)
łączy tooltip boundary08F8 z bounded10ms pure Rulespoll i usunięciem
pomijania poll po unavailable notice własnych Zasad. Numeric snapshot
bramki bez treści. TTL/gates/no replay/ABI bez zmian. Core Werror i
340+1287+1253=2880 PASS, źródła przed/po identyczne, review bez blockerów.
To nie potwierdzenie poprawy NVDA/zmiany wartości lub body dziecka.

Po odpowiedzi „Zamykam” guarded install18 października potwierdził brak EU5,
EXE/version1.0/C0DB i Active manifest4/pliki4. Zmieniono tylko Core naE136;
kopia doECFF z manifestem: `build/inprocess-backups/20261018-232954-685/`.
Hash starej DLL w kopii zgodny. Nowa jednorazowa zgoda terminalowa **bez
prefix_rule** uruchomiła [start41](build/reports/tooltip-rules-input-start-20261018-41.json):
requested21:34:09.0718139Z, PID38388/creation134368328510748134,
start21:34:11.0748134Z; loadedE136 base140714750050304/size8466432,
EXE C0DB/manifest4/pliki4 zgodne. Launcher41 zużyty, zero wejścia/kampanii.
Nie używać kandydata08F8/launchera40 ani zużytych35/37/38/39/41.
Sondy/logreadery pinned39 są historyczne i na nowej sesji odmówią.
Aktualny wynik próby dziecka i jeden następny krok opisane na początku.

## Próby tooltipów i instalacja ECFF

18 października użytkownik na ECFF/start39 potwierdził: „Przejście do
zakładek tym razem zadziałało” po wyborze Anglii i pojedynczym Tab.
To potwierdzenie użytkowe tego przejścia w jednej sesji; nie powtarzać.
Nie obejmuje wszystkich krajów i klawiszy wyjścia.
Następnie użytkownik potwierdził otwarcie panelu po Alt+T na „Religii
podstawowej”. Tab→Enter na nazwie religii zakończył się „Przekroczono limit
czasu”. Rodzic został zlecony do pozostawienia; brak potwierdzenia dziecka
i powrotów. Nie ponawiać udanych prób Listy i Alt+T ani nieudanego Entera.

18 października użytkownik zgłosił, że po wyborze Anglii klawisze dają
wyłącznie odmowę bieżącej Listy. Ostrzeżenie kontrolek podczas wczytywania
lobby też pozostało; jego całkowitego usunięcia nie deklarujemy.
[Świeże logi sesji38/6ABA](build/reports/social-profile-activation-33392-20261018-195709.txt):
Select confirmed13, następnie Close dispatched7/native_rejection0, brak ACK,
potem odmowy stage1. Nie był to brak przyjęcia Tab.

[Runtime V38](build/reports/lobby-list-close-state-33392-134368261512022434-6ABA-20261018-v38.txt):
3/3 spójne rundy i pełne źródło/final2, CLOSED1/Vars false, strictBack/List1,
typed row0, header list_box.flags4028, źródło1714/selected unique/member current1.
Pełny odczyt źródła15–16ms; 344ms/51732 RPM/671103B całości. EXE C0DB,
manifest4/pliki4 i załadowany Core6ABA przypięte przed/po. Nie czytano
własnego saved job/cache; statyka dowodzi błędnego wymogu starego OPEN stampu.

[Gotowy ECFF i sprawdzenia](build/reports/list-closed-ack-artifact-ECFF4659A123-20261018.md):
ACK fizycznego CLOSED oddzielony od starego źródła; pełny świeży odczyt przed
udostępnieniem opisu. AlreadyClosed opuszczany lokalnie bez nowego toggle.
Admission/HWND, wybrany kraj, strict, pierwotne gen/8s pozostają wymagane.
Core Werror i siedem celowanych suites/4715 checks PASS, review bez blockerów.
Fixtures obejmują realną mutację path/Vars/source oraz awarię nowego źródła;
nie są próbą NVDA.

Po odpowiedzi „Zamykam” świeży guarded install potwierdził brak EU5,
bieżącą ścieżkę EXE/version1.0/C0DB, Active manifest4 i wszystkie cztery
własne pliki. Zmieniono tylko Core na ECFF. Kopia do6ABA z manifestem:
`build/inprocess-backups/20261018-221350-836/`; hash kopii potwierdzony.

Nowa jednorazowa zgoda terminalowa **bez prefix_rule** uruchomiła start39.
[Raport](build/reports/lobby-list-closed-ack-start-20261018-39.json):
requested20:32:24.5778430Z, PID41724/creation134368291466873127,
start20:32:26.6873127Z; załadowany ECFF base140713219522560/size8458240,
EXE/manifest4/pliki4 zgodne. Launcher39 zużyty; nie ponawiać35/37/38/39
ani starego36. Bez sekwencji wejścia lub kampanii. Następny start wymaga
kolejnej jednorazowej zgody, niezależnie od historycznych allow.

Odczyt logów zakończony; poprawka i aktualny następny krok opisane wyżej.

## Instalacja6ABA i wcześniejsze sprawdzenia

[Gotowy6ABACDC0FE88 i sprawdzenia](build/reports/lobby-list-exit-artifact-6ABACDC0FE88-20261018.md):
jawny exit Listy przez full toggle/strict CLOSED ACK, zachowanie kierunku
Zasad podczas idle BUSY, odczyt władcy i etykieta+N, diagnostic native_rejection.
Core Werror i14 celowanych suites/10954 checks PASS; niezależny review bez
blockerów. To własne fixtures, nie dowód działania nowego aktora/NVDA.

[HeaderV2](build/reports/country-header-metadata-40996-134368200738531885-AEFF-20261018-v2.txt)
na starej sesji37/AEFF:3/3 spójne rundy/final2, ruler raw142→plain28,
parse1/readable1/item_current1. Maska839hex potwierdza dokładnie styl lastname.
Etykieta+N jest obecna; body/target/nazw nie logowano.547ms/71379 RPM/815544B;
EXE/manifest4/pliki/moduł AEFF zgodne przed i po. To odczyt gry i nowy czysty
parser, nie odsłuch NVDA ani tooltip dziecka. Source hidden nadal niezmierzony.

Po odpowiedzi użytkownika „Zamknięte” świeży guard potwierdził brak EU5,
ścieżkę EXE/version1.0/hash C0DB i manifest4 oraz cztery własne pliki.
Zmieniono tylko Core na6ABA. Kopia do AEFF:
`build/inprocess-backups/20261018-214148-186/` wraz z manifestem.

Nowa jednorazowa zgoda terminalowa bez prefix_rule uruchomiła start38.
[Raport](build/reports/lobby-list-exit-start-20261018-38.json): requested19:42:29.229Z,
PID33392/creation134368261512022434, start19:42:31.2022434Z;
Core6ABA załadowany base140713219522560/size8458240, pliki/manifest4 zgodne.
Launcher38 zużyty; nie ponawiać35/37/38 ani starego36. Bez sekwencji wejścia
lub kampanii. Następny start wymaga nowej jednorazowej zgody.

Próba Lista→wybór Anglii→Tab na6ABA zakończyła się blokadą opisaną wyżej.
Sort nadal NativePick3, Rules close
nadal native disabled9 bez rozróżnienia starego logu. Nie deklarować ich naprawy.

## Diagnoza przed wymianą6ABA

[GUI4 i diagnoza](docs/tooltipy-brak-oferty-20261018.md): dokładna sesja37/
EXE/manifest4/cztery pliki/załadowany AEFF zgodne przed i po. Trzy spójne
rundy/final2: natywna Lista nadal widoczna, własny typed popup wiersza,
strict0/READ1. Native focus i receiving zerowe, binding FREE bez konfliktów.
To blokuje ofertę Map przed bramką Alt+T; nie jest historycznym pomiarem T.
Nie rozszerzamy strict tooltipów do READ. Own/PDB v1 nie dał pomiaru;
po zmianach typów nie odbudowywać jego offsetof przeciw staremu AEFF.

Przygotowany kod: jawny Tab/ShiftTab/Escape z Listy zachowuje obszar do
pełnego native toggle i świeżego ACK ukrycia/Vars/wyboru/źródła/strict.
Pending naming odmawia bez odłożonej akcji. Oryginalny tick/gen/deadline,
bez drugiego Select, bez retry. Celowana Ghidra12.1.4 zgodnego EXE1848560/1810E40
w istniejącym TEMP/no-analysis zakończona; zgodna z wcześniejszymi
instrukcjami i kontraktem całego zdarzenia. Build/instalacja opisane wyżej;
zamknięty header źródła nadal wymaga odwrotnego pomiaru.

Użytkownik potwierdził odczyt Zasad i opis przez Enter na AEFF. Próba
Prawa→Enter→Enter nie zmieniła wartości; Enter czytał opis starej wartości.
Statyka wykazała kasowanie direction/confirmation przez idle BUSY między
klawiszami. Poprawka zachowuje pin przy braku klawisza i oryginalne15s;
Enter podczas BUSY jest anulowany z jasnym komunikatem, bez replay.
Nie utożsamiać tego z osobno zmierzoną przyczyną próby lub sukcesem zmiany.

Nagłówek został później zmierzony w V1/V2, a pełny build zakończony;
aktualne sprawdzenia i jeden następny krok są w najwyższej sekcji.

## Potwierdzona sesja AEFF i pochodzenie bieżącej diagnozy

Na Podsumowaniu Królestwa Anglii użytkownik nie otrzymał żadnej odpowiedzi
po lewym Alt+T. Pod nagłówkiem kraju usłyszał nieopisane „+1”; następna
pozycja, być może władca, odmówiła odczytu. To jego wskazanie, nie dowód
konkretnego typu formattera. Nie ponawiać Alt+T przed diagnozą oferty.

Odczyt własnych logów18:12:14Z: dokładna sesja37/EXE/manifest4/cztery pliki
i załadowany AEFF zgodne przed i po. Nie ma pliku tooltip-preparation ani
tooltip-runtime. [Log aktywacji](build/reports/social-profile-activation-40996-20261018-181214.txt)
potwierdza dwa Select: prepared1/clear1/dispatched1/confirmed1, result13,
125ms. To runtime Clear i świeżego ACK, uzupełnione oceną użytkownika.
Nie jest dowodem przyjęcia Alt+T. Późniejsze GUI4/header zastąpiły potrzebę
sondy liczbowych pól własnej DLL; wynik opisano wyżej.

18 października użytkownik potwierdził wybór kraju z Listy na AEFF.
Zauważył mniej ostrzeżeń o niepotwierdzonych kontrolkach mapy; po pojawieniu
się przycisków wystąpiło jedno. To ocena NVDA jednej sesji, bez pomiaru
latencji i bez dowodu całkowitego usunięcia stanów przejściowych.
Nowy `map_select_proof` opisano wyżej. Udanej selekcji nie powtarzać.

18 października użytkownik potwierdził, że wybór kraju na EFE6 nie działa;
próba tooltipu opisu jest przez to niedostępna. Dalszych prób tych samych
odrzuconych akcji na EFE6 nie wymagamy. Kampanii nie uruchamiano.

[Pomiar V3 i kontrakt](docs/wybor-kraju-i-puste-zasady-20261018.md): dokładna
sesja42536/EXE/manifest4/załadowany EFE6 sprawdzone przed i po; źródło1714
i locale final2. Dwie spójne rundy potwierdziły własny popup wiersza,
strict0/READ1 oraz dokładnie pusty wybór0/FFFFFFFF odrzucany przez Rules.
Jedną rundę BUSY odrzucono. Nie wykonano native Clear ani wyboru.

Gotowy [AEFF853F24E0 i pochodzenie](build/reports/lobby-selection-rules-artifact-AEFF853F24E0-20261018.md)
łączy wcześniejsze sortowanie/mowę z osobnymi poprawkami:

- Select: pin jedynego rozpoznanego popupu, unikalny Country w źródle,
  niezależna własność worker/HWND i brak pozostawionej kwarantanny.
  Clear3136970 najwyżej raz, potem cały strict proof od nowa i świeży ACK
  wyboru; bez starego widgetu, odnowienia terminu lub replay.
- Rules: dokładnie pusty tuple jest poprawnym pinem. Otwarcie CLOSED może
  przejść ze znanym popupem do pełnego NativePick/eventu; odczyt, edycja
  i zamknięcie nie dziedziczą tego wyjątku.

Core Werror oraz surface728, Select254, navigation1208, Rules174,
Rules readscope64 PASS w jednym celowanym przebiegu. Niezależny review
zamknięty po poprawce izolującej wyjątek Clear od następnego Alt+T.
Ghidra zgodnego EXE3136970/323D580 i instrukcje potwierdzają kontrakt;
fixtures nie wykonują rzeczywistego Clear/pickera/eventu ani NVDA.

Po potwierdzonym zwykłym zamknięciu aktualizator sprawdził brak EU5,
bieżącą ścieżkę/version1.0/hash EXE C0DB i manifest4 oraz własne pliki.
Zmieniono tylko Core na AEFF. Kopia do EFE6:
`build/inprocess-backups/20261018-200018-199/` (wraz z poprzednim manifestem).

Nowa jednorazowa zgoda bez prefix_rule uruchomiła start37 o18:01:11.633Z;
launcher37 jest zużyty. [Raport](build/reports/lobby-selection-rules-start-20261018-37.json):
PID40996, creation134368200738531885, start18:01:13.8531885Z;
załadowany Core AEFF, base140713219588096/size8429568, manifest4 i pliki
ponownie zgodne. Bez wejścia klawiatury, kampanii lub ponowienia startu.
Nie wznawiać wykorzystanych35/37 ani starego launchera36 przypiętego72E8.

To historyczny punkt wejścia do późniejszego pomiaru GUI4, nie kolejna
próba do wykonania. Bez Graj/kampanii.

## Poprzedni etap: dalsze próby EFE6; sortowanie i mowa A42E gotowe

18 października natywne sortowanie na EFE6 odmówiło „Nie potwierdzono
żądania sortowania”. [RPM V2 i kontrakt](docs/sortowanie-podpowiedz-wiersza-20261018.md):
dokładny EXE/manifest4/załadowany EFE6 w sesji42536 sprawdzone przed i po;
READ3/3, strict0/3, spójna powierzchnia strict0/READ1 trzy razy/final2.
Źródło1714 i locale final2. To blokada przed postem, nie wykonanie akcji.

Gotowy A42E dodaje tylko MLS precondition dla rozpoznanego tooltipu wiersza.
Pełny NativePick special/root, blocked/mode, świeżość, repeat i event12/13
pozostają wymagane; zasłonięty przycisk nadal odmawia. Bez dismiss/replay
i bez zmiany CountrySelect/global strict. Zawiera też mowę72E8.
Core Werror/surface635/aktor90/readscope64/navigation1002 PASS, review
bez blockerów. Rzeczywisty NativePick/event/ACK jeszcze do próby w grze.
[Artefakt A42EF5A44A49 i pochodzenie](build/reports/lobby-sort-pick-artifact-A42EF5A44A49-20261018.md).

Użytkownik chce przejść pozostałe dostępne próby przed wymianą; A42E oraz
72E8 nie są zainstalowane. EFE6 nadal zainstalowany. Następna próba wyboru
kraju z przefiltrowanej Listy również odmówiła „Nie potwierdzono żądania
wyboru kraju”, bez ponawiania. Ten wariant pozostaje oddzielnym kontraktem;
nie rozszerzać na niego precondition MLS. Kampanii nie uruchamiano.

Wejście do Zasad także odmówiło. Log42536 z17:26:20Z: request_stage2,
view_stage4 oraz14, bez postu. Stage2 obejmuje widok i mgr_selection;
view14 oznacza OK, powierzchnia jest dopiero stage4. Kod wymaga niepustego
kraju wyłącznie jako pinu; nie utożsamiać tej odmowy z popupem bez V3.
Tooltip zależny od opisu nie jest dostępny, bo nie udało się wybrać kraju.
Dalsze próby użytkownika na EFE6 są wstrzymane; nie ponawiać tych akcji.

Nowa celowana Ghidra12.1.4 zgodnego EXE, istniejący TEMP/no-analysis:
3136970:14B i323D580:5F1 zakończone. Potwierdzony Clear void(context)
usuwa cały stos, a aktualizacja kolejnej klatki może dodać tooltip ponownie.
Ciała pozostały w TEMP/lobby-selection-tooltip-clear-20261018.txt;
nie wywoływano tych funkcji. To nie jest jeszcze kontrakt użycia przez Select.

Jeden następny krok: V3 metadanych current tuple/typed Select identity,
mgr_selection i przycisku, ze wspólnym źródłem/final2. Po nim przygotować
wybór kraju i wejście do Zasad przed kolejną prośbą o wymianę. Nie pytać
teraz ponownie o zamknięcie; użytkownik dwukrotnie odroczył instalację.

## Poprzedni etap: filtr EFE6 potwierdzony; poprawka mowy72E8 gotowa

18 października użytkownik potwierdził na EFE6 brak odmów przy odczycie
kluczy, nazwy grup i liczby krajów, zastosowanie filtra, poprawny podzbiór
oraz powrót do Listy. Nie potwierdzono natywnego sortowania lub wyboru
kraju. Przygotowanie powtarzało mowę; podczas ładowania lobby pojawiały
się kilkukrotne odmowy kontrolek, potem interfejs się stabilizował.

[Gotowa poprawka72E8](docs/sortowanie-filtry-odczyt-busy-20261018.md#ocena-nvda-i-poprawka-mowy72e8):
osobna zapowiedź przygotowania raz na rzeczywisty begin; odczyt READY
i błędy niezależne. Map wyłącza wejście od pierwszej odmowy, lecz mówi
ostrzeżenie dopiero po ciągłej niegotowości500ms. Ponowne uzbrojenie wymaga
ciągłej gotowości500ms tego samego ownera. Bramki/aktor/Enter bez zmian.

Core Werror, Sort604, Map588, navigation1002 PASS w jednym celowanym
przebiegu, końcowy niezależny review bez blockerów. [DLL/PDB72E8 i pochodzenie](build/reports/lobby-speech-artifact-72E8A319E71E-20261018.md).
To testy własnego kontrolera; nowa mowa jeszcze do oceny NVDA.
Użytkownik zgłosił niepewne niewielkie spowolnienie po filtrze. Statyka:
dodatkowe wąskie proofy grupy/kraju, bez pełnego skanu geografii; czasu
nie mierzono i nie zmieniano tej ścieżki. EFE6 pozostaje zainstalowany.

Przed zamknięciem użytkownik zapytał o pozostałe funkcje do próby.72E8
jeszcze nie zainstalowany. Jeden następny krok: oczekiwana próba natywnego
sortowania na EFE6 z aktywnym filtrem — Lewa/Prawa, Home (Nazwa kraju),
Enter raz; po potwierdzeniu Escape i odczyt kolejności/podzbioru. Przy
odmowie bez ponawiania Entera. Bez wyboru kraju i uruchamiania kampanii.
Zamknięcie/instalacja72E8 są odroczone do zakończenia tej próby.

## Poprzedni etap: poprawka sortowania i filtrów EFE6 zainstalowana

18 października użytkownik potwierdził odczyt Listy na7F9E, ale zgłosił
częste odmowy kluczy sortowania i brak grup filtra. [Diagnoza i poprawka](docs/sortowanie-filtry-odczyt-busy-20261018.md):
czysty odczyt MLS rozróżnia teraz chwilowe frame/update BUSY od utraty
źródła. Ruch/Tab zachowują pierwotne300ms, katalog jeden termin15s;
checkpoint nie kasuje postępu, gotowe etykiety mają osobny pojedynczy drain.
Enter akcji, strict actor i ACK nie są odraczane ani ponawiane.

RPM w dokładnie sprawdzonej sesji39060/7F9E: pełna geografia i ponowna
walidacja1714 krajów/22 grupy przeszły w10297ms z88 przejściowymi BUSY.
To odpowiednik czystego modelu, bez etykiet/getterów/UI/NVDA, nie czas
kompletnego przygotowania. Nazwy grup i działanie filtra nadal do próby.

Core Werror oraz kontroler560/560 PASS po ostatniej poprawce fokusu.
Read-scope64, aktor54 oraz wcześniejszy przebieg Map555/navigation1002 PASS;
ostatnia zmiana dotyczyła tylko mowy po drain i jej fixture, tych dwóch
niezmienionych testów nie powtarzano. Niezależny review bez blockerów.
[DLL/PDB EFE6278836CE, hashe i pochodzenie](build/reports/lobby-read-busy-artifact-EFE6278836CE-20261018.md).
Po potwierdzeniu „Gra zamknięta” aktualizator świeżo sprawdził brak EU5,
dokładny EXE i manifest czterech własnych plików, zainstalował tylko Core
EFE6 i potwierdził hash po kopii. Kopia do7F9E:
`build/inprocess-backups/20261018-054858-368/`.
Nie wykonano sortowania, wyboru kraju ani startu kampanii.

Start35 po nowej jednorazowej zgodzie bez prefix_rule: żądanie UTC
2026-10-18T16:51:48.9527156Z, PID42536 od16:51:51.6270358Z,
creation134368159116270358. Załadowany Core EFE6 oraz EXE/manifest4 zgodne.
Raport `build/reports/lobby-read-busy-start-20261018-35.json`.
Launcher35 i marker wykorzystane; bez inputu/helpera/kampanii.

Jeden następny krok: oczekiwana próba użytkownika — Lewa/Prawa z Listy,
kilka kluczy Góra/Dół, Tab do filtra, oczekiwanie i odczyt kilku grup.
Pozostawić filtr otwarty; jeszcze bez Enter na kraju/kluczu lub zakresie.

## Poprzedni etap: odczyt listy7F9E działa — diagnoza odmów sortowania i filtra

18 października, po instalacji7F9E użytkownik potwierdził: „Nazwy i pozycje
są czytane”. To wynik próby otwarcia i odczytu Listy, nie ocena filtrów,
sortowania, wyboru kraju ani tooltipów. Kolejna próba: klucze sortowania
są czytane, lecz często odmawiają potwierdzenia przycisku/źródła; filtr
nie przygotował grup, dostępne wyłącznie Wszystkie kraje i różne odmowy.
Kod7F9E nadal zainstalowany, bez nowych zmian/testów lub działań gry.
Log39060 z03:21:22Z: tylko pierwszy namesbatch token5/id107, bez późniejszego
GROUPS. Statyka: MLS gubi BUSY klatki/update w BOOL; pojedynczy FALSE
filter_doc kończy przygotowanie. Udział tej przyczyny wymaga pomiaru.

Poprzednia próba na5860: po otwarciu Listy krajów „Nie potwierdzono
bieżących kontrolek mapy; nawigacja wstrzymana”. Filtrów nie sprawdzono.
To gałąź `mp_surface_ready(fresh,MP_BACK)` po udanym mp_snapshot, nie sam
snapshot grafu. Log sesji39928/creation134367591758204574 potwierdza
MP_LIST token7/id105 DISPATCHED, ACK widoczności i token8/id107 ACT_MAP_READ
o01:21:47Z. Pierwszy odczyt nazw już nastąpił; log nie dowodzi odsłuchu NVDA.
Przyczyna ustalona: naturalny popup TEXT w dolnej części fizycznego wiersza
kraju. [Kontrakt i pomiary V1/V2/V3](docs/lista-krajow-podpowiedz-blokujaca-20261018.md):
nowy czytnik na tej samej sesji dwa razy/final2 daje READ1/strict0.
Osobny READ służy nawigacji, MPC/MCO i lokalnym filtrom; wszystkie akcje,
wybór kraju i tooltip engine zachowują strict. Bez natywnego dismiss.

Core Werror; rzeczywisty surface528, popup264, MPC221, MLS actor54/controller324,
Map555, routing108, MCO232, navigation1002 PASS. Fixtures nie są oceną NVDA.
DLL/PDB7F9E8EDDF8E5 zarchiwizowane; [hashe i pochodzenie](build/reports/map-read-surface-artifact-7F9E8EDDF8E5-20261018.md).
Po „Zamykam” świeży aktualizator potwierdził brak EU5, dokładny EXE i cztery
własne pliki. Zainstalował tylko Core7F9E; kopia do5860:
`build/inprocess-backups/20261018-035514-837/`.

Start34 po nowej jednorazowej zgodzie bez prefix_rule: żądanie UTC
2026-10-18T03:07:27.5604220Z, PID39060 od03:07:29.5427022Z,
creation134367664495427022. Załadowany Core7F9E, EXE i manifest4 zgodne.
Raport `build/reports/map-read-surface-start-20261018-34.json`.
Launcher34 i marker wykorzystane; bez inputu/helpera/kampanii.

Jeden następny krok: ograniczony odczyt actual MLS/read-scope i pierwszej
odmowy, z osobnym wskazaniem frame/update versus source/model/binding.
Nie ponawiać akcji, nie wybierać kraju ani nie rozpoczynać kampanii.

## Poprzedni etap: instalacja5860 i przygotowanie filtrów

18 października użytkownik zlecił filtry zakresów dawnego drzewa.
[Lista i filtry](docs/plaska-lista-krajow-20261018.md) są przygotowane:
Lewa/Prawa → Sortowanie, Tab/Shift+Tab → Filtr geograficzny,
Góra/Dół/Home/End → zakres, Enter → lokalna projekcja, Escape → lista.
ALL nie czyta geografii; podział przygotowywany dopiero przy jawnym wejściu.
Sort zachowuje kryterium i pozycję po pełnym ACK/ref/geo proof; odmowa nie
przełącza na ALL. Ponowne świadome otwarcie listy jawnie ogłasza reset filtra.

Core Werror; model/RDS210, filter UI76, flat UI197, Sort controller308,
Map controller545, workspace1133, navigation1002 PASS. Niezależny review
bez pozostałych blockerów. To fixtures; nowy czas i NVDA nadal do próby.
Istniejące kontrakty Ghidry/geografii/GROUPS zachowane, bez nowego native ABI.

DLL/PDB `build/EU5AccessCore.flat-filter-rules-58606174DF2C.dll/.pdb`,
[pełne hashe i pochodzenie](build/reports/flat-filter-rules-artifact-58606174DF2C-20261018.md).
Po odpowiedzi „Zamykam” świeży aktualizator potwierdził brak EU5, zgodny
EXE C0DB888D… i cztery pliki manifestu; zainstalował Core58606174DF2C.
Kopia do D0C4: `build/inprocess-backups/20261018-025836-449/`.
Pierwsza kontrola odmówiła na aktywnej grze przed zmianą plików; roboczy
Get-Process=0 nie stanowił wystarczającego dowodu.

Start33 po nowej jednorazowej zgodzie terminalowej bez prefix_rule:
żądanie2026-10-18T01:06:13.8844267Z, PID39928 od01:06:15.8204574Z,
creation134367591758204574. Załadowany Core5860 i zgodne EXE/manifest4
potwierdzone po starcie. Raport `build/reports/flat-filter-rules-start-20261018-33.json`.
Launcher33 i marker wykorzystane; bez inputu, helpera i kampanii.

Wspólna DLL zawiera też wcześniejsze poprawki rodzica tooltipu/outerBUSY,
warianty/Ironman/reset i minimalne otwarcie/powrót zestawów. Niegotowe:
edycja/wybór/zapis/usuwanie presetów, modal włączenia Observera z DLC oraz
odłożone wizualne kontrolki/wyszukiwarka. Bez Graj i kampanii.

## Poprzedni etap: filtry geograficzne przed wspólną wymianą

Użytkownik18 października odroczył wymianę843B: zlecił filtry o zakresie
podgrup dawnego drzewa. Przygotowanie w toku. Zakres to lokalny widok ALL /
kontynent / podkontynent / Nieustalone, z zachowaniem natywnej kolejności;
bez zmiany kraju przez filtr i bez geografii przy zwykłym otwarciu ALL.
Nie potwierdził zamknięcia gry. Nie instalować starego843B jako nowej całości.

18 października: wspólna DLL843B2D020131 zarchiwizowana z PDB jako
`build/EU5AccessCore.flat-sort-rules-843B2D020131.dll/.pdb`.
Nie zainstalowano jej ani nie uruchomiono ponownie EU5. Ostatni runtime:
PID38748/creation134367496735580201, EXE/manifest4 i załadowany D0C4 zgodne
przed/po sondach; użytkownik wrócił z Zasad, RPM potwierdził listę1714 krajów.

[Płaska lista](docs/plaska-lista-krajow-20261018.md) jest domyślną prezentacją
rzeczywistego źródła, z nazwami partiami16 i natywnym sortowaniem. Spacja na
przycisku Lista krajów przełącza alternatywne drzewo; Enter otwiera widok.
Lewa/Prawa w płaskiej liście otwiera pięć kluczy sortowania, pojedynczy Enter
sortuje, Escape wraca. Świeży ACK, invalidacja cache od post i zachowanie
pozycji przez pełny ref. V4 final2 potwierdziło sześć definicji i pięć bindów;
Ghidra oraz ograniczone metadane PE/Capstone opisane w raportach.

Wspólny artefakt zawiera poprawki [rodzica CHILD](docs/tooltipy-kontrola-rodzica-podczas-dziecka-20261018.md),
[pierwszego odczytu BUSY](docs/zasady-gry-pierwszy-klawisz-busy-20261018.md),
[warianty/Ironman/reset i kontrolki lobby](docs/zasady-aktywne-ustawienia-kontrakty-20261018.md)
oraz [minimalne otwarcie i powrót zestawów](docs/zasady-presety-kontrakty-20261018.md).
Rules mają pierwszeństwo flagi rodziny nad numerami innych akcji. V6 metadanych
edytora: final2, maximum240, validatorNULL, odrębne changed/edited; bez tekstów
prywatnych i bez proof aktywnego modala. MRW używa pełnych flag i rozpoznaje
zamknięcie obu okien po pauzie; anulowanie nie ogłasza spóźnionego sukcesu.

Core Werror PASS. Końcowo: Sort229/48/76, flat UI197, workspace1133,
controller539/content246/input2837/navigation1002, routing108, panel UI336 PASS.
Wcześniej w tym etapie: flat376/scope43, MLE183/45/106, MRP135/92/265,
MRW binding65/actor118/source285/controller217, legacy Rules1127/variants130 PASS.
To fixtures i kompilacja, bez natywnych działań EU5 ani odsłuchu NVDA.
Timing samego źródła51–60 ms vs13–15 ms w analogii RDS, bez nazw i porównania
z całym drzewem; nie jest obietnicą czasu obsługi użytkownika.

Ograniczenia: wybór/edycja/zapis/usuwanie presetów oraz modal włączenia
Observera z DLC nieprzygotowane. Wyszukiwarka i dalsze wizualne kontrolki
odłożone zgodnie z wyborem płaskiej listy. Dziecko tooltipu, aktywacje i NVDA
nowego artefaktu nadal do próby. Nie testować Graj ani nie rozpoczynać kampanii.

Jeden następny krok: wdrożyć i sprawdzić lazy filtry wraz z zachowaniem
kryterium po sortowaniu, następnie przygotować nowy wspólny artefakt.

## Poprzedni etap: utrzymanie rodzica tooltipu; diagnoza odczytu Zasad

Próba18 października na D0C4/PID38748: rodzic otwarty, CHILD wysłany,
potem „Podpowiedź zamknięta: źródło się zmieniło”.
[Diagnoza i poprawka](docs/tooltipy-kontrola-rodzica-podczas-dziecka-20261018.md):
worker robił pełny boolowski snapshot także podczas własnego Build HWND.
Odczyt po odmowie: dokładnie własny append292→293, reszta MapDocument
identyczna; cache/Extra zgodne, compat1/dependency_checked1/reason0;
ledger po Build przed after_proved,205/205 węzłów ukrytych.
To potwierdza lukę współbieżności w kodzie, nie dokładny moment tej odmowy.

Gotowy710FCD07FB2B: immutable request/header, dokładny matcher pod lockiem,
worker MAP/CHILD dostaje tylko BUSY do końca własności/drain; token i szybkie
guards pozostają, HWND/publication nadal pełny proof. Core Werror,
transport558/558 i navigation1002/1002 PASS. DLL/PDB zarchiwizowane,
jeszcze niezainstalowane. Body dziecka/Escape i głębsze naturalne warstwy
nadal niepotwierdzone. D0C4 pozostaje w grze, bez kampanii.

Użytkownik w tej samej sesji potwierdził odczyt reguł „Dodatkowych” (page2,
rzeczywista polska nazwa; wcześniejsze „Historyczne” w instrukcji błędne),
opisów Czarnej Śmierci i Ustawień panelu. Często kilka strzałek/Tab/Enter
na jeden ruch; pierwszy Enter wejścia odmówił, komunikat niepewny.
Enter panelu powtarza nazwę/stan; opisy Ironmana nie są podłączone.
Zasady pozostawione otwarte. Nie uznajemy stabilności nawigacji za gotową.

Jeden następny krok: odczytowy pomiar bieżących czytników Zasad i usunięcie
przyczyny gubienia czystych odczytów przed wspólną wymianą DLL.

## Poprzedni etap: wznowiona próba tooltipu na D0C4

18 października użytkownik wznowił przerwany test. Świeża kontrola
potwierdziła zamkniętą grę, zgodny EXE/manifest4 i CoreD0C4599087F3.
CaptureSvc nie działał; wolny RAM14435644 KiB (około13,8 GiB),
free virtual31079612 KiB (około29,6 GiB); GG/Engine/Sonar nadal działają.
To nowy odczyt, nie potwierdzenie trwałego przełącznika Moments w GUI.
Raport: build/reports/tooltip-rules-preflight-20261018.txt.

Start32 po nowej jednorazowej zgodzie terminalowej bez prefix_rule:
żądanie2026-10-17T22:27:51.6219672Z (18 października00:27 czasu polskiego),
PID38748/creation134367496735580201 od22:27:53.5580201Z.
Załadowany D0C4 i zgodne EXE/manifest potwierdzone; przed próbą brak logu
tooltipów. Launcher32 i marker wykorzystane. Nie zmieniano DLL,
konfiguracji ani kodu funkcji; nie ponawiano testów technicznych.

Jeden następny krok: użytkownik wybiera Religię podstawową w Podsumowaniu,
lewy Alt+T → Tab do odnośników → Enter na „Prawosławie” raz. Otwarte dziecko
pozostawić do osobnego sprawdzenia Escape; przy odmowie nie ponawiać.
Potem odczyt Historycznych i Ustawień panelu Zasad. Bez kampanii.

## Poprzedni etap: uporządkowane kontrakty i sposób prowadzenia badań

18 października uporządkowano dokumentację na podstawie istniejącego kodu,
indeksu i celowanych raportów. [Mapa wspólnych kontraktów](docs/kontrakty-wspolne.md)
łączy 12 fundamentów z zależnościami, odbiorcami i granicami dowodów.
[Metoda](docs/metoda-kontraktow.md) opisuje badanie jednej funkcji,
pola kontraktu, reprezentatywne uogólnianie i ocenę wpływu zmian.
Krótka reguła w AGENTS; odsyłacze w katalogu/API, osobna sekcja Zasad gry
i wspólnego zakresu odczytu w API. Nie podniesiono zakresu runtime/NVDA.

Sprawdzenia: przegląd treści i zależności;521 lokalnych odnośników w sześciu
zmienionych dokumentach, bez brakujących celów lub kotwic.
Bez testów, dekompilacji, pomiaru procesu, zmiany kodu/DLL lub instalacji;
brak nowej funkcji do próby. Stan użytkowy poniżej pochodzi z15 października,
nie jest nowym sprawdzeniem Moments, pamięci ani EU5.

Jeden następny krok: przy wznowieniu pracy funkcjonalnej wrócić do poniższego
warunku Moments/braku CaptureSvc przed próbą EU5; użyć mapy kontraktów dla
wybranej funkcji. Ten etap dokumentacji nie uruchamia tej próby.

## Poprzedni etap użytkowy: dwie awarie ładowania — potwierdzone wyczerpanie pamięci

Użytkownik zgłosił dwie awarie podczas ładowania wyboru państwa na D0C4,
przed próbą tooltipu. [Diagnoza15 października](docs/awarie-wyboru-kraju-pamiec-20261015.md):
Windows2004 przy obu awariach, commit niemal cały limit127 GiB;
wolne około14/243 MiB. SteelSeriesCaptureSvc.exe zajmował86–87 GiB,
EU5 około8,6–9,7 GiB. Po awariach zeroEU5, SteelSeries nadal około87 GiB.
Znany EXE/manifest4/D0C4 potwierdzone świeżo; RSDS D0C4 zgodny w obu dumpach.
Brak ExceptionStream, nie przypisujemy kodu wyjątku ani przyczyny z nazw
najbliższych eksportów. Nowa Ghidra odmówiła braku markera istniejącego
projektu TEMP; bez nowej dekompilacji. Silne wskazanie przyczyny zasobowej,
bez dowodu pełnej bezbłędności DLL. Nie wycofano ani nie przebudowano DLL,
nie kończono procesów/nie zmieniano ustawień/nie ponawiano startu lub testów.

Użytkownik zakończył proces Moments; całe GG musi pozostać do obsługi
słuchawek. Świeży CurrentOnly potwierdził brak CaptureSvc i zeroEU5,
Engine/Sonar/GG nadal działają; wolny RAM około17,2 GiB, free virtual35 GiB.
Mały SteelSeriesMoments nadal obecny; trwałego wyłączenia nie potwierdzono.
Oficjalna instrukcja SteelSeries wskazuje osobne „Turn off Moments” w menu
modułu; wyłącza przechwytywanie i przegląd dawnych klipów. Bez zmiany ustawień
przez asystenta; brak nowej funkcji EU5 lub ponowienia jej testów.

Jeden następny krok: wyłączenie samego Moments w GG, potem potwierdzenie
braku CaptureSvc przed wznowieniem próby EU5. Start31 wykorzystany.

## Poprzedni etap: D0C4 zainstalowany — próba tooltipu i pełniejszego odczytu Zasad

Użytkownik odroczył wymianę85E7 i zlecił oba zakresy: pozostałe zakładki
oraz Ironman/zestawy i inne pozycje panelu. [Gotowy odczyt](docs/zasady-gry-wszystkie-zakladki-i-panel-20261015.md):
wspólny parser publicznych opisów odblokował14/14 Historycznych;
osobny obszar odczytuje Ironman/osiągnięcia, wybrany zestaw/listę zestawów
i podpisy resetu/zapisu/usunięcia. Cztery obszary Tab; dodatkowe pozycje
odczytowe. Osobny tryb klawiatury Zasad dopuszcza też Spację opisu.

Pomiar przed instalacją15 października: F9F9/PID32092/creation134364926635368500,
zgodne EXE/moduł/manifest. Odczytowa sonda potwierdziła page2/count14,
wszystkie bindy oraz panel6/presets0/selected-1, końcowy state2/tożsamość;
scope z dwiema finalnymi kontrolami. Bez nativecalls i nazw zestawów w logach.
Niepuste zestawy w fixtures; MP wspólny prefab, bez osobnego pomiaru strony.
Nie potwierdzono nowej obsługi w NVDA ani dodatkowych tooltipów Zasad.

D0C4599087F3 zawiera też [przodków tooltipu i oczekujący odczyt](docs/tooltipy-przodkowie-i-odczyt-zasad-20261015.md):
zewnętrzna ścieżka512, prywatne poddrzewo256; pierwotny czysty zamiar300 ms,
bez wznawiania native akcji. Na F9F9 dziecko odmówiło WAIT_INITIAL_HIDDEN,
source_failure0; layer293 przekraczał256. Nowa kotwica przechodzi odczytowo,
205/205 węzłów ukrytych; body dziecka i Escape nadal do próby.

Core Werror; panel/parser39/controller883/actor88/navigation822 PASS.
Wcześniejsze engine519/natural_frame91 pozostają wynikami tej samej
niezmienionej poprawki. DLL/PDB zarchiwizowane, hashe w raporcie.
Po przypadkowej odmowie użytkownik zezwolił na ponowienie kontroli.
15 października kontrola i instalator potwierdziły zamkniętą grę,
zgodny EXE i wszystkie cztery pliki manifestu. Zainstalowano D0C4599087F3;
zweryfikowana kopia do F9F9: build/inprocess-backups/20261015-024429-925/.
Start31 wykorzystany po nowej jednorazowej zgodzie terminalowej bez
prefix_rule: żądanie2026-10-15T19:50:14.3369289Z,
PID34280/creation134365674163241299 od19:50:16.3241299Z.
Świeży odczyt potwierdził załadowany D0C4 i zgodne EXE/manifest;
przed próbą brak logu tooltipów. Bez kampanii, zmiany reguł lub
operacji zestawów. Niższe sekcje historyczne.

Jeden następny krok: użytkownik próbuje Religii podstawowej — Alt+T,
Tab do odnośników, Enter na „Prawosławie” raz. Przy odmowie nie ponawiać;
otwarte dziecko pozostawić do sprawdzenia powrotu. Następnie Zasady gry.

## Poprzedni etap: instalacja F9F9 i próba dziecka — historyczne

Użytkownik na E64C potwierdził pierwszy widok Religii podstawowej:
tekst „Prawosławie” i odnośnik o tej samej nazwie. Otwarcie dziecka
zamknęło panel; dalsze próby odmówiły formatu/źródła.
[Przyczyna i poprawka](docs/tooltipy-dziecko-wlasna-warstwa-20261014.md):
canonical builder dopisał własny ukryty prefab do layer; ścisła kopia
grafu odmówiła na stage131 i zachowała kwarantannę. Nie był to timeout.
RPM11988/creation134364765794897386: zgodny EXE/moduł/manifest E64C,
jedyna różnica MapDocument292→293, dokładna własność cache oraz Extra zgodne.
Ghidra1F4AAA0 complete=true + instrukcje i odczytowa próba nowego proof PASS.

Poprawka20CB zachowuje pełne źródło przy dopisaniu własnego prefaba.
Core Werror/map_layer72/engine501/navigation816 PASS; body dziecka i
Escape nadal niepotwierdzone. Włączona do wspólnej F9F9 poniżej.

Użytkownik odroczył wymianę na test Zasad E64C: opcje/opis działają,
ale Enter i strzałki zakłócane kontrolami. [Poprawka stabilności](docs/zasady-gry-stabilnosc-odczytu-20261015.md):
scope czystych kontroli, nieodnawiany lease300 ms przy BUSY, świeża
walidacja klawisza i cicha odmowa zajętej strzałki. Runtime11988:
root8693→3065 µs, identyczne bajty; odmowa itemu na update8 potwierdzona.
Core Werror/read_scope64/controller595/actor88/navigation816 PASS.
Wygoda nowej DLL nadal wymaga próby NVDA.

Po „Zamykam” świeża kontrola potwierdziła zamkniętą grę, EXE i manifest4.
F9F94BF6B7FF zainstalowany; kopia do E64C:
build/inprocess-backups/20261014-221307-145/. Start30 wykorzystany po nowej
jednorazowej zgodzie bez prefix_rule, żądanie23:04:21.9465749UTC14 października;
PID32092/creation134364926635368500 od23:04:23.5368500UTC.
Świeży odczyt potwierdził załadowany F9F9, zgodne EXE/manifest i brak logu
tooltipów przed próbą. Nie rozpoczęto kampanii.

Jeden następny krok: próba użytkownika Religii podstawowej — Alt+T,
Tab do odnośnika „Prawosławie”, Enter raz. Jeśli dziecko otworzy się,
pozostawić panel otwarty; przy odmowie nie ponawiać. Powrót Escape potem
osobno, następnie stabilność Zasad Enter/opis/Góra/Dół bez zmiany wartości.

## Wynik przygotowania przed instalacją


Przed wymianą DLL użytkownik zlecił skrócenie odczytu zakładek kraju.
[Szybszy czytnik](docs/zakladki-kraju-szybszy-odczyt-20261014.md) zachowuje
warunki odczytu i sprawdza każdą zależność dwukrotnie w żywej pamięci.
W jednej porównawczej sondzie rzeczywistego Podsumowania: dokument321→37 ms,
pozycja150→9 ms, podpis134→8 ms; wyniki identyczne bajt po bajcie.
Duże dokumenty ponad limitem optymalizacji korzystają z poprzedniego pełnego
czytnika od nowa; zmiana źródła odmawia. Scope109/parser324/dependency366/
nawigacja816 PASS, Core Werror. Odczuwalna szybkość/NVDA jeszcze nieocenione.

Użytkownik odroczył zamknięcie także na rzecz przygotowania liczników.
[Wspólny czytnik Podsumowania](docs/podsumowanie-szybsze-przygotowanie-licznikow-20261014.md):
katalog341→17 ms, pełna kontrola wpisu167→8 ms;16/16 current w132 ms.
Katalogi identyczne bajt po bajcie; scope kończy się przed każdym getterem.
ABI/HWND/locale/transport/limit4 i25 ms bez zmian. Czytnik175/actor227/
workspace1106/navigation816 PASS, Core Werror. Czas całej sekwencji podpisów
oraz NVDA wymagają próby; sondy nie wywoływały gry.
Przed instalacją wspólny CoreE64C84E9BEF9 był gotowy; hashe DLL/PDB w raporcie liczników.
Zawiera również gotowe [poprawkiA9DC](docs/tooltipy-tekst-elementu-i-zasady-busy-20261014.md):
rozpoznanie braku własnego popupa TEXT z rzeczywistymi odnośnikami oraz
zachowanie kontekstu reguł przy busy/update-frame, bez starego odczytu/akcji.
Root32/engine501/view217/rules-controller543/actor88 PASS z poprzedniego etapu.

Użytkownik na7FC2: Religia podstawowa odmówiła formatu; log COMPLETE/stage41,
453 ms, source_failure0, bez timeoutu. Ghidra4 cele complete=true + instrukcje
potwierdziły przyczynę; odczyt dokładnego źródła ponownie daje parserOK/1link.
Zasady: powtarzanie mowy ustało, opis trudności odczytany, potem lista utraciła
odczyt. Obie poprawki wymagają nowej próby NVDA.

Przy pomiarze14 października przed01:29UTC nadal działał Core7FC2,
PID28752/creation134364111150009629, zgodny EXE/pliki Core/manifestActive4.
Użytkownik potwierdził powrót z Zasad do wybranego kraju; Podsumowanie otwarte.
Nie potwierdził zamknięcia gry. Bez zmiany wartości i rozpoczęcia kampanii.
Historyczny stan przed instalacją: start28 wykorzystany,29 przygotowany dlaE64C.

Jeden następny krok: zwykłe zamknięcie EU5 przez użytkownika, świeża kontrola
EXE/manifestu/czterech plików, kopia i instalacja wspólnegoE64C. Nowy start
wyłącznie po nowej jednorazowej zgodzie. Potem Alt+T: oczekiwany widok
„Podpowiedzi w tekście elementu”, Tab do odnośnika, Enter; następnie reguły
oraz ocena przechodzenia między zakładkami kraju. Nie ponawiać udanej Grafiki.

## Poprzedni etap: reguły i poprawki tooltipów zainstalowane7FC2

Użytkownik potwierdził naF853 otwarcie Zasad gry, powrót Escape i nawigację;
zgłosił stale powtarzaną nazwę panelu. Zlecił dodatkowo obsługę reguł.
Przygotowano [odczyt i zmianę](docs/zasady-gry-odczyt-i-zmiana-20261014.md):
trzy zakładki, nazwy/wartości/opisy, trzy obszary Tab, jedna zmiana
Prev/Next po dwóch Enterach, świeży ACK i bezpieczny powrót po zmianie.
Poprawka mowy nie ponawia wypowiedzi po chwilowym unknown lub odmowie NVDA.

14 października00:20UTC: read-only rules-tree29588/creation134364047864544645,
window WINDOW, state2/supply/Vars/root poprawne przed i po,37455 RPM/
382159B/125ms; aktywna strona0 ma10 reguł, oba bindery10/10 i trzy zakładki
poprawne. native_calls0/private_payloads0, preset editor pominięty.
Ghidra zgodnego EXE w istniejącym TEMP oraz instrukcje potwierdzają
GuiGameRule/member16, choices, Prev/Next/Apply i rzeczywisty UI-variable.

Core Werror PASS; edit controller464/0, edit actor88/0, open/close actor111/0,
speech controller340/0, navigation816/transport2014/overview mailbox227 PASS.
Wspólny Core7FC2C6F1D13E **ZAINSTALOWANY** po zamknięciu gry i świeżej
kontroli EXE/manifestu/czterech plików14 października około00:24UTC.
Kopia doF853: `build/inprocess-backups/20261014-022428-930/`.
Pełne hashe DLL/PDB w raporcie liczników. Zawiera koszt tooltipów66B6, mowę i reguły.
Start28 po nowej jednorazowej zgodzie14 października00:25:13UTC;
PID28752/creation134364111150009629, proces od00:25:15UTC. Świeży odczyt
modułu/pliku potwierdził załadowany7FC2, EXE i manifest; brak logu
tooltipów przed próbą. Launcher28 i marker wykorzystane, nie używać ponownie.
Nowa obsługa/NVDA i usunięcie
timeoutu niepotwierdzone. Zmiana poza viewportem odmawia; przewijanie,
Ironman/reset/presety i Alt+T w samych Zasadach jeszcze nieprzygotowane.

**Jeden następny krok:** oczekiwanie na odpowiedź użytkownika do próby
Podsumowanie → Religia podstawowa → lewy Alt+T raz. Jeśli jest treść,
ma pozostawić panel otwarty. Potem odczyt/nawigacja Zasad. Bez kampanii
i ponawiania Grafiki. Adresy/PID są datowane, nie zastępują świeżej kontroli.

### Gotowa poprawka kosztu tooltipów (jeszcze niezainstalowana)

Użytkownik zgłosił timeout na CoreF853. Świeży odczyt potwierdził załadowany
F853/EXE C0DB i sesję29588/creation134364047864544645; brak logu aktora.
[Pomiar i poprawka](build/reports/tooltip-map-source-contract-20261014.md)
potwierdzają koszt wspólnej ścieżki przed odczytem. Reprezentatywna pozycja
bieżącego panelu: source_snapshot406ms/588252 RPM; po zmianie16ms/4515,
kopia62ms. Dokładny fokus „Religia podstawowa” nie był pinem sondy.

Scope zachowuje wszystkie zależności odczytu i dwa świeże finalne przebiegi;
zmiana danych/czytelności, limit lub reentrancy odmawiają. Izolacja TLS,
__finally i zerowanie; scope nie obejmuje nativecall ani kolejnej klatki.
Deadlines bez zwiększenia. Własny nowy log liczbowy obejmuje także odmowy
przed aktorem, bez tekstów. Core Werror, scope366/navigation816 PASS.

Gotowy Core66B6DD38E2E4 **NIEZAINSTALOWANY**; pełny hash/PDB w raporcie.
W sesji nadal F853, kopia doFEC5 i wykorzystany start27 opisane niżej.
Nie potwierdzono naprawy timeoutu w NVDA ani zagnieżdżeń.
Nie ponawiać udanej Grafiki. Nie uruchamiano kampanii ani akcji Zasad.

Core66B6 jest archiwum samej poprawki kosztu; nowsza poprawka mowy i
przygotowywana obsługa zasad nie są w tym archiwum. Docelowo jeden wspólny
build/wymiana po zakończeniu przygotowania, żeby ograniczyć restarty.

## Poprzedni etap: wejście do Zasad gry przygotowane; instalacjaF853

Na zlecenie użytkownika przed wymianą DLL dodano minimalne osobne wejście
do [Zasad gry](docs/zasady-gry-punkt-wejscia-20261014.md) z wyboru państwa.
Przyciski: Graj, Lista krajów, Zasady gry, Wstecz. End → Góra → Enter
otwiera Zasady; Enter lub Escape w panelu wraca. Wynik wymaga świeżego
okna/Vars, rzeczywistej gotowości przycisku i niezmienionego kraju.
Powrót ustawia fokus na Zasady; lista krajów nie jest otwierana w tle.
Odczyt/edycja reguł i presetów jeszcze nieprzygotowane; nie uruchamiano kampanii.
Otwarcie, powrót i NVDA zasad pozostają NIEPOTWIERDZONE runtime.

Celowana Ghidra zgodnego EXE w istniejącym TEMP potwierdziła Open/Hide,
canonical app+558/controller+28 i supplied primary/type83529A8. Binder
porównuje pełne eventy i literały tab/GameRules, nie wywołuje samego Show.
Kontroler zachowuje pending do drain, rozdziela dispatch od ACK, nie
ponawia po timeout/fokusie/pauzie. Nieznany stan zwalnia klawiaturę.

Core Werror PASS; fixtures: wiązania zasad310, widok207, kontroler158,
aktor110, obszary1106, map controller539, bazowe wiązania271,
nawigacja816, transport2010 PASS. Wyniki i granice dowodu w raporcie powyżej.
Gotowy Core `F853068C385D` zawiera wcześniejszą poprawkę tooltipów lobby971A
i źródeł przypisańB626. Ich nowe próby NVDA nadal przed nami; udana Grafika
na FEC5 pozostaje datowanym potwierdzeniem, zagnieżdżenia niepotwierdzone.

14 października świeża kontrola: EU5 zamknięta, EXE C0DB…3683EF zgodny,
manifest i cztery własne pliki zgodne. CoreF853 ZAINSTALOWANY z kopią doFEC5
`build/inprocess-backups/20261014-003839-451/`. Pełny hash nowego Core:
`F853068C385DAD019ACD6507F6EB7D58D4C31E9E2CB18F365B150DCF6637593D`.
Start27 po nowej jednorazowej zgodzie:13 października22:39:44UTC
(14 października00:39 lokalnie), PID29588/creation134364047864544645;
proces od22:39:46UTC. Odczyt modułu i pliku potwierdził załadowany F853,
zgodny EXE i manifest. Brak logu tooltipów przed pierwszą próbą.
Launcher `tools/Start-EU5TooltipsRulesTrial-20261014-27.ps1` i jego marker
wykorzystane. Nie używać ponownie ani przedstawiać PID jako wiecznego pinu.

**Jeden następny krok:** oczekujemy odpowiedzi użytkownika na jedną próbę
Podsumowanie → Religia podstawowa → lewy Alt+T; jeśli jest treść, ma pozostawić
panel otwarty. Najpierw tooltipy dostępnych ekranów, potem Zasady gry i powrót.
Nie uruchomiono tej nowej akcji za użytkownika. Bez kampanii, zgody pojedynczo, bez ponawiania
niezmienionych odmów lub udanej Grafiki.

## Poprzedni etap: Grafika działa; poprawka tooltipów wyboru państwa gotowa

9 października użytkownik potwierdził działanie tooltipów Grafiki na
CoreFEC5. [Log13084](build/reports/tooltip-runtime-requests-13084-134359715454095611.txt)
potwierdza dwa otwarcia COMPLETE/OK, presentation0 i zamknięcia CLOSED,
bez BUSY/timeout. Oba dokumenty links0: rzeczywiste zagnieżdżenie nadal
niepotwierdzone. Nie powtarzać udanej próby Grafiki.

[Poprawka źródła ST_INPUT_SLOT](build/reports/tooltip-input-source-contract-20261009.md)
usuwa odmowę przed aktorem na „Zamknij, przypisanie1”. Porównuje rzeczywisty
wiersz i znormalizowane przypisanie, zachowuje model/surface/fokus; remap,
capture i profil pozostają wyłączone. Core Werror i settings_source645/0 PASS.
[Sonda13084](build/reports/tooltip-input-source-13084-134359715454095611.txt)
potwierdziła capture/current obu slotów,251 zakresów/3711B,15/16ms, stable1.
Własne text/definition/cache źródeł są puste; oczekiwany komunikat to
„Ten element nie ma podpowiedzi”. Runtime nowego aktora/NVDA jeszcze do próby.

Gotowy Core `971A2C41FAE4` jeszcze NIEZAINSTALOWANY, zawiera poprawkę lobby
oraz wcześniejszą poprawkę źródeł przypisań z `B62696B85113`. W grze nadal
Core `FEC54F7C49BC`, zainstalowany po świeżej kontroli braku EU5, zgodnego
EXE i manifestu4. Kopia do0FE2: `build/inprocess-backups/20261009-001601-557/`.
Start26 po nowej jednorazowej zgodzie:8 października22:19:03UTC,
PID13084/creation134359715454095611, proces od22:19:05UTC. Świeży odczyt
modułu/EXE/manifestu potwierdził CoreFEC5. Launcher/marker26 wykorzystane.
Piny sesji są datowanym pomiarem, nie gwarancją kolejnego stanu procesu.

[Kontrakt lobby](build/reports/tooltip_engine_lobby-thread-contract-20261009.md):
FEC5 odmawiał przed aktorem, bo map source wymaga idler62DBCF0, a Tto62BD958.
Zakończono celowaną Ghidrę naturalnych tasków GUI; świeży odczyt13084
potwierdza lobby phase1/app4B8=4, primary HWND i zgodny TLS GUI,2 próbki62/430B.
Nowy osobny Tlto jest używany przez aktora i odczyt własnego panelu.
Trasa przypięta do końca cleanup; FrontEnd bez rozszerzenia. Core Werror,
lobby_thread_owner100/100 i navigation816/816 PASS. Odsłuch lobby i rzeczywiste
zagnieżdżenie nadal niepotwierdzone; koszt pełnego source proof MAP niezmierzony.
Użytkownik zgłosił timeout „Religii podstawowej” na FEC5. Świeży log13084
ma nadal tylko6 wcześniejszych wpisów FrontEnd, brak nowego wyniku lobby;
nie przypisywać timeoutu konkretnej fazie ani uznawać971A za potwierdzoną naprawę.

**Jeden następny krok:** użytkownik wybrał próbę wyboru państwa przed
Sterowaniem. Na pytanie o zamknięcie zapytał o niepewne miejsca obsługi;
odpowiedziano: Grafika potwierdzona, lobby/Sterowanie/dzieci nie, inne widoki
nie mają jeszcze źródeł Alt+T. Oczekujemy zwykłego zamknięcia EU5, potem świeża kontrola,
kopia i instalacja971A. Próba: Podsumowanie → Religia podstawowa → lewy Alt+T;
po treści Dół/Tab, rzeczywiste dziecko Enter i Escape. Bez kampanii.
DATA/UIAction/nieznane modele/wiele sekcji odmawiają.
Bez kampanii; zgody pojedynczo. Nie ponawiać niezmienionej odmowy.
Kolejny start27 wyłącznie po nowej jednorazowej zgodzie terminalowej.

## Poprzedni etap: Core27DF wskazał hidden381 i TEXT330; panel odmawiał

8 października odebrano próbę użytkownika: Alt+T w Ustawieniach nadal
daje odmowę. [Siedem żądań w dwóch źródłach](build/reports/tooltip-runtime-requests-53916-134359532571822597.txt)
ma wynik COMPLETE/UNCONFIRMED. Pierwsze żądanie każdego źródła zatrzymuje
się na stage280 przed fabryką (expression_calls=0); pięć późniejszych na
stage275, bramce geometrii TEXT (expression_calls=5). Wszystkie mają
environment_reason=0/source_failure=0, bez timeoutu i bez dokumentu.
Panel, odczyt, Escape oraz zagnieżdżenia pozostają niepotwierdzone runtime/NVDA.

Poprzedni Core `3C1AB936625E` zawierał [własny model roota](build/reports/tooltip_engine_root-model-contract-20261008.md),
[captured callback TEXT](build/reports/tooltip_engine_captured-visibility-contract-20261008.md)
i [minimalny wyjątek filtra event4](build/reports/tooltip_engine_root-event4-contract-20261008.md).
Core Werror i [silnik313/313 PASS](build/reports/tooltip-engine-event4-selftest-20261008.txt)
potwierdzają sprawdzenia techniczne, nie otwarcie panelu. Nawigacja646
i transport223 pozostają wcześniejszymi PASS; ich źródeł nie zmieniono.
Użytkownik wcześniej potwierdził Góra/Dół/Tab w Ustawieniach Core4913;
[naprawa grafu i test646](build/reports/frontend-settings-recovery-regression-20261008.md) zachowane.

Poprzedni DLL/PDB: `build/EU5AccessCore.tooltip-event4-3C1AB936625E`.
Instalacja po zwykłym zamknięciu i świeżej kontroli zgodnego EXE oraz
manifestu czterech własnych plików. Kopia do82C8:
`build/inprocess-backups/20261008-184408-142/`.
Start21 po nowej zgodzie:8 października17:13:30UTC;
PID53916/creation134359532571822597, proces od17:14:17UTC.
Załadowany Core3C1A potwierdzono odczytem modułu. Launcher21/marker21
wykorzystane; sesja jest datowanym pomiarem, nie pinem na kolejny czat.

Celowana Ghidra i trzy wąskie sondy rozpoznały
[geometrię8/5](build/reports/tooltip_engine_geometry-contract-20261008.md).
Ścisły wyjątek ukrytego Box ma Core Werror/silnik356 PASS, ale nie obejmuje
całego tooltipu; CoreFE16 pozostał niezainstalowany. Dwa szersze odczyty
layoutu odmówiły przez zmianę stanu. Osobny [pomiar widoczności](build/reports/tooltip-visibility-53916-20261008.txt)
dał dwa zgodne snapshoty:191 węzłów,33 TEXT,65 Layout i17 listenerów,
13330 odczytów/118260 B. [Cele callbacków](build/reports/tooltip-visibility-targets-53916-20261008.txt)
także były stabilne:9334 odczyty/91416 B. To metadane po aktorze,
nie dowód skutków Show. [Natywne Show/full update/Hide](build/reports/tooltip_engine_native-open-contract-20261008.md)
pozostaje niewłączoną alternatywą; ciała Ghidry tylko TEMP.

Core `27DF068D286F` rozdziela pierwszą odmowę na model350–367 i własność/
ukrycie380/381, zachowując warunki i odczyty. [Kontrakt](build/reports/tooltip_engine_root-reasons-contract-20261008.md);
Core Werror i [silnik381/381 PASS](build/reports/tooltip-engine-root-reasons-selftest-20261008.txt).
DLL/PDB `build/EU5AccessCore.tooltip-root-reasons-27DF068D286F` zachowano.
Core27DF zainstalowano po zwykłym zamknięciu, świeżej kontroli zgodnego EXE
i manifestu czterech plików; kopia do3C1A:
`build/inprocess-backups/20261008-205637-018/`.
To diagnostyka, nie gotowa uniwersalna poprawka.
Start22 po nowej jednorazowej zgodzie:8 października19:00:49UTC;
PID49684/creation134359596515819373, proces od19:00:51UTC.
Załadowany moduł Core27DF potwierdzono; launcher22/marker22 wykorzystane.
Użytkownik potwierdził tę samą odmowę. [Trzy żądania](build/reports/tooltip-runtime-requests-49684-134359596515819373.txt)
mają COMPLETE/UNCONFIRMED: pierwsze dwóch źródeł hidden381/expr0,
trzecie TEXT330/expr35; env0/source_failure0, bez dokumentu i timeoutu.
To rozdziela pierwszą blokadę od modeli, ale nie wskazuje konkretnych
bitów w chwili odmowy. Ghidra30DCEA0 potwierdza możliwość odłożonej
propagacji effective8 po canvas31B2DF0; związek z381 pozostaje hipotezą.

**Jeden następny krok:** domknąć wspólną trasę fazowego Show → naturalna
aktualizacja GUI → Hide → odczyt, z rzeczywistym potwierdzeniem zakończenia
update. Nie powtarzać Alt+T ani instalować kolejnego wąskiego wyjątku jako
naprawy całego tooltipu. Panel pozostaje niepotwierdzony.
Zgody pojedynczo, bez kampanii.

## Poprzedni etap: tooltipy — wspólne odświeżanie zainstalowane

8 października przygotowano CoreD5321D92E0CF: fizyczne zwolnienie Alt
nie unieważnia już rozpoczętego odczytu, a silnik odświeża wszystkie cztery
rzeczywiste listy właściwości, w tym tekst8F i kontekst danych381.
Rozróżnia widget/teksturę/modyfikator306, końcowy stan potomków oraz
rozpoznane renderery i callbacki. [Nowy kontrakt i pochodzenie](build/reports/tooltip_engine_refresh-contract-20261008.md).
Root pozostaje ukryty; nie ma kampanii, myszy, OCR ani reaktywacji capture.

Core Werror oraz silnik194 PASS po końcowej bramce renderera. Polityka558,
transport223 i nawigacja620 PASS we wspólnym przebiegu przed tą wąską
poprawką; ich źródła nie zmieniły się później. Kontroler208, parser253,
bindingi30 i proofSettings575: wcześniejsze PASS. Artefakty DLL/PDB
zachowano w build jako `EU5AccessCore.tooltip-refresh-D5321D92E0CF`.
CoreD532 zainstalowano po zwykłym zamknięciu i świeżej kontroli EXE oraz
manifestu czterech plików. Wycofanie do Core3B87:
`build/inprocess-backups/20261008-042228-555/`. Start18 wykorzystany
8 października02:22:43UTC; sesja PID52560/creation134358997648767786.
Próba zatrzymała się na nawigacji Ustawień przed Alt+T; panel
i zagnieżdżenia nadal bez udanej próby runtime/NVDA.

Jawne granice: nieznany callback/renderer/filter, aktywny captured callback101,
cursor listener i nieobsługiwane właściwości odmawiają przed zapisem. Zmiana
wartości Progress wymagająca jego layoutu także odmawia (stage213).
Etapy270–275 rozdzielają bramki TEXT w metadanych bez treści. DATA/UIAction,
tag3 i wiele sekcji nadal odmawiają całego dokumentu.

**Jeden następny krok:** odebrać próbę Alt+T, odczytu i Escape na zwykłej
opcji Ustawień, porównać z metadanymi tej sesji. Po udanym odczycie sprawdzić
rzeczywisty odnośnik, bez kampanii. Zgody pojedynczo.

## Poprzedni etap: tooltipy — rozdzielono błąd Alt i brak odświeżenia tekstu

8 października połączono Alt+T, panel Treść/Podpowiedzi z treści,
stos zagnieżdżeń i powrót Escape. Celowana Ghidra w istniejącym TEMP
ustaliła ABI własnego źródła, prefabów, dynamicznego rejestru typów
oraz warunków treści. [Implementacja i zakres](docs/tooltipy-panel-i-silnik-20261008.md).
Bez kampanii, OCR i reaktywacji przypisań/capture.

Pochodny CTooltipManager potwierdzony Ghidrą i instrukcjami; root
przeszedł poprzednią odmowę typu w CoreFAEB. Próba PID46948,
creation134358935374317155/start16 nadal dała użytkownikowi zmianę
źródła. Metadane wykazały jednak transportTIMEOUT/stage70 lub71,
bez dokumentu. [Diagnoza](build/reports/tooltip-timeout-diagnosis-20261008.md)
oddziela czas całej próby od niezmierzonego wtedy czasu expression.

Przygotowano wąski świeży proof wybranego elementu Ustawień, zamiast
8–16 pełnych przejść wszystkich stron przy każdym boundary. Pełny
proof zostaje na wejściu i po cleanup. TT_TIMEOUT ma osobny komunikat;
wejście/queue500ms, rozpoczęty odczyt2000ms/max2500ms od klawisza.
Dodano wyłącznie liczbowe profile QPC. Wspólny child builder C35DC0
ma prywatny view/cache i własny ExtraTooltipInfo; nie używa1F4BB10.
DATA/UIAction/nieznane callbacki/tag3/wiele sekcji odmawiają jawnie.

Core Werror oraz kontroler208, transport210, silnik101, proofSettings575
i nawigacja603 PASS. Parser253/polityka558/bindingi30: wcześniejsze PASS.
Artefakt Core3B87092C4E77 zainstalowano po potwierdzonym zwykłym zamknięciu,
kontroli EXE i manifestu czterech plików. Wycofanie do FAEB:
`build/inprocess-backups/20261008-030209-542/`. Start17 wykorzystany;
sesja PID50648/creation134358954128366567. Zwykłe Alt+T nadal odmówiło
zmianą źródła (serial1/2: STALE, actor39–99ms). Przytrzymanie Alt dało
„Nie udało się odczytać podpowiedzi” (serial3–5: COMPLETE/UNREADABLE,
actor389–418ms, zero segmentów). Timeout nie wystąpił. Ograniczona sonda
dwóch zgodnych snapshotów: 191 węzłów, 33 TEXT z pustą treścią. Ghidra
wykazała, że3141440 aktualizuje tylko listę żądań, nie właściwości tekstu.
Poprawka zwalniania Alt jest w źródłach, jeszcze bez nowej kompilacji;
trwa ustalanie ABI wspólnego odświeżenia tekstu i warunków widoczności.
Panel, zagnieżdżenie i powrót nadal bez odbioru runtime/NVDA. Zgody pojedynczo.

**Jeden następny krok:** domknąć w Ghidrze bezpieczne wspólne odświeżenie
właściwości tooltipu, połączyć z poprawką Alt i wykonać jeden celowany
build/test przed kolejną instalacją. Bez kampanii.

## Poprzedni etap: tooltipy — getter Ustawień i uzgodniony panel

7 października rozpoczęto zlecone badanie otwarcie/pobranie–odczyt–powrót.
Ghidra12.1.4 w istniejącym TEMP i instrukcje zgodnego EXE ustaliły
GetTooltip39FC30→2B174C0→1F61110→6CAB60: pole GUI entry1532+20,
typ CUTF8String75C4928. Nie jest to actual CPdxSetting+20.
Definicja EU5 dodaje osobno nagłówek zastosowania i powody blokady.
[Kontrakt, źródła i ograniczenia](docs/tooltipy-ustawienia-getter-20261007.md).

Przygotowano ograniczony odczyt w settings_probe.c, zgodne próbki
źródła/tekstu przed i po, tylko BOOL/INT/FLOAT/ENUM; log wyłącznie metadanych.
Kompilacja sondy Werror PASS. Świeży hash EXE zgodny; brak EU5;
CheckOnly launchera14 potwierdził manifest/cztery własne pliki CoreDBED.
Zgoda terminalowa na start została odrzucona: bez startu gry, kampanii,
wymiany DLL lub zmian konfiguracji. Brak pomiaru runtime i próby NVDA.
Użytkownik uzgodnił Alt+T, jeśli wolne, oraz panel z dwiema listami:
treść i podpowiedzi z treści. Tab przełącza listy, Enter otwiera dziecko,
Escape wraca o jedną warstwę, z ostatniej do źródłowego elementu/obszaru;
pozycje obu list zachowane. [Uzgodnienie](docs/uzgodnienia-obslugi.md#tooltipy--uzgodniony-panel-i-zagnieżdżenia)
zastępuje propozycję F1. Statyczne pliki instalacji bez Alt+T;
default.profile ma Ctrl+T/mapmode_slot_5. Bieżące przypisania runtime
i dynamiczne konflikty jeszcze niesprawdzone. Hook nie obsługuje T
i blokuje zwykłą nawigację z Alt. Ta aktualizacja tylko dokumentacyjna,
bez kompilacji/testów/startu lub zmian DLL. Brak nowej funkcji do próby.

**Jeden następny krok:** po nowej zgodzie na start lub samodzielnym
uruchomieniu gry przez użytkownika zmierzyć entry+20 w otwartych
Ustawieniach bez myszy oraz sprawdzić aktywne Alt+T, następnie oprzeć
uzgodniony panel odczytu/powrotu na potwierdzonym formacie i świeżej
tożsamości opcji/odnośników.

## Poprzedni etap: przekazanie do pracy nad tooltipami

7 października użytkownik zlecił przygotowanie kolejnego czatu do
dostępności tooltipów przed rozpoczęciem kampanii. Uporządkowano
[przekazanie](docs/przekazanie-nowy-czat.md) i zapisano
[punkt startowy tooltipów](docs/tooltipy-punkt-startowy-20261007.md):
istniejący wąski kontrakt Ustawień, wyniki Ghidry/runtime, brak czytnika
treści oraz plan pierwszej funkcji otwarcie–odczyt–powrót bez myszy.
Nie ma jeszcze uzgodnionego skrótu ani działającego odczytu tooltipów.
Analiza CMM/Faster Universalis pozostaje odłożona.

To zmiana dokumentacji: bez startu gry, kodu/DLL/konfiguracji, kompilacji
i testów. Odczyt procesów nie wykazał EU5; manifest wskazuje nadal CoreDBED.
Nie jest to ponowna weryfikacja hashów wszystkich plików instalacji.

**Jeden następny krok:** w kolejnym czacie ustalić źródło/formatter lub
natywne otwarcie jednej podpowiedzi już dostępnego elementu, zaczynając
od istniejących raportów i celowanej Ghidry; bez rozpoczynania kampanii.

## Poprzedni etap: ustawienia Faster Universalis — analiza drogi do CMM

W zainstalowanym Faster Universalis1.8.2 i CMF2.4.1 znaleziono Community
Mod Menu: wejście z menu pauzy/paska akcji lub domyślnym M, osobne od
panelu Mody i DLC. Skrypty FU rejestrują 10 ustawień w dwóch zakładkach
i trzech grupach. Deklaracje CMF i opis autora przewidują także odczytowy
dostęp w lobby wyboru kraju przez kraj przechowywania CMF; wcześniejszy
wniosek o konieczności rozpoczęcia kampanii został sprostowany.
Własne otwarcie, treść i aktywacja CMM jeszcze niewdrożone/niezmierzone.
[Źródła, warunki i zakres analizy](docs/ustawienia-modow-cmm-20261007.md).

7 października ponownie sprawdzono zgodny EXE; brak procesu EU5.
Użytkownik polecił pozostać przy analizie do przygotowania innego mechanizmu
przed rozgrywką. Nie uruchomiono gry/kampanii, nie zmieniono kodu,
DLL, zestawu lub konfiguracji. Bez kompilacji/testów; CoreDBED bez zmian.

**Jeden następny krok:** po wskazanym przez użytkownika etapie wykonać
pomiar CMM w lobby bez Graj, zaczynając od rzeczywistego otwarcia i powrotu.

## Poprzedni etap: spójność obecnego zestawu — odczyt potwierdzony

Na polecenie użytkownika odczytano działającą CoreDBED/PID19360,
creation134358144316662400, z ponowną kontrolą dokładnego EXE.
Wybrany i aktywny zestaw ID14, busy/changed/saved/dirty0, CanApply0,
LoadingPhase ABSENT i gotowe menu. Dwie zgodne próbki potwierdziły
trzy mody we frontendzie i backendzie, tę samą kolejność oraz unikalne
członkostwo w katalogu. Trzy widoczne DLC mają zgodne stany backendu;
backend przechowuje cztery klucze, w tym jeden dodatkowy włączony.
Tożsamości dodatkowego klucza nie sklasyfikowano. dap_digest(FALSE) działa.

Gra ma niepuste źródło problemów +80 oraz agregat +90. Klasyfikacja
stałych fraz PL/EN nie ustaliła przyczyny; nie oznacza to braku problemów.
Potwierdzono spójność bieżących modeli, nie kompatybilność wszystkich
modów, faktyczne zastosowanie każdego zasobu lub dawny pin PID50060.
Tamten pin utracono, więc wcześniejsza odmowa Apply nadal nierozstrzygnięta.
[Raport, źródła i ograniczenia](docs/mody-dlc-biezaca-zgodnosc-20261007.md).

Nowa ograniczona sonda odczytowa, Werror i pomiar finalny bez akcji gry,
prywatnych wartości w raporcie, zmiany konfiguracji lub wymiany DLL.
Ghidra w istniejącym TEMP oraz instrukcje2B7D220 potwierdziły źródła
agregatu ostrzeżeń. Zainstalowana nadal CoreDBED, kopia97A9 opisana niżej.
Brak nowej funkcji do sprawdzania przez użytkownika.

**Jeden następny krok:** ustalić format niepustego źródła problemów +80
bez ponawiania Zastosuj; obecna zgodność danych nie wyjaśnia jego treści.

## Poprzedni etap: Ustawienia — nawigacja CoreDBED potwierdzona

W sesji97A9/PID50060 użytkownik potwierdził menu przejściowe oraz
późniejsze otwieranie Twórców, Osiągnięć i Nowej gry. Końcowa zapowiedź
brzmiała „Nie potwierdzono zgodności zastosowanego zestawu”. Ustawienia
odmawiały nawigacji; odczyt produkcyjny potwierdził jednak ich siedem
zakładek, 41 pozycji Grafiki oraz wiązania. Blokował pojedynczy tooltip
z context+1C0/count1CC, którego źródłem był tytuł bieżącego ustawienia.
Przesunięcie myszy przywróciło nawigację według użytkownika; próba odwrotna
potwierdziła pusty stos i surface1. To nie był brak modelu po przeładowaniu.

Przygotowano ścisłe rozpoznanie własnej podpowiedzi strony. Nawigacja
pozostaje dostępna, a jawna aktywacja na HWND usuwa wyłącznie ten
zweryfikowany pojedynczy tooltip natywną drogą i ponownie sprawdza
dokument/request/fokus/zasłonięcie. Nie dereferencjonuje usuniętego
widgetu. Obce tooltipy, modalność i nieznane popupy nadal blokują.
Ghidra w istniejącym TEMP i instrukcje3136970; raporty runtime i
[kontrakt](docs/ustawienia-podpowiedz-20261007.md).
Werror, jeden przebieg: content168/binding184/quarantine6197 PASS.
CoreDBED SHA256 DBED64AD54ACCC3B2DB382C32B3DA0BFC2DC5CD28D6E04BB52E3A5B097CE5F7C,
build/EU5AccessCore.DBED-settings-owned-tooltip.dll. Użytkownik nie może
celować niewidocznym wskaźnikiem w ustawienie; nie wymagamy odtworzenia
tooltipa myszą. Wykorzystano zapisany pomiar i próbę odwrotną. Nowy aktor
usuwania podpowiedzi nadal niepróbowany w grze. SI_INPUT_ACTIONS_ENABLED=0.
Po odpowiedzi „Zamykam” potwierdzono brak procesu EU5. Instalator sprawdził
zgodny EXE i cztery własne pliki, zainstalował CoreDBED i potwierdził hash.
Kopia97A9 i manifest: build/inprocess-backups/20261007-035637-001.
Proxy, Controller i licencja bez zmian. Instalacja nie uruchomiła gry.
Nowy jednorazowy launcher13 przeszedł CheckOnly; po osobnej zgodzie
terminalowej uruchomił PID19360/creation134358144316662400,
startUTC02:40:31.6662400. Marker13 wykorzystany; nie ponawiać launchera.
Użytkownik otrzymał krótką próbę odczytu, Dźwięk Enterem i Zamknij,
bez zmian wartości lub wymagania użycia myszy. 7 października potwierdził:
„Nawigacja w ustawieniach działa poprawnie”. Odczyt własnego logu potwierdził
otwarcie Ustawień, aktywację zakładki i Zapisz/Zamknij na HWND/thread3632;
świeże menu rozpoznane o02:42:14.574UTC, około94ms po callbacku zamknięcia.
Źródło: build/reports/social-profile-activation-19360-20261007-024301.txt.
Nie odnotowano settings_owned_tooltip_dismissed; ta próba nie potwierdza
wykonania nowej metody usuwania widocznej podpowiedzi. Nie wymagamy jej
ręcznego odtworzenia i nie powtarzamy udanej próby nawigacji.
Ta aktualizacja tylko dokumentacyjna: bez kompilacji lub nowych testów.

Post-Apply draft/digest obecnie odczytywane, ale dawny prywatny pin już
usunięty; powodu rozbieżności nie ustalono. Nowe logi rozróżnią odmowę
reader od różnicy danych, bez payloadów/hashów. Kontrola zgodności
zachowana, bez ponownego Zastosuj. Zainstalowana CoreDBED;
poprzednia instalacja97A9 opisana poniżej; launcher12 wykorzystany.

**Jeden następny krok:** przy kolejnej uzgodnionej próbie Zastosuj rozróżnić
odmowę odczytu i rozbieżność danych nowymi zdarzeniami pin_read_refused /
pin_mismatch. Nie uruchamiać tej próby automatycznie.

## Poprzedni etap: Mody i DLC — menu przejściowe potwierdzone w Core97A9

7 października, PID29264: użytkownik potwierdził zapis bez ostrzeżenia dla
zestawu bez modów; po wybraniu zestawu z modami pytanie się otworzyło,
lecz A21E odrzuciła odczyt. Pomiar wykazał dwie błędne bramki:
przyciski mają nierozwiązany tag0/null/final0 i dziedziczą typed notification
z okna; rodzicem okna jest warstwa **confirmation**, nie windows_layer.
Definicja GUI niezależnie potwierdza tę warstwę. Wykorzystano wcześniejszy
kontrakt Ghidry/instrukcji3142B40 i3140190, bez ponownej pełnej analizy.

Poprawiony walidator zachowuje pełny event/wrapper, najbliższy dostarczony
model, fizyczny łańcuch i powtórzone próbki. Nie pomija shadowing/final-null,
obcych przekierowań lub dynamicznych getterów. Kontrola usunięcia ostrzeżenia
sprawdza tę samą confirmation bez dereferencji usuniętego okna.
Końcowa odczytowa sonda potwierdziła pięć podpisów, model, modalność,
powierzchnię, pin danych i bramki Anuluj/OK; calls=0, payloads=0.
Źródło: build/reports/dlc-warning-production-final-29264-20261007.txt.
Werror; ostrzeżenie110 i konto107 PASS. Po przeniesieniu diagnostyki etapu
do lokalnej zmiennej końcowy Werror/110 PASS; niezmienionego konta nie powtarzano.
Core97A9: build/EU5AccessCore.97A9-dlc-warning-inherited-context.dll,
97A9E95E9FC6292EAF5C9C019E835BC7D71CDFF3DFC4EA3596205BA204F2C99F.
Po potwierdzeniu zamknięcia PID29264 stwierdzono brak EU5. Instalator
sprawdził EXE i cztery własne pliki; zainstalowana Core97A9. Kopia A21E
i manifest: build/inprocess-backups/20261007-032551-201. Proxy, Controller
i licencja bez zmian. Instalacja nie uruchomiła EU5 lub pomocnika.
Launcher12 przeszedł CheckOnly i po nowej jednorazowej terminalowej zgodzie
uruchomił próbę7 października: PID50060/creation134358099909470186,
startUTC01:26:30.9470186. Marker12 wykorzystany, nie ponawiać launchera.
Użytkownik potwierdził odczyt ostrzeżenia, komunikat po OK i powrót do
działającego panelu. Log PID50060: OK token5 o01:29:28.247UTC na właściwym
HWND/thread37564, pełny primary result7; rozpoznany panel o01:29:28.258UTC.
Źródło: build/reports/social-profile-activation-50060-20261007-013034.txt.
Potwierdzenie dotyczy OK po Zapisz w tej sesji; Anuluj aktora97A9 i wariant
Apply ostrzeżenia jeszcze bez osobnej próby. Nie oznacza sukcesu I/O.
[Szczegóły i ograniczenia](docs/mody-dlc-ostrzezenie-20261006.md).

W tej samej sesji użytkownik potwierdził działanie menu przejściowego po
Zastosuj. Log social-profile-activation-50060-20261007-013440.txt:
jedno Zastosuj token8 o01:32:10.774UTC, full primary result7 na HWND37564.
Zaobserwowane ładowanie i wymiana korzeni; menu przejściowe o01:33:21.794UTC,
około71s po akcji. Przejściowy odczyt potwierdzony przez użytkownika.
O01:34:38.643UTC, około148s po akcji, gotowe menu zakończyło oczekiwanie,
lecz log zapisał **dlc_mods_apply_menu_content_unconfirmed**: nie potwierdzono
zgodności prywatnego pinu składu zestawu. Nie deklarować pełnego sukcesu
zastosowania tego zestawu. Przyczyna odmowy digestu/porównania nieustalona;
nie omijać tego warunku. Czas obejmuje również odnotowane przerwy fokusu.
Później użytkownik potwierdził aktywację Twórców/Osiągnięć/Nowej gry;
odmowa Ustawień i dokładna zapowiedź opisane w bieżącym etapie.
[Próba i ograniczenia](docs/mody-dlc-zastosuj-20261006.md).
Zmiany tego etapu tylko w dokumentacji; bez kompilacji, wymiany DLL
lub nowych testów technicznych.

Ówczesny krok sprawdzenia aktywacji menu wykonany; nie ponawiać Zastosuj
dla potwierdzenia już sprawdzonego menu przejściowego.

## Poprzedni etap: ostrzeżenie zestawu — CoreA21E zainstalowana

W próbie8775 użytkownik uruchomił Zapisz po odczytanym nieaktywnym
Zastosuj. Log19:28:36.774UTC i zmierzony callback wskazują zapis,
nie Zastosuj; menu przejściowe8775 nadal niepróbowane.
Zmierzono aktywne playset_warning_message: pytanie, Anuluj, OK,
typed notification i callback Save. Celowana Ghidra12.1.4 w istniejącym
TEMP oraz instrukcje zgodnego EXE odróżniają Save od wariantu Apply.
Po zwykłym Escape użytkownik potwierdził zanik ostrzeżenia i powrót
nawigacji; inverse potwierdził brak aktywnego pytania i powierzchnię panelu.
[Źródła i kontrakt](docs/mody-dlc-ostrzezenie-20261006.md).

Przygotowana A21E daje pierwszeństwo liście ostrzeżenia:
tytuł, pytanie, odczytowy podpis opcji, Anuluj, OK.
Góra/Dół/Home/End; Enter na Anuluj lub Escape używa rzeczywistego Anuluj.
OK wymaga drugiego Entera w15s, świeżego modelu/draftu/fokusu i bramek
native primary na HWND. Save i Apply mają osobną zapowiedź/skutek.
Po Anuluj wynik wymaga zaniku tego okna i świeżego tego samego panelu;
Save dodatkowo świeżego zlecenia14A, bez obietnicy sukcesu I/O.
Apply przekazuje oczekiwanie do istniejącego dap_wait/menu przejściowego.
Nie zmieniono checkboxa „Pokazuj to ostrzeżenie”; stan nie jest zgadywany.
Tooltip pomijany, widoczny tekst zachowany bez znaczników/prefiksu Tekst.

Werror/2793 PASS: ostrzeżenie88, konto107, nawigacja592, transport2006.
Po poprawce timeoutu przy zmianie korzeni końcowe Werror/680 PASS
(88+592); niezmienionych konto/transport nie powtarzano. Fixtures bez
EU5/NVDA lub konfiguracji. Nowy reader/aktor A21E wymaga próby użytkownika;
wariant Apply ostrzeżenia ma na razie wyłącznie dowód statyczny.
Build zachowany: build/EU5AccessCore.A21E-dlc-playset-warning.dll,
A21E05C2A1C26A151B5FF9D8B95F2B73E553F6C9D86C59204DB6C3C20A924C9E.

Po potwierdzeniu „Zamknięte” proces EU5 nie był obecny. Instalator ponownie
sprawdził zamknięcie, dokładny EXE i manifest czterech własnych plików.
**Zainstalowana CoreA21E**; kopia8775 i manifest:
build/inprocess-backups/20261006-221323-538. Proxy/Controller/licencja
bez zmian. Instalacja nie uruchomiła EU5 lub procesu pomocniczego.
Każdy przyszły start wymaga nowej terminalowej zgody.
Launcher11 przeszedł CheckOnly; po nowej jednorazowej terminalowej
zgodzie7 października uruchomił próbę: PID29264/creation134358090267104784,
startUTC2026-10-07T01:10:26.7104784Z. Marker11 wykorzystany;
nie ponawiać launchera. Oczekujemy na odczyt pytania w NVDA i sondę
produkcyjnego readera. Nie aktywowano automatycznie żadnego ostrzeżenia.

**Jeden następny krok:** odczyt ostrzeżenia pozostawionego po Zapisz
i jego produkcyjny pomiar w PID29264, przed świadomym wyborem przycisku.

## Poprzedni etap: menu przejściowe po Zastosuj — Core8775 zainstalowana

Użytkownik doprecyzował pytanie: wcześniejszy odczyt nowego menu podczas
wczytywania zasobów, jak przy pierwszym starcie. Przygotowano Core8775:
po świeżym, dwukrotnie sprawdzonym menu i zamkniętym panelu Mody i DLC
odczyt Góra/Dół/Home/End nie czeka już na pełny katalog zestawów.
Zapowiedź „Menu przejściowe. Oczekuję na zakończenie Zastosuj”.
Wpis rzeczywistego wczytywania tylko przy fazie ACTIVE; READY/ABSENT
nie dostają fikcyjnego wpisu ładowania. Enter w tym widoku objaśnia
oczekiwanie, bez otwierania okien/kopiowania i bez ponowienia Zastosuj.
Koniec nadal wymaga dotychczasowych bramek i zgodnego aktywnego zestawu.
Pauza/fokus/modalność zachowane; log etapów i utraty/powrotu fokusu
zawiera tylko metadane. [Szczegóły](docs/mody-dlc-zastosuj-20261006.md#menu-przejściowe-podczas-zastosuj).

Pierwszy przebieg po zmianie prezentacji2800 PASS. Po rozdzieleniu
gotowości GUI od katalogu końcowy dobrany przebieg: Werror, DLC178
i nawigacja592 PASS=770; bez EU5/NVDA. Transport2006 i korzenie32
niezmienione, ich wcześniejszych testów nie powtarzano.
Zachowany build/EU5AccessCore.8775-dlc-apply-transition-menu.dll:
8775C64B55934A8BD93C472731C2F8AB9BA1AC655960D867A521CD74815B4E36.
Po potwierdzeniu zamknięcia gry instalator sprawdził brak EU5, zgodny EXE
i manifest czterech własnych plików. Zainstalowana Core8775; kopia B540
i manifest: build/inprocess-backups/20261006-212059-172.
Proxy, Controller i licencja bez zmian. Instalacja nie uruchomiła gry;
po niej ponownie stwierdzono brak procesu EU5.
Menu przejściowe8775 nie było jeszcze próbowane z użytkownikiem.
Jednorazowy launcher10 przeszedł CheckOnly i po nowej zgodzie terminalowej
uruchomił próbę: PID24024/creation134357884398665403,
startUTC2026-10-06T19:27:19.8665403Z. Marker10 wykorzystany;
nie ponawiać tego launchera. Próba otworzyła ostrzeżenie po Zapisz;
wynik pomiaru i przygotowania obsługi jest w najwyższej sekcji.

**Jeden następny krok:** sprawdzić wcześniejszy odczyt menu podczas Zastosuj
i powrót zwykłej aktywacji po potwierdzeniu zakończenia. Kolejny start
wyłącznie po nowej jednorazowej terminalowej zgodzie.

## Poprzedni etap: Mody i DLC — Zastosuj i powrót menu potwierdzone w B540

Na nowe zlecenie przygotowano Core85B6: rzeczywisty Zastosuj na HWND,
drugi Enter w15s po zapowiedzi zapisu/pobrania modów/przeładowania zasobów.
Pin modelu, draftu i stanu jest ponownie sprawdzany na wątku gry;
zmiana pozycji/obszaru, pauzy, fokusu lub danych anuluje potwierdzenie.
Dynamiczny podpis i CanApply z rzeczywistego stanu, bez wymuszania enabled.
Oczekiwanie na wynik do180s; samo void/dispatch nie jest sukcesem.
Powrót świeżego menu i zgodny aktywny zestaw po zakończeniu fazy zasobów
potwierdzają wynik. Przy zgodnym menu, lecz niepotwierdzonym zestawie,
wraca nawigacja z jawnym ograniczeniem. Brak szerokich skanów podczas
tego oczekiwania. [Kontrakty i zakres](docs/mody-dlc-zastosuj-20261006.md).

2751 PASS (DLC162/nawigacja583/transport2006), Werror, fixtures bez EU5/NVDA.
Ghidra12.1.4 w TEMP, instrukcje dokładnego EXE i GUI. Odczyt PID48796
potwierdził dokument, CanApply, pin i pełne event_state, bez wywołania akcji.
W tej sesji issues były puste. Osobne ostrzeżenie jest wykrywane i nie jest
automatycznie potwierdzane; jego OK wymaga żywego pomiaru i nie jest dostępne.
Przy nim wejście zwolnione dla zwykłego Escape gry.

Pierwsza instalacja85B6:85B6FA77C65A10575EA01CBF2C8BFB07A3785A6181345F2F278907F514695F22,
build/EU5AccessCore.85B6-dlc-mods-apply.dll. Po odpowiedzi użytkownika
„Zamykam” proces EU5 nie był obecny; instalator ponownie sprawdził
zamknięcie, zgodny EXE i manifest czterech własnych plików.
Kopia4C42 i manifest: build/inprocess-backups/20261006-202627-558.
Proxy, Controller i licencja bez zmian.
Po nowej jednorazowej terminalowej zgodzie launcher08 uruchomił EU5:
PID41480/creation134357853249707254, startUTC2026-10-06T18:35:24.9707254Z.
Marker08 wykorzystany; nie ponawiać tego launchera.
W PID41480 tester OK przywrócił rozpoznane menu281ms później.
Zastosuj wywołano raz o18:38:06UTC na HWND/thread46248; log potwierdził
busy i zmianę korzeni frontend. Użytkownik usłyszał przeładowanie i potwierdził
wzrokowy powrót menu, ale nawigacja nie wróciła. Nie uznano próby za udaną.
Pomiar korzeni18:41:39UTC: MainMenu/phase2, dwa poprawne korzenie w slotach0/2,
slot1 z flagą0 i starym wskaźnikiem. Reader85B6 odrzucał całą tablicę.
Ghidra i instrukcje85CC40/31D0CD0/31A09C0 potwierdziły flagę obsadzenia;
nieobsadzony slot może zachować pointer i nie wolno go dereferencjonować.
Poprawiono odkrywanie i snapshot guard, zachowując ścisłe flagi/padding,
wszystkie zajęte korzenie i porównanie całej tablicy.
Kompilacja Werror i2751 PASS (DLC162/nawigacja583/transport2006),
osobny dobrany test korzeni32 PASS: razem2783, bez EU5/NVDA w fixtures.
Poprawiona sonda w tej samej sesji: roots2, menu reader2/surface1,
ModsGui closed26038/bound1, nowe modele, busy0/changed0/saved0/dirty0,
selected=active5, CanApply0, loadingABSENT i menu_ready1; exit0.
Raport dlc-apply-return-fixed-41480-20261006.txt, bez akcji/payloadów.
To potwierdza poprawiony odczyt, jeszcze nie odsłuch powrotu DLL.
Zainstalowana B540:B540BED4F2542FE13247005E3F9D666F470A3ED709B83AB7DF61FFA27B742FF5,
build/EU5AccessCore.B540-dlc-mods-apply-return.dll. Na nowe zlecenie
sprawdzono brak procesu; instalator ponownie sprawdził zamknięcie,
zgodny EXE i manifest czterech własnych plików. Kopia85B6 i manifest:
build/inprocess-backups/20261006-205619-652. Proxy/Controller/licencja bez zmian.
Jednorazowy launcher09 przeszedł CheckOnly, następnie po nowej zgodzie
terminalowej uruchomił drugą próbę: PID39896/creation134357866550877827,
startUTC2026-10-06T18:57:35.0877827Z. Marker09 wykorzystany; nie ponawiać
tego launchera. Zastosuj wywołano raz18:59:18.060UTC na HWND/thread49388;
busy zaobserwowano37ms później, korzenie wymienione440ms później.
Pierwsze nowe menu rozpoznane19:00:29.078UTC. Wąskie ponowienia nadal
miały scanned_bytes0. Jednorazowa sonda --state potwierdziła zamknięty
panel, busy0/CanApply0, selected=active5, loadingABSENT, menu_ready1;
exit0, raport dlc-apply-second-return-39896-20261006.txt, bez akcji/payloadów.
Rdzeń19:01:36.467UTC zapisał dlc_mods_apply_fresh_menu_recognized:
zgodny pin aktywnego zestawu i świeże menu,138,407s po Zastosuj.
To wynik techniczny. Użytkownik wcześniej zgłosił brak powrotu menu,
następnie po późniejszym potwierdzeniu sprawdził strzałki i odpowiedział:
„Menu jest odczytywane”. Potwierdzono powrót nawigacji w tej sesji B540.
Nie ma osobnej oceny odsłuchu końcowego komunikatu. Nie ustalono, jaka
część138s wynikała z ładowania, warunków modelu lub braku fokusu EU5.
Oczekiwanie na zasoby jest stanem przejściowym, nie odmową akcji.
Osobne ostrzeżenie i pobieranie modów pozostają poza potwierdzeniem próby.

**Jeden następny krok:** doprecyzować diagnostykę etapów oczekiwania
na Zastosuj, aby rozróżnić ładowanie, warunki wyniku i brak fokusu.
Nie powtarzać udanej próby samego powrotu menu bez nowej potrzeby.

## Poprzedni etap: Mody i DLC — edycja, dwie listy i zapis potwierdzone

Core4C42 udostępnia wybór istniejącego zestawu przez standardową listę
Windows, edytor nazwy i rzeczywisty Utwórz zestaw, przełączanie DLC/modów
Enterem/Spacją oraz native Zapisz. Zachowano cztery obszary i zamknięcie.
Utworzenie zmienia draft; Zapisz jest osobną akcją. Zastosuj/pobieranie,
zmiana nazwy i usuwanie istniejącego zestawu nie są udostępnione.

Źródła: zainstalowane GUI, celowana Ghidra12.1.4, instrukcje zgodnego EXE
i odczyt PID49364. Pełne wiązania wszystkich3 DLC/3 modów, Utwórz oraz
Zapisz potwierdzone bez akcji gry. Pierwszy przebieg edycji2675 PASS
(DLC110/nawigacja583/transport1982); fixtures bez EU5/NVDA.
Po doprecyzowaniu samego komunikatu zapisu kompilowano tylko Core.
[Kontrakty, pomiary i granice](docs/mody-dlc-edycja-20261006.md).

Zapis wywołuje rzeczywisty przycisk, nie Zastosuj. Flaga panelu+14A
nie dowodzi zapisu pliku; mowa podaje „Zapis zlecony grze” i to ograniczenie.
Osobne ostrzeżenie gry nie jest automatycznie potwierdzane. Użytkownik
w PID4612 potwierdził utworzenie i wybór nowego zestawu oraz przełączanie
DLC. Dodanie moda wykonało się, ale przeniesienie wpisu do wybranych
przerwało odczyt: czytnik wymagał trzech widocznych LocalMod zamiast
dwóch LocalMod i jednego ModsPlaysetEntry. Zapis nie był próbowany.

Zainstalowana Core4C42 rozpoznaje oba źródła. Na polecenie użytkownika
obszar Mody ma dwie listy: Wybrane mody w rzeczywistej kolejności
wczytywania i Dostępne mody. Numer kolejności pochodzi z Entry+1C,
potwierdzonego GetLoadOrder w Ghidrze i instrukcjach; nie z kolejności BFS.
Enter/Spacja używa primary checkboxa dodawania lub usuwania, bez
prawego kliknięcia karty. Świeży odczyt potwierdza przeniesienie po ID.
2703 PASS (DLC138/nawigacja583/transport1982). Produkcyjna sonda PID4612
potwierdziła dokument, wszystkie nazwy oraz wiązania3 DLC/3 modów,
Utwórz/Zapisz; wybrany1, dostępne2, kolejność1. Bez akcji gry.
Raport: build/reports/dlc-edit-two-lists-4612-20261006.txt.
Core4C42 zainstalowana po świeżej kontroli zamkniętej EU5, EXE i manifestu4.
Kopia B281/manifestu: build/inprocess-backups/20261006-192348-810/.
SHA2564C423D81DE6A504E14A00D4D01AC8AC07E9FCB92E7C9D3833868257044F56EFB.
Użytkownik w PID48796 potwierdził obie listy, dodawanie/usuwanie modów
oraz odczyt kolejności wczytywania bez blokowania nawigacji. To ocena
obsługi z NVDA tej sesji. Nie powtarzać
udanej próby list lub tworzenia zestawu bez nowej potrzeby.

Użytkownik następnie potwierdził komunikat „Zapis zlecony grze”. Własny
log: native Zapisz token15 na HWND/thread5128, ACK kind6 po78ms.
Odczyt pliku potwierdził trwałą zmianę:485→1273 bajty,1→2 zestawy,
nowy zapisany zestaw ma3 wpisy modów. W poprzednim zestawie liczba
włączonych DLC wzrosła3→4 (plik uwzględnia także niewidoczny wspólny DLC).
Nie uruchomiono Zastosuj. Hash pliku po zapisie:
BE19C815A35AF98638717F794FDECB3ACF22B894EE13F49B2838F45DFBF46210.
Raport dlc-edit-two-lists-file-after-20261006.txt bez prywatnych nazw.
Końcowy odczyt PID48796 potwierdził gotowy dokument i pełne wiązania
po zapisie; wybrany wówczas zestaw miał0 modów/3 dostępne. Odczyt
nie oznacza próby ponownego startu gry lub zastosowania modów.

W pośredniej FCD0 poprawiono utratę menu po OK testera: kontrola zmiany
korzeni GUI przed czytnikami frontend unieważnia stary snapshot.
583 PASS; użytkownik w PID49364 potwierdził powrót menu i otwarcie panelu.
Nie zmieniono pauzy proxy2s ani odczytów wąskich60s.

B281: B2812DB96460D40C993D78C969FA65406B48A94D0F6A75FD4151D106243E168E,
zachowana build/EU5AccessCore.B281-dlc-mods-edit.dll. Zainstalowana po
świeżym sprawdzeniu zamkniętej EU5, EXE i manifestu4. Kopia FCD0/manifestu:
build/inprocess-backups/20261006-185420-826/.

Nowa jednorazowa zgoda terminalowa: PID48796,
creation134357812826392540, startUTC2026-10-06T17:28:02.6392540Z.
Launcher07 wykorzystany; bez helpera. Gra może nadal działać — sprawdzać
proces przed kolejną wymianą. Nie ponawiać wykorzystanego launchera.

**Jeden następny krok, wyłącznie po nowym zleceniu:** przygotować
kontrolowaną zmianę kolejności wybranych modów. Obecna funkcja ją
odczytuje, ale nie zmienia.

## Poprzedni etap: Mody i DLC — odczyt, listy i powrót potwierdzone

Odnaleziono rzeczywisty mods_gui_button poza dziesięcioma środkowymi
przyciskami menu. Ma ikonę i podpis w kluczu action_tooltip, bez textboxa;
dotychczasowy odczyt go pomijał. Polska nazwa: **Mody i DLC**.

Zainstalowana CoreEB4A dodaje cztery obszary Tab/Shift+Tab: Zestaw, DLC,
Mody i Przyciski panelu. Pełne nazwy oraz rzeczywiste stany włączone/
wyłączone i w/poza zestawem. Enter/Prawa/Lewa nagłówków rozwija i zwija
rzeczywiste listy; Escape zamyka cały panel, ostatni przycisk także Enterem.
Zmiana zestawu, checkboxów i Zapisz/Zastosuj pozostają jawnie odczytowe.

Źródła: zainstalowane GUI/lokalizacja, celowana Ghidra12.1.4 i instrukcje
zgodnego EXE, metadane PID38316, produkcyjny odczyt PID11236.
[Otwarcie](docs/mody-dlc-otwarcie-20261006.md),
[odczyt i poprawka powrotu](docs/mody-dlc-odczyt-20261006.md).
Końcowy spójny przebieg: DLC86, nawigacja583, transport1838 PASS =2507;
bez EU5/NVDA w fixtures. Produkcyjny czytnik wcześniej potwierdził14
pozycji i bramki obu nagłówków w PID11236, bez callbacków.
**6 października użytkownik potwierdził w próbie EB4A:** obszary,
informacje o stanie, rozwijanie/zwijanie i wyjście do działającego menu.
To ocena obsługi z NVDA tej sesji; nie pełne sprawdzenie innych zestawów,
języków lub obu dróg zamknięcia osobno.

Po zgłoszeniu braku powrotu odczyt wykazał nadal otwarty panel i fokus
na nagłówku modów. Użytkownik doprecyzował domniemane zamknięcie
Escape oraz konflikt OCR/pauzy. Nowa wersja obsługuje ten fokus i
sprawdza powrót także po zewnętrznym zamknięciu, bez bezterminowego
oczekiwania. Zachowany fokus ukrytego potomka dopuszczany tylko dla
tego samego typowanego panelu; nie omija modalności ani disabled.
Powrót po pracy z listami jest teraz potwierdzony przez użytkownika.
Zamknięcia poza dostępnością nie sprawdzono osobno. Ostatni odczyt
starego PID nie wykonał się po zmianie sesji; nie traktować go jako wyniku.

EB4A jest zachowana w build/EU5AccessCore.EB4A-dlc-mods-content-return.dll;
hash EB4AD2615CF3239EF571D1E369052293563CF2B4C727BC738BAD36869641384E.
Zainstalowano po świeżej kontroli zamkniętej EU5, EXE i manifestu4.
Kopia59BF/manifestu: build/inprocess-backups/20261006-041750-428/.

Próbę uruchomiono za nową jednorazową zgodą terminalową: PID46076,
creation134357272866893770. Launcher03 wykorzystany; bez helpera.

**Historyczny następny krok, wykonany w obecnym etapie:** przygotować kontrolowane
przełączenie pojedynczego DLC z potwierdzeniem rzeczywistego stanu draftu.
Nie powtarzać potwierdzonej próby odczytu/list/powrotu bez nowej potrzeby.

## Ostatnia potwierdzona instalacja

- Core4C42: `4C423D81DE6A504E14A00D4D01AC8AC07E9FCB92E7C9D3833868257044F56EFB`.
- Manifest Active: [build/inprocess-install.json](build/inprocess-install.json), cztery własne pliki. EXE: `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`.
- Zachowana Core4C42: build/EU5AccessCore.4C42-dlc-mods-two-lists.dll. Kopia B281/manifestu: build/inprocess-backups/20261006-192348-810/. Starsze kopie FCD0/EB4A w raportach etapów.
- Proxy czeka 2 s; pierwsze 60 s rdzenia to wąskie odczyty korzeni. SI_INPUT_ACTIONS_ENABLED=0; bez OCR/news/stałego pomocnika.
- Przed instalacją4C42 sprawdzono brak EU5. Samo zakończenie dokumentacji nie dowodzi zamknięcia późniejszej próby. Każda wymiana wymaga nowego sprawdzenia procesu/EXE/manifestu; każdy start nowej zgody terminalowej bez reguły prefiksowej.

## Potwierdzone działanie i granice

- Menu: strzałki/Home/End, Enter; Wyjdź potwierdzony przez użytkownika. Wersja/suma kopiowane Enterem, wartości zweryfikowane przez wklejenie. Tester: odczyt i OK potwierdzone wcześniej; były późniejsze odmowy startup, nie gwarantujemy każdego startu.
- Twórcy: tekst w osobnych wierszach, Wstecz Enterem/Escape i powrót menu. Osiągnięcia: filtry, nazwy/opisy, drzewo i Zamknij. [Źródła i sterowanie](docs/uzgodnienia-obslugi.md).
- Konto: edycja formularzy, dokumenty/OK, Anuluj, logowanie z menu i tworzenia konta, zapis profilu i menu z nazwą potwierdzone. Rejestracja nowego konta nie była wysyłana; innych kodów błędu nie utożsamiać z błędem 60 zajętej nazwy.
- Ustawienia: trzy obszary i kontrolki Dźwięku wraz z Odrzuć/Zamknij potwierdzone. Edycja skali renderowania 100%→50% i zapis potwierdzone w próbie zasobów. Pozostałe nietypowe kontrolki mają kod/pomiary, nie pełną ocenę każdej kategorii. Remap/capture/profil sterowania wyłączone po [incydencie](build/reports/settings-input-freeze-50452-20261003.md).
- Wczytaj grę: pusta lista i Wstecz potwierdzone; użytkownik nie miał zapisów. Odczyt zapisów, wczytanie i usuwanie nie są udostępnione.
- Nowa gra: powitanie, rekomendacje, wybór Osmanów/Węgier, opis i powrót potwierdzone. Mapa: drzewo, wybór kraju, cztery obszary, zakładki/treści/przyciski; liczniki Podsumowania odczytowe, Zawartość rozwijana/zwijana.
- Core 164F/PID31288: użytkownik 4 października potwierdził wcześniej nieczytane nazwy. Przebieg techniczny 1536 PASS jest historyczny; nie powtarzano go przy porządkowaniu. Nie dowodzi wszystkich ukrytych nazw i trzech nieobsłużonych wirtualnych ścieżek formattera. [Zakres](docs/wspolna-weryfikacja-zawartosci-20261004.md).
- Nie udostępniono całej kampanii ani treści tooltipów. Nie rozszerzać potwierdzeń wybranych sesji na wszystkie kraje, konta, języki i konfiguracje.

## Zasoby, język i propozycje

- Skala renderowania 50% pozostaje zapisana, limit 30 FPS. Użytkownik zgłosił mniejsze spowolnienie po mapie. Porównanie 100%/50%: CPU EU5 29,7%/8,2%, GPU 3D 97,2%/72,0%; druga próba była ciepła, a w końcowym pomiarze EU5 nie miała fokusu. Brak dowodu kosztu aktywnej nawigacji lub kampanii. [Pełny pomiar](docs/pomiar-zasobow-mapy-20261004.md).
- Gra PL: część bramek wymaga dokładnych podpisów PL. „Grec” i „Osmańskiekie” były treścią lokalizacji gry. EN wymaga dostosowania rozpoznania; własne instrukcje mogą pozostać polskie. [Audyt](docs/zaleznosc-od-jezyka-20261005.md).
- Computer Use załadowany i lista okien działała; obsługi EU5 nim jeszcze nie sprawdzono. Kanał nazwanych poleceń DLL dla asystenta nie istnieje; syntetyczny Enter na mapie jest blokowany. [Ocena](docs/sterowanie-diagnostyczne-przez-asystenta-20261005.md).
- Szablon VIPPotato oceniono na rewizji 920da60f; głównie Unity/C#. Adaptowano organizację dokumentacji własnymi tekstami, bez przejęcia jego kodu/skryptów. [Ocena/licencja](docs/ocena-szablonu-accessibility-codex-20261005.md).

Dane PID, czasy, starsze hashe, wyniki kompilacji i szczegóły wdrożeń są
w odpowiednich raportach oraz archiwum, nie stanowią bieżącej zgody.
