# Wcześniejszy start odczytu testera — 1 października 2026

## Cel i zmiana

Użytkownik polecił wykonać próbę skrócenia wykrycia testera. Poprzedni pomiar PID 35956 wykazał około 8,4–9,5 s między pojawieniem się testera a jego rozpoznaniem, przy stałej pauzie 15 s proxy. [Pochodzenie i granice poprzedniego wyniku](szybsze-ponawianie-korzeni-20261001.md).

W aktywnym `native/version_proxy_passive.c` pauza przed LoadLibrary własnego rdzenia wynosi teraz 2 s. Pasywne proxy nadal wyłącznie przekazuje VERSION API. Worker powstaje po zwykłym wywołaniu API, poza DllMain, a rdzeń działa w procesie gry. Nie zmieniono funkcji forwardingu ani nie dodano zewnętrznego procesu dostępności.

Rdzeń może wcześniej sprawdzić hash EXE, przygotować klienta NVDA i wąsko odczytywać korzenie. W pierwszym wariancie przez 15 s od wejścia do rdzenia zabronione były oba szerokie wyszukiwania: odkrywanie GUI oraz diagnostyczny skan ładowania. Termin próby samych korzeni to późniejszy z `teraz+10 s` i końca okresu startowego. To rozdziela wczesny lekki odczyt od dużego obciążenia skanu. Nie oznacza zerowego kosztu: kontrola EXE i przygotowanie klienta nadal kosztują czas. Po pierwszym pomiarze okres początkowy wydłużono do **60 s**, zgodnie z diagnozą poniżej; po utracie kontekstu po upływie tego okresu pozostaje ponawianie 10 s.

Nie zmieniono bramek tożsamości, dialogów, 20-bitowej pary flag, klasyfikacji ładowania ani ostrożnego opisu widoczności/aktywności. Menu wymaga dwóch korzeni, dialog może mieć jeden lub dwa. Enter, OCR DLL i panele aktualności pozostają wyłączone.

## Pomiar i techniczne sprawdzenie

Nowy `startup-PID.txt` zapisuje UTC i czas od żądania workera dla `worker_started`, `core_load_begin`, `core_loaded`, `core_run_begin` oraz końca rdzenia. Log jest ograniczony liczbą tych etapów, błędy zapisu nie blokują startu; operacje plikowe są tylko w workerze. W istniejącym `menu-discovery-PID.txt` dodano `core_entry` i `core_initialized`, by rozdzielić pauzę od kontroli EXE/NVDA i odkrywania GUI. Znaczniki nie są pomiarem fizycznego dźwięku.

Jeden ukończony `build-inprocess.ps1 -SelfTest`: PASS 7 eksportów i systemowy VERSION API, aktywny proxy, 504 sprawdzenia nawigacji/kontekstu, 19 korzeni. Próba aktywnego proxy działa w osobnym katalogu z nieszkodliwą DLL zastępczą: samo LoadLibrary nie uruchamia rdzenia, kolejne wywołania VERSION API uruchamiają go raz po 2062 ms, a wywołania po zakończeniu nie uruchamiają kolejnej instancji. Testowa LOCALAPPDATA jest ustawiona tylko w procesie testu, więc nie zmienia logów użytkownika. Nie uruchamia EU5 ani NVDA. Raport: `build/reports/inprocess-proxy-start-selftest.txt`.

Pierwsza kompilacja w sandboxie zatrzymała się na braku uprawnień cache Zig, przed wykonaniem testów. Właściwy przebieg ponowiono z eskalacją; nie była to poprawka kodu po nieudanym teście. Skrypt aktualizacji przeszedł odczyt składni. Rozszerzono go o opcjonalny `-ProxyPath`: kontroluje komplet manifestu, kopiuje oba stare własne pliki do kopii i przy błędzie przywraca pliki oraz manifest. Bez parametru nadal wymienia wyłącznie rdzeń.

Build: Core `86A25962388AE3813A616A882C8407CC0534DB506A22221D29410A1D550F8F27`, Proxy `3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554`. Nie należy mylić testowego zastępczego Core z produkcyjnym `build/EU5AccessCore.dll`.

## Pierwsza instalacja i próba — PID 44492

Ponownie odczytano instalację `C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries`: EXE ma 142 660 216 B, FileVersion 1.0, SHA-256 `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`. Po zwykłym zamknięciu PID 35956 kontrola skryptu potwierdziła EXE i cztery własne pliki. Wymieniono własne Core i Proxy na opisane hashe, z kopią obu poprzednich DLL i manifestu w `build/inprocess-backups/20261001-003330-811/`. Kontroler i licencja pozostały niezmienione.

Po świeżej jednorazowej zgodzie terminalowej, bez prefiksu, `tools/Start-EU5EarlyCoreTrial.ps1` uruchomił grę przez Steam. PID 44492 wystartował o `2026-09-30T22:47:13.8653037Z`, czyli 1 października o **00:47:13 czasu lokalnego**. Przechwyt zakończył się sam po 120 s, zapisując 112 klatek pełnego klienta 3200×2000 w 119 próbkach. [Manifest](../build/reports/eu5-frames-44492-134352820338653037-20260930-224713-978/frames.tsv), [stdout](../build/reports/early-core-capture-20260930-224711-985.out.txt), logi `%LOCALAPPDATA%\EU5Access\startup-44492.txt` i `menu-discovery-44492.txt`.

