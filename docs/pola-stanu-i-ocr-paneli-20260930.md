# Pole stanu GUI i próbny OCR paneli — 30 września 2026

## Zakres i pochodzenie

Użytkownik polecił znaleźć sposób wyprowadzenia reguły zamiast kolejnych sygnatur oraz dodać eksperymentalny OCR tekstu trzech paneli. To zmienia wcześniejszy wybór samych nazw paneli bez OCR. Enter nadal nie jest przechwytywany i niczego nie aktywuje. Badany EXE ponownie sprawdzono w bieżącej instalacji: `C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe`, 142 660 216 B, FileVersion 1.0, SHA-256 `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`.

Analiza była statyczna, przy zamkniętej grze, za pomocą lokalnego Capstone. Własny [skrypt](../tools/survey_gui_flags.py) czyta PE i tablicę `.pdata`, sprawdza dokładny hash i ogląda metody czterech vtable. Nie uruchamia funkcji gry i nie kopiuje EXE. Miejsca bez wiarygodnej granicy instrukcji są pomijane; jawne `--region` wymaga granicy ustalonej przez badacza. Nie przeprowadzono udanej dekompilacji Ghidrą. [Raport wybranych instrukcji](../build/reports/gui-flags-evidence-20260930.txt).

## Co udało się wyprowadzić

Konstruktor `CPdxGuiWidget` pod RVA `0x30DB3C0` ustawia vtable `0x6566B50`. Instrukcja `0x30DB46E` wpisuje **16 bitów** `0x4020` pod `+0xD8`. Instrukcja `0x30DB459` zeruje **dolne cztery bity** `+0xDA`, zachowując górną połowę tego bajtu. Następnie inicjalizowane jest osobne pole pod `+0xDC`. Bajt `+0xDB` nie jest inicjalizowany jako flaga przez ten konstruktor. Metody GUI używają oddzielnych bajtów: `+0xD8`, `+0xD9` oraz bitów 0–3 `+0xDA`. To wskazuje na 20-bitowe pole flag oraz 12 bitów dopełnienia w dotychczasowym czterobajtowym odczycie.

Setter RVA `0x30DCEA0` zapisuje bit `0x10` w `+0xD8` jako odwrotność parametru i uwzględnia flagę `0x08` u rodzica. RVA `0x3102E50` wylicza i zapisuje flagę `0x08`, emituje zdarzenia 9/10 i propaguje zmianę; ścieżka renderowania RVA `0x31BE5B0` również sprawdza `+0xD8 & 8`. Potwierdza to, że nie jest potrzebne porównywanie całego 32-bitowego słowa. Nie dowodzi samodzielnie widoczności na ekranie, alpha, zasłonięcia ani gotowości aktywacji.

Wszystkie siedem wcześniej akceptowanych, niezależnie skorelowanych par menu po normalizacji `raw & 0x000FFFFF` daje **`settings=0x4018`, `achievements=0x24018`**. Przykładowo `0xFF604018`, `0xFF004018` i `0x00004018` mają identyczne 20 bitów flag; podobnie `0x81A24018`, `0xC1724018` i `0x00024018`. Zmienność 12 pozostałych bitów wyjaśnia dotychczasową potrzebę dopisywania wariantów. Jest to wyprowadzenie wspólnej reguły dla ustalonego kontekstu menu, **nie wyliczenie wszystkich stanów dowolnego okna gry**.

`read_menu` porównuje teraz tę jedną dokładną parę 20-bitowych wartości oraz jej stabilność między odczytami. Nadal wymagane są właściwe vtable, podpisy, wzajemne podłączenia, korzeń, kompletna tożsamość kontrolek oraz puste kontenery dialogów. Dowolna zmiana rzeczywistego bitu flag nadal blokuje kontekst; nie wprowadzono reguły „sam bit widoczności wystarcza”. Surowe 32 bity pozostają w diagnostyce. Klasyfikatora ładowania nie zmieniono.

## OCR wewnątrz DLL

