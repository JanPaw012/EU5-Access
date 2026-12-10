# Pomiar zasobów podczas wczytywania mapy — noc 4/5 października 2026

## Zakres i bieżący stan

Próba PID37676/creation134356239718864295, Core164F bez zmian DLL.
Po świeżej jednorazowej zgodzie terminalowej bez prefix uruchomiono EU5
2026-10-04T21:46:11.8864295Z. Użytkownik otworzył wybór dowolnego kraju,
bez rozpoczęcia kampanii i przygotowania drzewa. Potwierdził gotową mapę:
spowolnienie mniejsze niż podczas ładowania, ale nadal widoczne.
Najpierw zachowano dotychczasowe ustawienia. Użytkownik po powrocie do
Grafiki potwierdził świeży odczyt 100% i możliwość edycji. Ustawił 50%, zapisał
ustawienia i ponownie otworzył mapę w tej samej sesji. Potwierdził zauważalnie
mniejsze spowolnienie po wczytaniu mapy. Odczyt publicznej konfiguracji
potwierdził render_scale=0.5, setting_framerate_cap=30 i vsync=false;
lastwrite 2026-10-04T22:00:51.6662144Z. Własny log potwierdził powrót do menu
po Zapisz/Zamknij 22:00:21,022 oraz kolejne NG_ANY 22:00:51,766.
Skala 50% pozostaje zapisana; asystent nie edytował konfiguracji poza grą.

Jednorazowy kolektor PID38832: PDH, GetSystemTimes, GlobalMemoryStatusEx,
liczniki procesu i GetThreadTimes, metadane modułów i adresów startu wątków.
Bez wywołań gry, danych konta, payloadów GUI lub generowania wejścia.
Okres próbkowania około2s, maksymalny czas20min, limit pliku8MiB,
wyjście także po zamknięciu tej samej gry lub stop-markerze.
To ograniczona diagnostyka, nie zależność mechanizmu dostępności.
Pierwszy kolektor zakończył limit 22:05:56,115Z / 570 próbek, tuż po potwierdzeniu
drugiej mapy. Po oddzielnej zgodzie terminalowej uruchomiono tylko końcowy
kolektor PID35172 na 60 s, przywiązany do tej samej creation37676; bez startu gry.
Zakończył 22:07:55,824Z / 30 próbek. Niezależny odczyt po zakończeniu potwierdził
brak obu helperów; EU5 nadal działała. Nie ma stałego procesu diagnostycznego.

Surowe dane: `build/reports/resources-20261004-214554.jsonl` i
`build/reports/resources-20261004-220654.jsonl`.
Statystyki: `resources-37676-baseline-summary.json`,
`resources-37676-map-ready-current-summary.json` i
`resources-37676-loading-and-unmarked-ready-summary.json` oraz końcowe
`resources-37676-map-ready-50-summary.json` w tym samym katalogu.
Oddzielne `resources-37676-graphics-scale-proof.json` zawiera tylko wybrane
publiczne ustawienia, bez pozostałych payloadów konfiguracji.

## Wynik porównania

| Pomiar | Przed startem | Gotowa mapa 100%, bez drzewa | Gotowa mapa 50%, bez drzewa |
| --- | --- | --- | --- |
| Okno UTC |21:45:56,794–21:46:08,926|21:54:10,914–21:55:17,039|22:06:56,574–22:07:55,820|
| Liczba próbek |7|33|30; CPU/wątki 29 po pierwszym braku delty|
| CPU całego systemu, średnio |5,6%|60,0%|23,2%|
| CPU EU5, średnio całego procesora |gra zamknięta|29,7%|8,2%|
| Najbardziej zajęty silnik GPU 3D, system |2,9%|97,2%|72,0%|
| GPU 3D przypisany EU5 |gra zamknięta|73,3%|39,1%|
| Dostępna fizyczna RAM, średnio |14,94 GiB|3,11 GiB|2,03 GiB|
| Working set EU5, średnio |gra zamknięta|10,03 GiB|10,23 GiB|
| Private bytes EU5, średnio |gra zamknięta|10,63 GiB|10,81 GiB|
| Commit całego systemu, limit 44,76 GiB |26,96 GiB|40,67 GiB|41,28 GiB|
| Pages Input/sec, średnio |8,9|688,0|705,0|
| CPU kolektora, średnio całego CPU |0,73% (także inicjalizacja)|0,16%|0,41% (także inicjalizacja)|

