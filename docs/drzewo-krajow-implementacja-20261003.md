# Drzewo krajów — implementacja, 3 października 2026

**Uzupełnienie po próbie F88:** odmowa source wynikała z zamkniętej listy
GUI, której supplied sort nie był jeszcze przygotowany. Użytkownik zlecił
połączenie real otwarcia listy i drzewa. Nowa funkcja, dowody i bieżący stan:
[Lista i drzewo](lista-i-drzewo-krajow-20261003.md), najwyższy STATUS.
Opis own LIST bez native Toggle niżej dotyczy wcześniejszej implementacji.

Użytkownik zlecił drzewo Kontynent → Podkontynent → Kraj i przygotowanie go
przed instalacją następnej DLL oraz próbą. Przyjęto grupowanie według położenia
rzeczywistej stolicy i podziału EU5. Kraje są obecnie odczytowe; natywny wybór
wymaga osobnego potwierdzenia warunków SetLobbyCountry i jego wyniku.

## Dowody i pochodzenie

Sonda ponownie sprawdziła zainstalowany EXE o SHA256
C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF.
Publiczne definitions.txt i region_names potwierdzają hierarchię gry.
Scandinavian region jest niższym regionem, nie podkontynentem. Instrukcje
PE/Capstone/RTTI: `build/reports/map-country-geography-contract-20261003.md`
i `map-country-geography-selection-contract-20261003.md`.

Osobno Ghidra12.1.4 w istniejącym TEMP, bez importu/kopii gry i pełnej
autoanalizy: map-country-ref-ghidra, map-country-name-ghidra,
map-country-capital-corrected-ghidra, map-country-geography-name-ghidra
i map-country-geography-final-ghidra. Zakończone funkcje complete=true,
istotne wnioski sprawdzone instrukcjami. Pierwsza suma RIP wskazała3919840
zamiast391B840: poboczna3877960 z pierwszego batcha nie dowodzi GetCapital.
Korekta zachowana w raportach; produkcja korzysta z właściwego kontraktu.

Handler+F88 to rzeczywiste źródło filter/sort, powiązane z exact supplied
sort record. Nie używamy fallbacku8404990. Source+3F8/count+404/stride8;
capacity+400 pozostaje wyłącznie metadata. Country primaryVT65E5DD0,
secondary8VT65E7AA8, pełny DWORDref+10; ref0 dozwolony, UINT_MAX nie.
Duplikaty, zmiana nagłówka i przekroczenie4096 odmawiają bez ucięcia.
Pierwszy wiersz ma TPdxRef, nie raw pointer: RPM ref→DB→fullID→unikalny
source member potwierdził ref121/source_index0 w tej próbce
(`map-country-ref-source-4688-20261003.txt`), bez zakładania przyszłej kolejności.

Geografia używa wyłącznie rzeczywistego WORD Country+44EC w zakresie1..65534.
LocationDB7601780 ma array+150/count+15C/slot8B. LocationVT663AFF0,
secondary663A470, fallback8351898 odrzucony. Potwierdzone leafy3FFE7B0/780:
Location+18 → +158 → +A8 → +F0 → +A8 do SubContinentVT66B2880,
a jego +A8 do ContinentVT66B62E0. Pośrednie klasy nie są nazwane; cały łańcuch
jest powtarzany i sprawdzany, bez zgadywanych VT. Rawcapital0/FFFF oznacza
Nieustalone, nie stwierdzenie braku stolicy. Alternatywne native gałęzie i
arbitralny fallback Location1 nie są podstawą klasyfikacji. Inne błędy/races
powodują odmowę odczytu, a nie rzekomo znany region.

Nazwy: native Country.GetLongNameWithNoTooltip leaf3832790 oraz geo GetName
leaf4B61B50/4B62780. ABI modelRCX/PdxString16*outRDX/returnedpointer==out,
tag+15, strictUTF8, maksimum255WCHAR bez truncation. Heap output zwalnia
native5B09350 także przy odmowie. Są to formatters z cache/TLS, więc wyłącznie
HWND, nie worker ani RPM. Klucz+8/C8 nie jest zamiennikiem wyświetlanej nazwy.

**Żywy pomiar PID4688/creation134355283315338021, Core525:** produkcyjny RPM
`map-country-geography-live-4688-20261003.txt` potwierdził1714/1714 geografii,
**5 kontynentów i16 podkontynentów**, unknown0. Wszystkie1714 identity nazw
Country i virtual geoName zgodne; source_current1. Nativecalls0/names_read0/
privatepayload0/heapscan0. Nie dowodzi odsłuchu ani grywalności1714 krajów.
GUI ma15 materializowanych wierszy; odczyt korzysta z pełnego źródła.