Własne `native/panel_ocr.inc` korzysta przez ABI z systemowego [Windows.Media.Ocr](https://learn.microsoft.com/en-us/uwp/api/windows.media.ocr.ocrengine.recognizeasync), `Buffer` i `SoftwareBitmap`; deklaracje sprawdzono w pierwotnych metadanych Microsoft: [OCR](https://github.com/microsoft/windows-rs/blob/master/crates/libs/windows/src/Windows/Media/Ocr/mod.rs), [Imaging](https://github.com/microsoft/windows-rs/blob/master/crates/libs/windows/src/Windows/Graphics/Imaging/mod.rs), [Streams](https://github.com/microsoft/windows-rs/blob/master/crates/libs/windows/src/Windows/Storage/Streams/mod.rs). Nie pobierano silnika ani języków. Używany jest dostępny język profilu Windows; brak obsługi zgłaszany jest mową. Zwykła dostępność nadal nie wymaga zewnętrznego procesu ani dodatku NVDA.

OCR rozpoczyna się dopiero po wybraniu panelu strzałkami/Home/End. Osobny wątek wewnątrz EU5 powstaje przy pierwszym takim wyborze. Początkowa lista i tester nie czekają na OCR. Każde żądanie ma własną, niezmienną kopię danych GUI i identyfikator; zmiana pozycji, pauza, utrata fokusu, zmiana kontekstu lub zatrzymanie rdzenia unieważniają wynik. Wątek ponownie czyta kontekst i strukturę paneli przed oraz po rozpoznaniu. Wynik nie jest zapisywany jako trwała etykieta ani przechowywany między wyborami. Przed późniejszą mową ponownie sprawdzany jest bieżący kontekst, wybór i kolejka klawiszy. Wynik OCR nie ma pierwszeństwa przed oczekującą nawigacją.

Prototyp używa trzech obszarów z niezależnie potwierdzonego [pełnego obrazu 3200×2000](../build/reports/eu5-whole-window-44656-134352059658864027-20260930-014713-079.png). Przy innym rozmiarze odmawia OCR. Nie są to współrzędne aktywacji ani dowód powiązania pikseli z kontrolką. Zmiana skali GUI przy tej samej rozdzielczości również może rozminąć obraz z obszarem: wynik jest jawnie **OCR obszaru**, a nie pewnym tekstem kontrolki. Capture stosuje DPI-aware `BitBlt`, wymaga fokusu własnego okna i całego obszaru w granicach ekranu. Nie zapisuje zrzutów ani nie czyta innych aplikacji w zwykłej obsłudze.

Przechwyt przed i po OCR musi mieć identyczne piksele; zmiana karuzeli/animiacji lub innego fragmentu obszaru odrzuca wynik i prosi o ponowny wybór. Rozpoznawanie ma 8-sekundowy limit oczekiwania na operację asynchroniczną; limit nie przerywa wymuszająco systemowych wywołań COM. Obraz ograniczono do 1600×800, a tekst do 1024 znaków z jawnym komunikatem o obcięciu. Wynik mówi „Wynik OCR, może zawierać błędy”. Nie tłumaczy tekstów i nie interpretuje ich jako nazw aktywowalnych przycisków.

## Sprawdzenia, instalacja i granice

Pierwszy przebieg wykrył nieaktualne oczekiwanie testu prezentacji panelu; przywrócono dotychczasowe określenie nieustalonej widoczności/zawartości i dodano opis eksperymentu. Końcowy `build-inprocess.ps1 -SelfTest` zaliczył siedem eksportów, **507** sprawdzeń nawigacji/kontekstu, 14 korzeni i 6 struktury paneli. Dodatkowe 64 próby bitowe potwierdziły: każda pojedyncza zmiana bitów 0–19 w którymkolwiek oknie blokuje menu; zmiany bitów 20–31 nie zmieniają wyniku.

Ten sam przebieg uruchomił rzeczywisty systemowy OCR na trzech wycinkach zapisanego PNG, bez EU5 i bez NVDA; sprawdzono także odmowę dla innego rozmiaru i anulowanie przed inicjalizacją. [Raport](../build/reports/panel-ocr-selftest.txt):

- Główny: `EUR?PAV -UNIVERSALIS VIEW ROADMAP`.
- Dodatkowy 1: `THE GRAND VOYAGE DISCORD 22 SEPTEMBER CEST`.
- Dodatkowy 2: `.4 AVAILABLE NOW`.

Wyniki pokazują błędy i pominięcia, w tym brak „Learn more”. To nie jest obietnica pełnego tekstu każdego panelu ani potwierdzenie mowy w grze. Nie wykonano pomiaru szybkości od widocznej klatki.

Po ponownym sprawdzeniu EXE, czterech własnych plików, manifestu i braku procesu EU5 zainstalowano tylko `EU5AccessCore.dll`. SHA-256 buildu i instalacji: `9DF00C511517F4E6CF2153936B80F8D1EE73D381CD43DD797C2CD85B3A59E0A6`. [Kopia poprzedniej DLL i manifestu](../build/inprocess-backups/20260930-230526-738/); wycofanie po zamknięciu gry przez `Update-InProcessCore.ps1 -CorePath` wskazujące tę DLL. Bez zmiany konfiguracji gry.

**Następny krok:** pojedyncza próba po osobnej zgodzie terminalowej: odczyt testera → Escape → powrót listy; na menu `End`, dwa razy `Góra` wybiera ostatni panel, po czym należy zaczekać na wynik OCR. Kolejne `Góra` wybierają dwa pozostałe. Szybkie opuszczenie panelu powinno anulować jego spóźniony wynik. Ocena użytkownika z NVDA jest oddzielna od powyższych testów.

## Rozpoczęta próba w grze

Po odrębnej jednorazowej zgodzie terminalowej uruchomiono EU5 PID `41992`, start `21:12:22 UTC` (23:12:22 lokalnie). Własny `menu-discovery-41992.txt` potwierdził tester o `21:13:18.532`, po pełnym skanie 12 734 ms i 3 141 185 536 bajtów, zatem ta próba **nie użyła szybkiego korzenia dla testera**. Po zamknięciu testera `tester_context_lost` o `21:13:21.630` i `tester_cache_menu_confirmed` o `21:13:21.744` wskazują szybki powrót menu z zachowanej struktury, bez nowego pełnego skanu. Surowa para była zwykła `0x4018/0x24018`, więc ta sesja nie sprawdza nowej kombinacji dopełnienia.

Odczytany następnie `inprocess-core.txt` zawierał `Panel aktualności 1. Wynik OCR, może zawierać błędy: EURĐPAV -UNIVERSALIS VIEW ROADMAP`. `say` zapisuje taki komunikat po sukcesie API klienta NVDA; potwierdza to przechwyt i OCR **w DLL w grze**, nie fizyczny odsłuch ani prawidłowość wszystkich rozpoznanych znaków. **Użytkownik odpowiedział: „Lista wróciła, panele są odczytywane”.** Potwierdza to odsłuch powrotu listy oraz paneli; nie jest pełną oceną poprawności wszystkich znaków OCR. Nie potwierdzono osobno anulowania ani innych rozmiarów/skali GUI. Gry nie zamknięto automatycznie.

**Następny krok po tej udanej próbie:** wyprowadzić prostokąty paneli z rzeczywistych właściwości GUI, aby zastąpić obecne stałe obszary obrazu. Nie rozpoczynano tego dodatkowego etapu.