W przedziale od callbacku NG_ANY21:47:44,299 do znacznika gotowej mapy
21:54:10 były178 próbek: systemCPU dochodzi do100%, EU5 około całego CPU,
PagesInput maksimum78172/s, dysk read maksimum około305MiB/s.
**To przedział ładowania i części gotowej mapy przed odpowiedzią użytkownika**,
nie dokładny czas ładowania. Znacznik `map_loading` ustawiono jeszcze podczas
startu; nie używać całej tej fazy jako dowodu czasu lub średniej samego loading.
Początek ograniczono logiem pełnego callbacku id92 NG_ANY na HWND14212.

## Interpretacja i ograniczenia

Spowolnienie pokrywa się z wysokim obciążeniem GPU i małą rezerwą RAM.
Pages Input wskazuje doczytywanie stron z dysku, również plików mapowanych;
nie jest samodzielnym dowodem swapowania wyłącznie pagefile lub przyczyny
opóźnień. GPU podaje najbardziej zajęty silnik określonego typu, nie sumę
wszystkich engine. Pamięci współdzielonej GPU nie dodawać ponownie do RAM.
SystemCPU obejmuje też inne aplikacje i sterownik; różnica z EU5 nie jest
wyłącznie kosztem dostępności. Pojedyncze próbki CPU mogą lekko przekraczać100%
z powodu czasu pobrania i kwantyzacji; średnie dłuższych okien są bardziej użyteczne.

W gotowej mapie adresy startu potwierdziły1 wątek VERSION i1 wątek Core,
bez unknown. CPU średnio0,022% i0,069% **jednego** logicznego CPU, podczas gdy
HWND14212 ma96,3% jednego CPU. Główny wątek zawiera zarówno grę, jak i nasze
callbacki, więc pomiar nie oddziela ich kosztu. W pierwszym kolektorze nie
próbkowano ciągle fokusu. W końcowym dodano wyłącznie flagę eu5_foreground,
bez tytułu lub PID innego okna: wszystkie 30 próbek 50% miało 0. Porównanie
100%/50% nie ma pełnej kontroli identycznego fokusu; opiera się również na
ocenie płynności przez użytkownika. Niskiego kosztu workerów nie uogólniać
na aktywną nawigację przy fokusie EU5.
Nie jest to próba kampanii ani porównanie gry z wyłączoną DLL.

## Narzędzia i sprawdzenia

Własne `EU5ResourceCounters.cs`, `Measure-EU5Resources.ps1`,
`Summarize-EU5Resources.ps1` w tools. Dwie krótkie preflighty własnego procesu
sprawdziły ABI PDH, dostępność11 liczników, sumy czasu wątków/procesu oraz
brak wywołań gry. Odczyt ISO dat w summarizerze poprawiono po wykryciu zamiany
miesiąca i dnia przez lokalne formatowanie DateTime w PowerShell; ponowiony
przebieg ograniczonego przedziału potwierdził178 próbek w właściwej dacie.
Po dodaniu flagi fokusu i trybu attach wykonano pojedynczy krótki preflight
własnego procesu: foreground0 / 34 poprawne delty wątków oraz parsing skryptu.
Attach sprawdza PID, creation, pojedynczy proces, ścieżkę i exactEXE przed
odczytem; wrapper końcowy dodatkowo wymaga zakończonego poprzedniego
kolektora, ma usedmarker i max60s. Nie stosuje startu Steam ani gry.

Pierwsze okno zgody wrappera01 nie uruchomiło gry: błąd współdzielenia
redirected stdout zakończył przygotowanie. Kolektor01 zakończony, usedmarker
zachowany. Poprawiony wrapper02 uzyskał oddzielną nową zgodę i wystartował
jedyną EU5. Readiness czyta plik z FileShare.ReadWrite. Nie instalowano DLL
ani nie kompilowano ponownie niezmienionego rdzenia.

## Wniosek i następny krok

Ta próba wspiera pozostawienie 50%: spadło obciążenie renderowania i CPU,
a użytkownik potwierdził poprawę. RAM nie poprawiła się; nie przypisywać jej
spadku samej skali bez kontroli innych procesów i powtórnego wczytania świata.
To sekwencyjne porównanie w jednej sesji, z ciepłym drugim wczytywaniem,
bez kampanii, próby DLL-off i kompletnej kontroli fokusu w pierwszym oknie.
Nie dowodzi lżejszego loading lub wygodnej wydajności późniejszej rozgrywki.

Jeden następny krok: krótki pomiar przy 50%, potwierdzonym fokusie EU5
i nawigacji w drzewie/zakładkach, aby ustalić rzeczywisty koszt workerów
i opóźnienia dostępności. Nie zmieniać DLL na podstawie samej statycznej
liczby odczytów. Każdy ewentualny nowy start gry wymaga osobnej zgody.