## Wykonanie i klawiatura

Mapa zachowuje trzy pozycje: informacja, **Lista krajów według kontynentów**,
rzeczywisty Wstecz. Enter na drugiej otwiera własne drzewo, bez natywnego
Toggle panelu. Każde świadome otwarcie odświeża źródło i nazwy. Read-only job
przechodzi sprawdzonym transportem HWND z tokenem, session, generation,
pauzą/fokusem i modalami. Najwyżej16 krajów w batchu, oddanie wątku między
krajami po25ms. Sam formatter nie może być wywłaszczony; czas wymaga próby.

Mailbox to własna statyczna pamięć przypiętej DLL, bez pointera do heap
kontrolera. Konsumpcja dopiero po wyniku i zgodnym serial. Pauza/fokus
przerywają przygotowanie, pozostawiają odmowę i Escape, bez automatycznego
retry. Nie używamy input capture/remapu. Strzałka sprawdza nagłówek i jeden
kraj/geografię, dla grupy jej jednego reprezentanta; nie enumeruje1714 ani
nie wywołuje formatterów ponownie. Kolejność ze źródła, każdy kraj raz.
Limity4096/64/256 krajów/kontynentów/podkontynentów, bez truncation.

- Prawa rozwija i zostaje na grupie; druga Prawa lub Dół wchodzi do dzieci.
- Góra/Dół czytają widoczne pozycje; Home/End wybierają krańce drzewa.
- Lewa z kraju wraca do podkontynentu; na rozwiniętej grupie zwija,
  na zwiniętej wraca do rodzica. Odczytywany stan i poziom.
- Escape wraca z drzewa do kontrolek mapy, bez akcji gry.
- Enter na kraju jest odczytowy. Nie wybiera kraju i nie rozpoczyna kampanii.
- W kontrolkach End wybiera rzeczywisty Wstecz; dwa Entery w15s zlecają
  powrót. Ewentualnego modalu gry nie akceptujemy automatycznie.

## Testy i instalacja

Core **707042853A1584FC66EF5775942F1D07E43AC2CC3354657E9AC1FBC0F667252F**
i production probe z Werror. Aktualne PASS: source232, geography228, names32,
tree169, catalogue21, UI31, content246, controller166, input1006,
transport1418 — **3549 sprawdzeń**. Dotyczą typedIDs/races/limitów, źródła,
parentów i pozycji, cleanup formattera, batcha, braku caller-heap w mailbox,
read-only Enter/Escape i transportu/fokusu/pauzy. Bez EU5/NVDA/nativegetterów.

Pierwszy test nazw ujawnił kolizję zmiennej fixture z lokalnymbase; poprawiono
wyłącznie fixture. Content oczekiwał starego komunikatu native panelu;
dostosowano oczekiwanie. Dokończono przerwany zakres, nowy przypadek
transportu uruchomiono osobno. Nie ponawiano poprawnych source/geo/tree/UI.

Przed wymianą użytkownik zgłosił brak menu po powrocie z mapy/listy.
Diagnoza i poprawka: [powrót z mapy](powrot-z-mapy-menu-20261003.md).
Końcowy Core **F88D247ACA108F17DA62A7C3ACCD6C03D1F1E7AE540F13706098A088C8AB8706**
zawiera także tę poprawkę. Werror oraz dodatkowe 686 sprawdzeń GUI roots,
nawigacji menu i Osiągnięć PASS. RPM nowego czytnika potwierdził pełne menu10
na tym samym stanie po powrocie, bez akcji gry i eksportu payloadów konta.
Wcześniejsze 3549 sprawdzeń dotyczą niezmienionego drzewa/transportu.

Po gotowych testach i RPM użytkownik odpowiedział „Zamykam”. Niezależnie
potwierdzono zero procesów EU5, dokładny EXE i manifest4; updater powtórzył
bramki i zainstalował wyłącznie F88. Kopia525 i starego manifestu:
`build/inprocess-backups/20261003-230047-900/`. Launcher przypięty do F88.
Core707/212 nie instalowano pośrednio. Proxy2s/
60s narrow, brak OCR/news/stałego pomocnika i SI_INPUT_ACTIONS_ENABLED=0 bez zmian.

Launcher CheckOnly PASS; po świeżej jednorazowej zgodzie terminalowej bez
prefix wystartował PID5696/creation134355349855397631 o21:03:05.5397631UTC.
Użytkownik poproszony o drzewo i Escape do mapy, potem próbę powrotu menu.
Wynik tej próby jest konkretnym następnym krokiem. Nie ma jeszcze oceny NVDA
ani natywnego wyboru kraju z drzewa.