| Etap | UTC 30 września | Wynik |
| --- | --- | --- |
| Żądanie workera / rozpoczęcie jego pracy | 22:47:14.570 | 0,7 s po starcie procesu. |
| LoadLibrary / wejście do rdzenia | 22:47:16.571 / 16.574 | Około 2,7 s po starcie, zamiast poprzednich około 15,8 s. |
| Rdzeń przygotowany / odczyt korzeni | 22:47:16.702 / 16.711 | Przygotowanie 125 ms. |
| Pierwszy szeroki skan | 22:47:31.793–41.075 | 9,281 s i 2 626 019 328 B; jeszcze bez menu/testera. |
| Drugi szeroki skan, po sondzie panelu | 22:47:42.559–54.907 | 12,343 s i 4 385 972 224 B; potwierdził tester. |
| Klatka 033 | 22:47:47.405–47.505 | Nadal oddzielny ekran wczytywania 100%. |
| Klatka 034 | 22:47:48.460–48.752 | Menu i pasek, jeszcze bez testera. |
| Klatka 035 | 22:47:49.481–49.553 | Tester widoczny; szeroki skan nadal trwa. |
| Utrata testera / menu z cache | 22:47:56.024 / 56.128 | Około 104 ms, komplet 10 etykiet, bez nowego skanu. Klatka 042 potwierdza zamknięcie. |

Rozpoznanie testera nastąpiło około **5,4–6,5 s po pojawieniu się na obrazie**. Czasy nie mierzą fizycznego dźwięku NVDA. Użytkownik potwierdził odczyt testera, powrót menu i strzałki; zmianę szybkości ocenił jako nieodczuwalną. To nie kontrolowane A/B; samo menu w tej sesji pojawiło się znacznie później niż w PID 35956. Nie przypisujemy całego czasu ładowania zmianie DLL.

Jednosekundowa, odczytowa sonda tej samej uruchomionej gry po powrocie menu potwierdziła dwa znane, stabilne korzenie, po 23 dzieci, po jednym pustym kontenerze `_tools_dialog_` i prawidłowe pola tablicy (sloty 2–15 zerowe). [Raport kontekstów](../build/reports/eu5-gui-contexts-44492-134352820338653037-307681781.tsv) i [dialogów](../build/reports/eu5-gui-dialogs-44492-134352820338653037-307681781.tsv). Nie dowodzi to gotowości korzeni podczas wczesnego ekranu wczytywania. Pierwsza próba sondy w sandboxie nie mogła utworzyć snapshotu modułów; ponowiono ją z eskalacją, bez zmiany gry.

## Poprawka po pierwszym wyniku — druga próba zakończona

Przedwczesny koniec wąskiego okresu uruchomił duże skany, które uniemożliwiły ponowienie odczytu korzeni właśnie podczas pojawienia się testera. Hipoteza: dłuższe utrzymanie lekkich prób pozwoli rozpoznać gotowy dialog bez oczekiwania na koniec pełnego skanu. Początkowy okres zmieniono na **60 s od wejścia do rdzenia**, dla obu szerokich wyszukiwań. Pauza proxy pozostaje 2 s. Nie rozszerzono uznawanych stanów ani nie założono, że sam czas potwierdza widoczność. Przy trwale niezgodnej tablicy nowy limit oznacza późniejszy start awaryjnego skanu — do około minuty od rdzenia; to jawny koszt i nie jest gwarancją poprawy.

Jeden przebieg po tej zmianie: PASS 7 eksportów, aktywny proxy z zastępczym rdzeniem po 2047 ms, 504 sprawdzenia nawigacji/kontekstu, 19 korzeni. Nowy Core `85B9304F87EC09CA14A6CB9441575730FBD88DA21128B936D09F132F8AFC2D6E`; Proxy pozostaje `3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554`. Użytkownika poproszono o zamknięcie PID 44492. Przygotowano odrębny launcher `tools/Start-EU5EarlyCoreRetryTrial.ps1` z przypiętym nowym buildem i tym samym ograniczonym przechwytem; jego składnia przeszła kontrolę. Wymaga nowej jednorazowej zgody terminalowej, bez prefiksu.

Po potwierdzeniu zamknięcia PID 44492 i kontroli EXE/manifestu wymieniono tylko Core. Kopia poprzedniego rdzenia i manifestu: `build/inprocess-backups/20261001-010304-491/`. Proxy, Controller i licencja niezmienione. Do ograniczonego przechwytu dodano opcjonalne kopiowanie **tylko dwóch własnych logów danego PID** (`startup` i `menu-discovery`) po końcu 120 s; oryginały nie są zmieniane. Składnia obu skryptów przeszła kontrolę.

