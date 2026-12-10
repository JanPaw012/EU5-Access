# Twórcy i uzupełnienie odczytu menu DB67 — 12 listopada 2026

Core **2307941AC9ED** zainstalowano dla EXE DB67 / Steam build26377361.
Zawiera pełny dokument Twórców, odczyt dodatkowych pozycji menu i wąskie
dopuszczenie własnej zwykłej podpowiedzi przed aktywacją Twórcy/Wstecz.
Nowy odsłuch NVDA i fizyczny Enter/Escape pozostają do próby. Nie jest to
przeniesienie wszystkich akcji i okien ze starego EXE C0DB.

## Dowody w działającej grze

Sesja PID2280/creation01DD72B76EF64676, CoreBBFD, exact EXE
`DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33`.
Świeży klient STDIO potwierdził instalację; wczytany wcześniej serwer
Codex nadal odmawiał `invalid_install_manifest`. Nie zmieniano konfiguracji.

Jedno jawne `open_credits`, request `4274b9fb52744bbcbac010f852e8e3fe`,
po sprawdzeniu tego samego ID uzyskało **acked/gui_confirmed** w tle.
Oba człony Twórców były shown. Osobny `back_credits`, request
`d72217475fbb49ecbf990106fe340d52`, dał **rejected/public_surface_unavailable**.
Nie ponowiono tej akcji. Wcześniejsza literówka ID została odrzucona przez
parser klienta przed transmisją. Powrót wykonano potem pojedynczym zwykłym
kliknięciem Wstecz przez Computer Use i potwierdzono ekran menu.
To różne drogi; nie przypisywać powrotu MCP.

[Sonda odmowy](../build/reports/menu-point-probe-runtime-20261112-151523-6562773.json)
wykazała prawidłowy Back, model i podpis, lecz `context+1CC=1` przy czterech
zerowych listach priorytetowych. [Rozpoznanie rekordu](../build/reports/menu-point-probe-runtime-20261112-152927-2231800.json):
wektor `+1C0`, stride20, popup VT CCF4A68, źródłem exact zewnętrzny Back,
direct=1, poprawny `_tooltip_root_`, kontekst, flagi4000 i alpha1/1.
To wariant znany z [kontraktu zwykłych tooltipów C0DB](ustawienia-podpowiedz-20261007.md),
potwierdzony osobno metadanymi DB67. Sama liczność tej listy nie oznacza
modalnego dialogu. Nie ustalono runtime identycznej przyczyny fizycznej
odmowy Enter na Twórcach; ta droga nadal wymaga wyniku nowej DLL.

[Sonda po dopuszczeniu tego wariantu](../build/reports/menu-point-probe-runtime-20261112-153037-1657584.json)
potwierdziła binder, konteksty, model i własny pointowy proof trzech
powierzchni. Dokument: **19 węzłów, 61050 B UTF-8, 2312 niepustych wierszy**,
2313 pozycji wraz z Wstecz. Nie zapisano treści dokumentu ani wartości konta.
[Próba odwrotna po zamknięciu](../build/reports/menu-point-probe-runtime-20261112-153432-5933411.json)
odmówiła dokumentu i nie odczytywała zachowanego tekstu zamkniętego okna.
Sonda nie wywołuje gry; jej model transformacji i proof nie są NativePick
ani potwierdzeniem rzeczywistego zdarzenia.

[Pomiar uzupełnień menu](../build/reports/menu-point-probe-runtime-20261112-155510-7552006.json)
potwierdził Kontynuuj w wariancie niedostępnym, dwa źródła pozycji Mody i DLC,
version_label oraz spójny wariant GUI zalogowanego konta. **Zero odczytów
wartości konta**, edytorów, zapisów i SDK. Wartości konta sprawdza wyłącznie
użytkownik przez prywatną mowę nowej DLL. Aktywny wariant Kontynuuj i konto
wylogowane mają obecnie dowód fixture, bez nowego pomiaru gry.

## Kontrakty w DLL

