# Treści zakładek kraju i czas przygotowania drzewa — 4 października 2026

Użytkownik potwierdził w Core E816 drzewo, wybór kraju i cztery obszary
Tab/Shift+Tab. Następnie zgłosił nieodczytane pozycje, liczby bez kontekstu
oraz kulturę Bizancjum odczytaną jako „Grec”. Zlecił poprawę treści pięciu
zakładek, z wyłączeniem tooltipów, i sprawdzenie dalszego przyspieszenia
drzewa przed następną kompilacją.

Ten raport opisuje pomiary zakończone w PID20748 i poprawki zainstalowane
w Core5FC7 po celowanych testach. Nie ma jeszcze oceny NVDA dla tych poprawek
ani pomiaru ich zysku czasowego.
Gra została zamknięta przez użytkownika; końcowego produkcyjnego odczytu
scalonych par Kraj/Zawartość nie wykonano przed jej zamknięciem.

## Pochodzenie dowodów

Sesja: **PID20748**, creation **134355469179473221**, start
**2026-10-04 00:21:57.9473221 UTC**, zainstalowany Core
**E816E82AEC48529BEC1739260EC7DEED46F7495EB8665EBFB6969330A8405A6D**.
Zgodność EXE sprawdzały prowadzone przez root pomiary:
**C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF**.
Redagowanie tego dokumentu nie obejmowało ponownego sprawdzenia instalacji ani procesu.

Źródła to własne raporty bounded RPM publicznego panelu, lokalne definicje
GUI i lokalizacji opisane w [semantyce pól](panel-kraju-semantyka-pol-20261004.md),
wcześniejsze celowane badania Ghidry zgodnego EXE oraz odczyt kodu rdzenia.
Pomiary panelu mają `native_calls=0`, `heap_scan=0`, `private_payloads=0`
oraz końcowy `stable=1`. Nie wykonywały hover, nie pobierały ukrytych
tooltipów, nie zmieniały kraju i nie uruchamiały kampanii.

Ghidra i niezależne instrukcje ustaliły typed GameLobby, predykaty stron
i settery pięciu zakładek. Pochodzenie zapisano w
[kontrakcie zakładek](../build/reports/country-tabs-native-contract-20261004.md),
`country-tabs-state-ghidra-20261004.txt`,
`country-tabs-setters-ghidra-20261004.txt` oraz raportach instrukcji.
Sam indeks natywnego enum nie jest indeksem własnej listy: odpowiadające
wartości podano niżej. Nowe pary i składnia widocznego TEXT wynikają
z zasobów i żywego grafu; nie są nowym wnioskiem z dekompilacji.

## Pięć stron zmierzonego panelu

Każda strona ma wspólny nagłówek z **11 pozycjami**. Liczby surowych
pozycji poniżej obejmują ten nagłówek. Nie są liczbą wszystkich możliwych
pól, krajów ani tekstów ukrytych w GUI.

| Zakładka | Własny indeks / native enum | Pomiar PID20748 | Przygotowana prezentacja |
| --- | --- | --- | --- |
| Podsumowanie | 0 / 0 | `overview-fixed`: 360 węzłów, **16 pozycji**, wszystkie `PUBLIC_SPEECH current=1`; 16 nieopisanych liczników pominiętych | Nagłówek11 oraz pięć opisanych pozycji strony. Pary stanu/procentu, kultury i religii; Premie krajowe oraz Wydarzenia krajowe z kontekstem. |
| Dyplomacja | 1 / 3 | 203 węzły, **11 pozycji**, wszystkie z nagłówka | Zachowany nagłówek oraz jeden jawny komunikat o braku odczytanych podpisów relacji. Nie dopisano nazw z ikon lub tooltipów. |
| Kraj | 2 / 4 | 287 węzłów, **39 surowych pozycji**: nagłówek11 i 28 TEXT strony | 28 TEXT zostaje połączonych w **14 par podpis–wartość**, czyli25 pozycji wraz z nagłówkiem. To przygotowany wynik scalania, bez końcowego produkcyjnego pomiaru tej wersji. |
| Zawartość | 3 / 1 | 215 węzłów, **23 surowe pozycje**: nagłówek11 i 12 TEXT strony | 12 TEXT zostaje połączonych w **sześć par nazwa kategorii–licznik**, czyli17 pozycji wraz z nagłówkiem. Bez końcowego produkcyjnego pomiaru tej wersji. |
| Opis | 4 / 2 | 138 węzłów, **12 pozycji**: nagłówek11 i widoczny tekst historii | Zachowany pełny tekst historii, oczyszczony z potwierdzonych znaczników i dzielony na fragmenty mowy. Długość tekstu innego kraju może dać więcej fragmentów. |