Po nowej, oddzielnej zgodzie terminalowej bez prefiksu wystartował PID **21928** o `2026-09-30T23:07:41.3013758Z`, czyli 1 października **01:07:41 lokalnie**. Przechwyt zakończył się sam po 120 s: 104 pełne klatki 3200×2000, 119 próbek, 137 885 206 B. Skopiował oba logi i nie zgłosił błędu. [Wynik przechwytu](../build/reports/early-core-retry-capture-20260930-230739-368.out.txt), [manifest](../build/reports/eu5-frames-21928-134352832613013758-20260930-230741-370/frames.tsv), [log etapów startu](../build/reports/eu5-frames-21928-134352832613013758-20260930-230741-370/startup-21928.txt) i [log odkrywania](../build/reports/eu5-frames-21928-134352832613013758-20260930-230741-370/menu-discovery-21928.txt).

| Etap | UTC 30 września | Wynik |
| --- | --- | --- |
| Worker / wejście do Core | 23:07:41.958 / 43.961 | Około 2,66 s od startu procesu; pauza proxy 2000 ms. |
| Przygotowanie rdzenia / ponawianie korzeni | 23:07:44.065 / 44.067 | Przygotowanie 109 ms, bez szerokiego skanu. |
| Klatka 006 | 23:07:47.497–47.560 | Oddzielny ekran ładowania 15%, jeszcze bez testera. |
| `root_tester_confirmed`, tools=1 | 23:07:47.999 | Pierwsze rozpoznanie przez jeden korzeń, około 6,70 s po starcie procesu. |
| Klatka 007 | 23:07:48.513–48.573 | Tester widoczny na tle menu z ładowaniem. |
| Utrata walidacji / ponowne `root_tester_confirmed`, tools=2 | 23:07:48.911 / 49.013 | Krótka przebudowa snapshotu, tym razem dwa korzenie; nie oznacza jeszcze zamknięcia testera. |
| Końcowe `tester_context_lost` | 23:07:49.521 | Potem tester już nie został ponownie rozpoznany. |
| Klatka 008 | 23:07:49.529–49.616 | Menu bez testera, z aktywnym paskiem; checksum b08d. |
| `root_menu_confirmed` | 23:07:49.629 | Około 108 ms po końcowej utracie testera, komplet 10 etykiet i znana para flag. |

**Wynik techniczny:** rozpoznanie testera mieści się w tym samym około sekundowym przedziale, w którym między klatkami pojawił się na ekranie. Nie ma już wielosekundowego opóźnienia z poprzednich dwóch pomiarów. `scanned_bytes=0`, brak `scan_begin` w całym zachowanym śladzie; i tester, i menu rozpoznano przez korzenie. Sesja po raz pierwszy sprawdziła w grze wąskie ponawianie podczas początku ładowania oraz rozpoznanie testera przy jednym korzeniu. Dołączenie drugiego korzenia unieważniło wcześniejszy snapshot, zgodnie z zabezpieczeniem; ponownie ustalono dialog zamiast używać starych adresów.

**Osobna ocena użytkownika:** „Różnica jest zdecydowalnie odczuwalna, tester pojawił się praktycznie natychmiast, lista powróciła, strzałki działają”. To potwierdza korzyść odsłuchową oraz przejście po Escape i nawigację. Nie badano oddzielnie ponowienia mowy przy krótkiej przebudowie 1→2 korzenie ani innych wariantów sprzętowych/języków.

## Granice i stan końcowy

To jedna udana sesja poprawionego wariantu, nie statystyczny pomiar niezawodności. Różnice czasu ładowania samej gry (około 35 s do testera w PID 44492 i około 7 s tutaj) nie są kontrolowanym A/B: zmiana cache, zasobów i obciążenia może mieć wpływ. Wyniki dowodzą w tej sesji braku szerokiego skanu i szybkiego rozpoznania względem obrazu, nie określonego przyspieszenia całego EU5. Nie znamy dokładnego czasu renderowania między klatkami ani fizycznego początku dźwięku NVDA. Przy niezgodnej tablicy cena dłuższego okresu wąskiego nadal wynosi do około minuty przed skanem awaryjnym.

Zainstalowane pozostają Core `85B9304F87EC09CA14A6CB9441575730FBD88DA21128B936D09F132F8AFC2D6E` i Proxy `3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554`, z opisanymi kopiami. Nie ma potrzeby kolejnego startu w tym etapie. Użytkownikowi przekazano, że pomiar skończył się i może normalnie zamknąć grę; asystent jej nie zamykał. Nie dodano aktywacji, OCR ani paneli.

Jeden następny krok etapu aktywacji: odczytowo powiązać rzeczywisty przycisk OK testera z modelem `ToolDialogButton` i callbackiem oraz ustalić warunki stanu i właściwy wątek wykonania. [Aktualne przekazanie](przekazanie-nowy-czat.md) zawiera znane RVA i ograniczenia. Enter pozostaje wyłączony do przygotowania i sprawdzenia konkretnej bezpiecznej drogi.