- [Dokument](../native/db67_credits_content.inc): unikalny Textbox bezpośrednio
  w `credits_scroll_area`; obie pokazane powierzchnie, exact klasy, kontekst,
  wzajemne linki, ograniczone discovery64 i przechowane węzły. Dekoder
  PdxString oraz czysty parser wierszy są użyte ponownie, bez zmian starej
  implementacji. Limit512 KiB/4096 wierszy/4096 znaków wiersza oznacza odmowę
  po przekroczeniu. Przy strzałce walidowane są zachowane obiekty, aktualny
  Back i cały zastosowany tekst porcjami4096 B, bez ponownego skanowania
  drzewa lub parsowania. Zmiana tekstu przy niezmienionym nagłówku również
  unieważnia odczyt. Wycofane przyciski przewijania nie wracają do nawigacji.
- [Konteksty aktora](../native/db67_stage_reader.inc): cztery listy priorytetowe
  wciąż muszą być puste. Piąta może mieć wyłącznie jeden exact bezpośredni
  tooltip własnego publicznego przycisku; dla Wstecz źródłem może być tylko
  jego outer/inner/podpis, dla otwarcia jedna z zachowanych pozycji ID1–9.
  Obcy kontekst/źródło, kolejny popup lub inna lista oznacza odmowę.
  Oba niezależne NativePick tooltip_root nadal muszą zwrócićNULL, a picker
  głównego korzenia trafić cel. Nie dodano ukrywania tooltipów ani nowych
  metod natywnych; modalność, fokus, HWND/wątek, TTL i ACK pozostają.
- [Uzupełnienia menu](../native/db67_menu_extras.inc): discovery tylko przy
  wejściu do menu/zmianie panelu, potem wąska walidacja. Kontynuuj ma dwie
  deklarowane gałęzie HBox; wybór wymaga dokładnie jednej bieżącej gałęzi,
  a nie `+908` lub pierwszego Textboxu. Dziedziczone disabled jest dopuszczone
  do odczytu tej pozycji i przedstawiane użytkownikowi; nie dopuszcza akcji.
  Dwa publiczne przyciski Mods dają jedną pozycję odczytową, bez wybierania
  arbitralnego celu aktywacji. Nadmiar/niejednoznaczność pomija źródło.
- Konto: najpierw spójny publiczny wariant GUI i widoczne ścieżki, potem
  aktualny status i dwa odpowiadające mu podpisy. Brak pobierania pełnego
  adresu/SDK, ukrytych przeciwległych przycisków lub prywatnych formularzy.
  Tekst trafia tylko do [prywatnej ścieżki Controller Client](../native/db67_stage_worker.inc),
  a log zawiera jedynie przyjęcie/odmowę bez wartości. Odmowa czyści bufory;
  nie pozostawia poprzednich danych jako wyniku.
- Wersja/suma: ponownie użyty czytnik rzeczywistych czterech Textboxów
  version_label i istniejący guard schowka; Enter kopiuje świeżą wartość,
  sukces wymaga zgodnego CF_UNICODETEXT. Nie są to akcje gry.

Zachowano ID i kolejność pozycji, nawigację Góra/Dół/Home/End, pauzę
Ctrl+Shift+F12 i ograniczenie natywnych akcji menu do Twórcy/Wstecz.
Mody i DLC, profil oraz pozostałe pozycje są w tym etapie odczytowe.
Nie otwiera się kampanii ani operacji konta. Zwykłe linie Twórców nie mają
powtarzanego prefiksu „Tekst”; End wybiera Wstecz. Enter na tekście informuje,
że wiersz nie wykonuje działania. ACK i pierwszy element są jedną wypowiedzią,
aby kolejna mowa nie skasowała komunikatu wyniku.

## Statyka i warsztat offline

[Rozwinięcie deklaracji Twórców](../build/reports/gui-contract-credits-db67-20261112.json)
potwierdza outer/back i3 węzły poddrzewa względem archiwalnej próbki.
Brak podpisu w archiwum pozostaje wynikiem częściowym. Odczyt aktualnego
dokumentu ma osobny dowód runtime powyżej. Współdzielony parser/procedura
offline i dotychczasowa atrybucja pozostają; DLL nie parsuje plików GUI.