Raporty:
[Podsumowanie poprawione](../build/reports/country-panel-overview-fixed-20748-20261004.txt),
[Dyplomacja](../build/reports/country-panel-diplomacy-20748-20261004.txt),
[Kraj](../build/reports/country-panel-country-20748-20261004.txt),
[Zawartość](../build/reports/country-panel-content-20748-20261004.txt),
[Opis](../build/reports/country-panel-current-20748-20261004.txt).
Starszy `country-panel-overview-20748-20261004.txt` miał20 rozdzielonych
pozycji; nie należy podawać go jako wyniku poprawionego czytnika z 16 pozycjami.

## Znaczenie pól i świeże pary

Nagłówek rozróżnia nazwę kraju, władcę lub regenta, jego wiek i trzy
zdolności. Pięć dalszych liczb ma role ustalone wyrażeniami GUI:
posiadane lokacje, ludność, baza podatkowa, łączna siła armii i potencjalnych
poborów oraz siła floty. Nie przelicza się samodzielnie skrótów M/K,
procentów ani jednostek podanych przez grę.

Kraj obejmuje widoczne pary, między innymi stolicę, prestiż, stabilność,
prawomocność, kulturę, religię, języki, antagonizm, projekcję siły,
przyjęte/aktywne instytucje oraz liczniki wartości społecznych, praw
i reform. Opcjonalne pole zakonu rycerskiego nie staje się sztucznym
placeholderem. 14 par jest wynikiem tej próbki, a nie stałą liczbą pól
każdego kraju. Zawartość łączy publiczną nazwę kategorii z publicznym
licznikiem tej samej kategorii; nie rozwija ani nie odczytuje jej
ukrytych potomków automatycznie.

Scalanie nie polega na sąsiedztwie dwóch napisów. Czytnik wiąże dokładne
ścieżki potwierdzone zasobem i pomiarem, właściwy schema rodzica,
liczbę dzieci oraz obie tożsamości TEXT. Para przechowuje także osobną
tożsamość podpisu. Odczyt bieżącej pozycji sprawdza ścieżkę i przodków
obu TEXT, ponownie odczytuje oba teksty i porównuje je z dokumentem.
Zmiana podpisu, wartości, kraju, strony lub layoutu nie daje prawa
do wypowiedzenia starej pary. Strzałka nie wymaga ponownego odczytu
całego poddrzewa strony.

Dynamiczne liczniki Podsumowania, których nazwy występują jedynie
w tooltipach, pozostają pominięte.16 to liczba pominiętych pól w tej
próbce, nie sztywne ograniczenie kodu. Dyplomacja ma analogiczny brak
publicznych podpisów części relacji; komunikat o ograniczeniu jest
własną informacją dostępności, a nie tekstem pobranym z tooltipu.

## Pełny publiczny TEXT i krótkie nazwy

Czytnik pobiera rzeczywisty PdxString16 pola TEXT+0x3C8, z ograniczonym
odczytem całej reprezentacji, sprawdzeniem stabilności i pełnym
dekodowaniem UTF-8. Nie pobiera wycinka obrazu ani nie ucina napisu
do szerokości okna mowy. Po oczyszczeniu tekst wielowierszowy jest
dzielony na fragmenty do 1800 WCHAR, z zachowaniem akapitów i par UTF-16.
Nie poprzedza kolejnych fragmentów słowem „Tekst”.

To nie jest gwarancja pełnego brzmienia każdego getterowego źródła gry.
W nagłówku nazwa władcy pochodzi z **Character.GetNameToFit(29, yes)**;
ograniczenie 29 wynika z GUI. Nie zastąpiono tego pola niepotwierdzonym
getterem pełnej nazwy.

„Grec” w zmierzonym polu kultury ma cztery znaki już w rawTEXT. Polska
lokalizacja `cultural_and_languages_l_polish.yml` zawiera literal
`greek_culture: "Grec"` w linii 55 oraz `greek_language: "Grec"`
w linii 553. Zgodność zasobu i próbki nie wskazuje na ucięcie przez parser.
Nie zgadujemy końcówki słowa ani nie modyfikujemy lokalizacji gry.

## Parser widocznej treści i odmowa pojedynczej pozycji

Parser działa dopiero po świeżym typed proof publicznego panelu.
Usuwa wyłącznie potwierdzone style i metadane otaczające już widoczną
treść, z dopasowanymi resetami i kontrolą zagnieżdżenia. Nazwa znacznika
TOOLTIP w rawTEXT nie oznacza odczytu treści hover: zachowywane jest
publiczne body tego samego TEXT, bez pobierania wskazanego obiektu.

Opis PID20748 potwierdził U+0015L ze spacją bez średnika oraz typowane
odnośniki COUNTRY/LOCATION z liczbą i REGION/AREA/GOVERNMENT_REFORM/
PROVINCE_DEFINITION z kluczem. Zawartość potwierdziła dodatkowo
CULTUREGROUP i GOVTYPE z kluczem. Liczba zamiast wymaganego klucza,
nieznany typ, niezgodne resety i niepełny UTF-16 nadal powodują odmowę.
Limit pozostaje równy 4096 WCHAR i 32 poziomom znaczników.

Jedyny dodany wyjątek dekoracyjny to dokładne `nobles_estate!` wewnątrz
zmierzonej domkniętej pary ESTATE,nobles_estate → L. Ikona jest pomijana
wyłącznie przed niepustą widoczną etykietą i jej dwoma resetami; etykieta
pozostaje. Nie ma ogólnego pomijania nieznanych ikon. Wcześniejsza,
zasobowo powiązana ikona power nadal ma podpis „Wpływy stanowe”.

Nieodczytana pozycja otrzymuje zrozumiały komunikat. Nie zatruwa całego
dokumentu, nie blokuje Góra/Dół ani Tab/Shift+Tab, a następna pozycja
ponownie ustala własną czytelność. Nieodczytany podpis zakładki lub
przycisku nie dopuszcza Entera. Odmowa tekstu nie wykonuje callbacku
i nie służy obchodzeniu zasłonięcia albo stanu disabled.

## Zmierzony czas drzewa w PID20748

Źródła czasu to własne logi:
[activation PID20748](../build/reports/social-profile-activation-20748-20261004-005754.txt)
i [menu-discovery PID20748](../build/reports/social-profile-menu-discovery-20748-20261004-005754.txt).
Wszystkie poniższe znaczniki są UTC.

| Zdarzenie | Czas lub wynik |
| --- | --- |
| LIST token4, wynik7 — pełne zdarzenie przycisku wykonane | 00:28:21.641Z |
| Świeże potwierdzenie otwarcia listy | 00:28:21.700Z, **59 ms** po wyniku LIST |
| Pierwszy udany READ id107, token5 | 00:28:21.873Z, `age_ms=62` |
| Ostatni udany READ id107, token466 | 00:29:03.307Z, `age_ms=47` |
| Odstęp pierwszy–ostatni READ | **41,434 s** |
| Od potwierdzenia listy do ostatniego READ | **41,607 s** |
| Zakres numerów żądań READ | token5–466: **462 żądania**, źródło **1714 krajów** |

Średnio przypada około 3,71 kraju na żądanie i 89,9 ms między wynikami
w tym przedziale. Log zapisuje tylko pierwszy i końcowy udany READ,
a błędy i inne akcje osobno. Wyliczenie liczby żądań korzysta z ciągłego
zakresu tokenów bez innej akcji pośrodku; log nie podaje czasu każdej
partii ani liczby ukończonych krajów każdej z nich.

**41,434 s jest odstępem wyników READ, nie zmierzonym czasem gotowego
drzewa ani odsłuchu NVDA.** W tej wersji nie było osobnego znacznika
udanej końcowej konstrukcji drzewa. `age_ms` obejmuje drogę od wysłania
żądania do końca aktora: kolejkę, walidację i formatowanie; nie mierzy
samego native formattera. Końcowy finish ponownie sprawdza pełne
member/geography i buduje własne grupy poza tym odstępem.

Pierwszy READ nastąpił 173 ms po ACK listy. Początkowe pobranie źródła
mieści się w tym przedziale razem z przygotowaniem i pierwszą partią;
brak osobnego pomiaru jego kosztu. Główny odstęp około 41 s pojawia się później
w pipeline wielu partii. Nie można rozdzielić dokładnych udziałów
source/GUI proof, geografii, nazw, transportu i workera z obecnego logu.
Nie należy też używać okresu ciszy NVDA jako zegara. Starsza obserwacja
około 27 s dotyczyła części wcześniejszej sesji i nie zastępuje tego wyniku.

## Przygotowane przyspieszenie i pomiar następnej wersji