[Celowana Ghidra](../build/reports/compat-ghidra-compat-db67-20261112-152254-018f5a1840984deab454eec7e93a26b4.json)
sprawdziła funkcję5BA1230 wołaną przy sprzątaniu kontekstu. Nie uznano jej
za gotowy adapter usuwania tooltipu: powiadamia callbacki i ukrywa podany
widget. Nie dodano tego wywołania. Ciała pozostają wyłącznie w istniejącym
TEMP; projekt przechowuje narzędzie, kontrakt i receipt.

Nie zmierzono przyspieszenia. Discovery menu jest ograniczone do512 węzłów,
dokumentu do64; nawigacja używa zachowanych źródeł. Liczby odczytów sondy
obejmują także diagnostykę i pointowy proof, więc nie są kosztem samej
nawigacji DLL. Przygotowanie w tej sesji objęło pomiary1514–1555 i końcowy
build1712 czasu lokalnego; nie jest kontrolowanym porównaniem czasu pracy.

## Testy, instalacja i następna próba

[Build171221-642](../build/db67-stage-20261112/20261112-171221-642/receipt.json):
**69465 PASS /13 fixtures /-Werror**, audyt i link tego samego IR.
Nowe fixtures: dokument35, uzupełnienia42. Kontrolują m.in. zamknięte okno,
duplikat/obcy typ, zmianę źródła w połowie tekstu, utratę Back/kontekstu,
odmowę zajętego zakresu z wyzerowaniem bufora, oba warianty konta z zatrutymi
ukrytymi polami, dwie gałęzie Kontynuuj i nadmiar Mods. Reader167 obejmuje
nowy tooltip własny/obcy; pozostałe fixtures testera, wejścia, pickera,
propagacji, animacji, aktora i workera przechodzą. Niezmienione MCP ma
wcześniejsze28 testów. To dowody techniczne, bez odsłuchu lub natywnych akcji.

SHA256 Core: `2307941AC9EDD68DFE9CA16DF6A475BC2DA9FBD7A7AFF03B1CABDAE4BD303790`.
[Instalacja](../build/reports/db67-stage-install-20261112.json) sprawdziła
zamkniętą grę, exact EXE i manifest4 własnych plików; wymieniła wyłącznie Core.
Kopia BBFD: `build/inprocess-backups/20261112-161310-3380182-db67`.
[Poprzedni receipt](../build/reports/db67-stage-install-bbfd-20261112.json).
Nie uruchomiono gry w ramach instalacji.

Do odbioru nowej DLL: odczyty dodatkowych pozycji menu (konto wyłącznie
prywatnie), Enter na Twórcach, kilka wierszy i Home/End, Enter na Wstecz,
osobny Escape oraz MCP w tle. Oczekiwane „Twórcy otwarci” i „Powrót do menu
potwierdzony”. Nie powtarzać udanego odczytu testera ani prób C0DB jako
rzekomych dowodów DB67. Stan bieżącej gry i jeden następny krok w STATUS.

### Początek próby 13 listopada

Po osobnej jednorazowej zgodzie [start](../build/reports/credits-menu-start-20261112-2307.json)
potwierdził PID39464/creation01DD733020EFD710. Świeży klient STDIO sprawdził
EXE i Core2307; sesja4677f0c280866252614058f984bd3343, menu unknown,
Twórcy hidden/hidden, ready=false, paused/focused/busy=false. Wbudowane
narzędzie nadal miało stary profil; ograniczony terminal nie widział procesu,
dlatego prawidłowy pomiar wymagał zatwierdzonego dostępu poza sandboxem.
Nie wysłano akcji. Computer Use zgłosił fizyczny Escape i zatrzymano tę drogę
przed obserwacją ekranu. Nie potwierdzono jeszcze testera lub innej przyczyny
unknown. Odczyt NVDA i oba powroty Core2307 pozostają niepotwierdzone.