Zachowano limit **16 krajów** w partii i oddawanie HWND między krajami
po **25 ms**. Nie jest to twardy limit czasu formattera, którego nie da
się wywłaszczyć. Reuse nazw kontynentu/podkontynentu pozostaje wyłącznie
w jednym synchronicznym batchu, po świeżym member/geography i przy
identycznym modelu, VT oraz metadata DB. Nie dodano cache nazw między
partiami, sesjami ani językami.

Przygotowano trzy konkretne zmiany:

1. **Event wake dla ukończonego READ.** Aktor najpierw publikuje własny
   wynik ACT_DONE, potem sygnalizuje event. Worker oczekuje na niego
   wyłącznie podczas `building && pending`, z ograniczonym fallbackiem 10 ms;
   DONE wraca od razu. Sam wake nie jest ACK: wynik odbiera nadal
   `poll_ok_activation`, z niezmienioną własnością mailboxa i serialem.
   Nie wywołuje formattera ani akcji ponownie. Gałąź pending już wcześniej
   wracała przed pełnym snapshotem; nie przedstawiamy jej jako nowej
   optymalizacji grafu w oczekiwaniu.
2. **Ograniczone odczyty 20/24 bajtów.** Country member pobiera razem
   dokładnie primary VT, secondary VT i pełny DWORD reference — 20 bajtów.
   Sąsiednie pola nie są czytane. Nagłówek źródła pobiera razem array,
   capacity metadata, count i allocator —24 bajty od+0x3F8 — i porównuje
   drugi pełny odczyt. Nie dodano paddingu, payloadów ani założenia
   `capacity >= count`. Wszystkie dotychczasowe porównania pozostały.
3. **Liczbowe begin/complete.** `build_started` jest zapisywane przed
   alokacją i pobraniem źródła. Znacznik `map_tree_build_begin` pojawia się
   po poprawnym load. Udany finish zapisuje jednorazowo
   `map_tree_build_complete elapsed_ms/batches/countries`, dopiero po
   pełnej walidacji i budowie drzewa. Pozwoli to odróżnić początek
   przygotowania od samego odstępu READ. Log nie zawiera nazw krajów,
   treści panelu ani prywatnych danych.

Pozostały świeże bramki typed model/source/supplied sort, pełnego ref,
geografii, fokusu, pauzy/generation, modalności i HWND. Strzałki nadal
używają cache prezentacji i wąskiego sprawdzenia bieżącego wpisu.
Nie otwieramy listy ani nie wybieramy kraju automatycznie podczas
ładowania; samo przygotowanie drzewa nie zmienia wyboru lub kampanii.

**Zysk nowych zmian nie został zmierzony.** Nie deklarujemy skrócenia
41,434 s do konkretnej wartości, pełnej obsługi wszystkich krajów lub
poprawnego odsłuchu na podstawie fixtures.

## Zakończone testy i instalacja

Core i MapProductionProbe skompilowano z Werror; CountryPanelProbe także
z Werror. Celowane fixtures bez EU5/nativecallback/NVDA: parser413,
panel195, workspace269, source288, UI226, transport1476 — **2867 PASS**.
Pierwszy source test nie przechwytywał odczytów przy pierwszym include
przez graf Core. Poprawiono seam testowy, zachowano oczekiwane8/4 odczyty
bloków i powtórzono wyłącznie nieudany source. Poprawnych zakresów nie
powtarzano. Review nie znalazł blokera; fixture eventu nie obejmuje
rzeczywistego równoczesnego callbacku podczas niezerowego Wait.

Końcowy Core **5FC7868CE847F55BF809E2FA264B1AADC82FB37B2F0875AD722B660E9BE300F8**,
zachowany `build/EU5AccessCore.5FC7-country-content-tree-wake.dll`.
Świeże zeroEU5 i CheckOnly exactEXE/manifest4 przeszły; updater ponownie
sprawdził brak gry przed copy i wymienił tylko własny Core. Kopia E816
oraz jego manifestu w `build/inprocess-backups/20261004-030728-264/`
została sprawdzona po wymianie. Launcher pin5FC7/CheckOnly PASS.
Pozostałe trzy pliki, proxy2s/60s narrow, SI_INPUT_ACTIONS_ENABLED=0,
brak OCR/paneli aktualności/stałego pomocnika pozostały bez zmiany.

Po nowej jednorazowej terminalowej zgodzie **bez prefix** uruchomiono
jedną próbę: **PID38524/creation134355497256777248**, start
2026-10-04 **01:08:45.6777248 UTC**. Próba dotyczy treści i czasu drzewa;
nie rozpoczęto kampanii ani nie wybrano kraju przez asystenta.
Użytkownik zgłosił, że drzewo nadal przygotowuje się powoli, zapytał o
liczniki Zawartości i błędną odmianę nazw w Opisie. Wyniki uzupełniające
opisano poniżej; nie ma ogólnego potwierdzenia odsłuchowego wszystkich pól.

## Uzupełnienie próby5FC7: Kraj, lokalizacja i czas

Ponowiono bounded publiczny RPM w tej samej sesji PID38524 po przełączeniu
przez użytkownika na Kraj. Świeży EXE i installedCore5FC7 są zgodne.
Raport `build/reports/country-panel-current-38524-20261004.txt`:
map/source/layout1, wybrany Bizancjum/fullrefCB/source_index9,
źródło1714, native_page4/selected_tab2,287nodes,25items/header11,
double_stable1. **Wszystkie25 PUBLIC_SPEECH current1**, końcowe stable1,
native_calls0/heap_scan0/private_payloads0. Stolica Kōnstantinoúpolis,
prestiż20, stabilność-45.13, prawomocność11.68%, instytucje2/3 i pozostałe
pary mają świeże podpisy. To wynik techniczny publicznego czytnika,
nie osobne potwierdzenie odsłuchowe każdej pozycji.

Dokładny błąd „Osmańskiekie” ma źródło w polskiej lokalizacji:
`country_history_l_polish.yml:6`, country_history_BYZ,
`Imperium #L [GetCountry('TUR').GetAdjective]kie#!`;
`country_names_l_polish.yml:1887`, TUR_ADJ=`Osmańskie`.
Już wcześniejszy rawTEXT PID20748 zawiera pełną nazwę w odnośniku oraz
zwykłe `kie` po jego zamknięciu. Parser zachowuje oba fragmenty i usuwa
jedynie markery. Analogiczny suffix dotyczy Bizantyjskie+kie.
Nie zmieniono lokalizacji ani nie dodano heurystycznego wycinania słów.

Zawartość nie jest ograniczona do informacji z tooltipów. W zmierzonej
próbce kategorie były zwinięte, dlatego czytnik prezentował nazwę i liczbę
powiązanych wpisów, np. Kraj osiadły8. Definicja `multiplayer_lobby.gui`
2913/2924/2940/2946–47 przewiduje pełny callback
`GameLobby.Vars.SetOrToggle('category', UniqueContentCategory.GetName)`;
HasValue steruje widocznością listy `GetUniqueContentItems`.
Jej karty mają publiczne TEXT `UniqueContentItem.GetName`970 oraz GetLink976.
Pełniejsze informacje części ikon/epok/praw pozostają w tooltipach.
To kontrakt zasobowy, nie dowód bieżącego otwarcia każdej listy. W5FC7
nie dodano aktywacji kategorii ani odczytu schowanych potomków.

Nowy log `social-profile-activation-38524-20261004-012705.txt`:
READtoken5 o01:15:08.370UTC → token462 o01:15:48.701UTC,
**458 partii/1714 krajów**, first→last **40,331s**.
`map_tree_build_complete elapsed_ms=40547 batches=458 countries=1714`
mierzy pełne przygotowanie **40,547s**, do końca walidacji/budowy,
przed wywołaniem mowy. LastREAD→complete70ms; load/alokacje przedbegin40ms.
Porównywalny first→last w E816 wynosił41,434s: różnica1,103s/2,66%.
To dwie sesje, więc nie izoluje wpływu eventu od RPM/scheduler/obciążenia.
Ocena użytkownika pozostaje: powoli. Nie przedstawiać tej niewielkiej
różnicy jako znaczącego przyspieszenia pierwszej użytecznej nawigacji.

Cache drzewa między obszarami już działa. Sam preload źródła dotyczyłby
około40ms początku i nie rozwiązuje40s pipeline. Dalsza diagnoza wymaga
agregatów czasu proof/kolejka HWND/geografia/formattery/worker gap.
Największy potencjał ma osobna zmiana prezentacji: pełne źródło/geografia
i liczniki, a nazwy krajów dopiero dla świadomie rozwijanej grupy.
Obecny tree_update wymaga wszystkich nazw; nie jest to gotowa funkcja
ani pozwolenie na pomijanie dowodów aktualności nazw.

Nie zmieniono kodu ani DLL w tym uzupełnieniu, nie uruchamiano testów
po samych odczytach i dokumentacji. EU5 pozostaje w tej samej sesji.
