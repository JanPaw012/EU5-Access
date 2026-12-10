# Nawigacja w procesie EU5

Aktualna lista menu z 29 września ma dodatkowo dwie pozycje informacyjne: bieżącą wersję gry i sumę kontrolną. Ich odczyt i ograniczenie dotyczące ładowania opisuje [informacje w menu i pomiar ładowania](informacje-menu-i-ladowanie.md). Historyczne sekcje niżej podają starsze liczby pozycji.

## Skoki Home/End — zainstalowane 29 września 2026

Przy fokusie EU5 i potwierdzonej liście naciśnij i puść Home, aby przejść do jej pierwszej pozycji, albo End, aby przejść do ostatniej. NVDA powinna podać nazwę, typ i numer wybranej pozycji. W zwykłym menu Home prowadzi do „Kontynuuj”, gdy ta pozycja jest dostępna, a End do „Suma kontrolna”, jeśli ta informacja została potwierdzona; w przeciwnym razie do ostatniej dostępnej pozycji. Gdy lista podczas ładowania ma 13 pozycji, Home prowadzi do chwilowego wpisu „Wczytywanie zasobów gry w toku”; po zaniku paska wpis znika i ponowne Home prowadzi do początku bieżącej, krótszej listy. W testerze Home wskazuje pełny komunikat, End podpis jego jedynego przycisku, zwykle „OK”. Skoki nie aktywują elementów; Enter nadal nie jest obsługiwany przez moduł.

Każde naciśnięcie daje jeden skok, bez powtarzania podczas przytrzymania. Na już wybranym krańcu pozostaje ta sama pozycja. Przed mową rdzeń ponownie sprawdza bieżący kontekst i tożsamość elementu; niepewny stan wstrzymuje nawigację. `Ctrl+Shift+F12` wstrzymuje również przechwytywanie Home/End, aby można było ich użyć w wyniku OCR NVDA, a ponowne użycie skrótu wznawia nawigację EU5.

W pierwszej próbie nowej funkcji (PID 35356) użytkownik potwierdził przez OCR czyste menu po ładowaniu, ale lista NVDA nie wróciła. Home/End nie dały się wtedy ocenić. Log odkrywania znalazł 10 przycisków i etykiet, a odczyt kontekstu odrzucał dokładną parę `settings+0xD8=0x4018`, `achievements+0xD8=0xC1724018`. Dopuszczono wyłącznie tę parę, z negatywnymi testami wariantów `0xC1724000` i `0xFF604018/0xC1724018`. Jeden końcowy `build-inprocess.ps1 -SelfTest` zaliczył siedem eksportów proxy i 408 sprawdzeń syntetycznych. Zainstalowana przy zamkniętej grze własna DLL ma SHA-256 `8C52B125092EB381C239E44F1F9D719909D15B972AD37C5B0163992C6D8E2ADE`; kopia poprzedniej DLL i manifestu: `build/inprocess-backups/20260929-061316-579/`. Test nie sprawdza NVDA ani prawdziwego haka.

W ponownej próbie PID 41796 użytkownik zamknął tester wcześnie na podstawie OCR. Podczas czytania wyniku OCR pojawiła się lista 13 elementów z „Wczytywanie zasobów gry w toku” jako pierwszą pozycją; po zakończeniu ładowania wpis zniknął. Automatyczne pierwsze ogłoszenie nie zostało odsłuchane z powodu równoległego OCR. Na gotowym menu End doprowadził do „Suma kontrolna”, a Home do „Kontynuuj”, bez aktywacji. Użytkownik uznał obecność chwilowego wpisu na liście za wystarczającą i nie wymaga kolejnej próby. Skoków Home/End w liście testera ani obsługi tych klawiszy przez NVDA po `Ctrl+Shift+F12` nie oceniono w tej próbie.

## Przełącznik dla wyniku OCR — 29 września 2026

Użytkownik zgłosił, że NVDA tworzy wynik OCR menu, ale strzałki pozostają przejmowane przez nawigację EU5. Rdzeń w procesie gry nie zna trybu OCR czytnika, dlatego dodano jawne wstrzymanie przechwytywania. Przy gotowym menu i fokusie EU5 naciśnij `Ctrl+Shift+F12` przed wywołaniem OCR. Oczekiwany komunikat: „Nawigacja EU5 wstrzymana. Strzałki są dostępne dla NVDA.” Następnie użyj swojego zwykłego polecenia OCR i czytaj wynik strzałkami. Zamknij wynik Escape, wróć do fokusu gry i naciśnij `Ctrl+Shift+F12` ponownie. Oczekiwany komunikat zaczyna się od „Nawigacja EU5 wznowiona.” i zawiera aktualną, zweryfikowaną listę przycisków. Po wznowieniu góra/dół ponownie zmienia wybór warstwy dostępności. Skrót nie aktywuje żadnego przycisku; Enter nadal nie jest obsługiwany przez ten moduł.

Wstrzymanie zeruje kolejkę strzałek i blokuje jej ponowne uzbrojenie aż do wznowienia. Wybrana pozycja zostaje zapamiętana. Przy wznowieniu rdzeń odczytuje kontekst i etykiety ponownie; gdy nie potwierdzi menu, nie przejmuje strzałek ani nie zgaduje pozycji. Naciśnięcie F12 bez kombinacji nie zmienia stanu. Powtórzenia przytrzymanego skrótu nie przełączają go wielokrotnie, a odpowiadające zwolnienie F12 jest pochłaniane nawet po zmianie fokusu. W trakcie wstrzymania nie ma skanu menu w pętli. Obsługa pozostaje wewnątrz `eu5.exe`, bez procesu pomocniczego i zmiany konfiguracji NVDA. Automatyczne wykrywanie wyniku OCR nie zostało dodane.

Test techniczny po zmianie: jeden przebieg `build-inprocess.ps1 -SelfTest`, siedem eksportów proxy i 96 sprawdzeń syntetycznych. Weryfikuje logikę skrótu, kolejkę i przekazywanie strzałek, lecz nie prawdziwy hak, tryb OCR ani odsłuch NVDA. Po sprawdzeniu bieżącego EXE i manifestu zainstalowano tylko własny rdzeń SHA-256 `B2E867F7408F06620A9A4BD33A1ADB9C13134121970A3DAA236229F7BC9D2651`; kopia poprzedniej DLL i manifestu: `build/inprocess-backups/20260929-003436-446/`. EU5 uruchomiono zwyczajnie przez Steam. Użytkownik następnie potwierdził, że skrót działał na każdym etapie próby: wstrzymanie, nawigacja po wyniku OCR i wznowienie listy EU5. Nie porównywano osobno każdej nazwy OCR z etykietą z pamięci.

## Poprawka 0.3.1 po próbie w grze — 29 września 2026

Użytkownik zgłosił brak pozycji mimo gotowego menu. Wczesny pomiar 2799 kandydatów nie zawierał jeszcze menu i był zgodny z opóźnieniem ładowania, lecz następny, przy potwierdzonym menu, odczytał wszystkie 42 przyciski i znane sygnatury okien. Jednorazowy instrument odczytowy powtarzający warunki rdzenia w tym samym PID wykazał prawdziwą przyczynę: dwa obiekty `achievements_window` w całej pamięci, z których tylko jeden jest bezpośrednim dzieckiem tej samej warstwy co `jomini_settings_window`. Globalna liczba dwóch blokowała rdzeń 0.3.

Rdzeń 0.3.1 zbiera kandydatów, następnie wymaga dokładnie jednego `achievements_window` z wzajemnie potwierdzonym połączeniem rodzic–dziecko w warstwie znanego okna Ustawień. Inne instancje o tej samej nazwie poza warstwą nie blokują menu. Dwa obiekty w tej samej warstwie albo brak właściwego nadal powodują odmowę. Nazwa globalna nie jest interpretowana jako bieżąca widoczność.

Raporty diagnostyczne: `build/reports/20260929-current-menu-diagnostic.json` (przed gotowym menu), `20260929-ready-menu-diagnostic.json` (kompletne menu), `20260929-inprocess-live.txt` (dwa okna i odmowa) oraz `20260929-inprocess-live-fixed.txt` (jedno okno w tej warstwie, 10 etykiet, `CONTEXT_MENU`). Jednorazowy instrument `native/inprocess_live_diagnostic.c` nie jest instalowany w grze ani stale uruchamiany. Test syntetyczny po poprawce zaliczył 76 sprawdzeń i siedem eksportów proxy. Po zwykłym zamknięciu EU5 wymieniono tylko rdzeń: SHA-256 `A3CB3D0220C34CED357665EA58EAEDB27F7E3F8692931CA132E4C775EBC3EC4A`; kopia do wycofania: `build/inprocess-backups/20260929-002012-184/`. Po instalacji EU5 uruchomiono przez Steam. Log rdzenia w PID 34560 potwierdził komunikaty „Nowa gra, 2 z 10” oraz „Koniec listy. Wyjdź, 10 z 10”. Użytkownik następnie potwierdził, że po wczytaniu zasobów lista się pojawiła oraz że pierwsza pozycja to „Kontynuuj”, a ostatnia „Wyjdź”. Nazwy pośrednie użytkownik ocenił jako poprawne z zastrzeżeniem „z tego co wiem”. Widoczność i aktywność poszczególnych przycisków pozostają niepotwierdzone.

## Aktualizacja 0.3 — rozszerzona lista z 28 września 2026

Użytkownik potwierdził, że nawigacja góra/dół 0.2 zadziałała w prawdziwej grze. Poniższa sekcja 0.2 pozostaje opisem poprzedniego etapu; bieżąca lista 0.3 została zainstalowana, ale nie miała jeszcze próby odsłuchowej.

Z raportu `20260927-200441-344-menu-buttons.json` pochodzi 10 podpisanych pozycji głównej części menu w kolejności strukturalnej: Kontynuuj (#8), Nowa gra (#10), Wczytaj grę (#11), Hostuj nową grę (#12), Wczytaj i hostuj grę (#13), Dołącz do gry (#14), Osiągnięcia (#19), Ustawienia (#20), Twórcy (#21), Wyjdź (#22). Raport zawiera 42 przyciski; 32 inne pominięto z powodu braku wiarygodnej etykiety albo położenia poza główną listą, np. Stwórz konto/Zaloguj się. Lista nie twierdzi, że wszystkie 10 elementów jest jednocześnie widocznych lub aktywnych.

Rdzeń identyfikuje dziewięć nazwanych obiektów i ich teksty potomne z bieżącej pamięci. „Osiągnięcia” nie ma nazwy obiektu: poza tekstem, typem przycisku i wspólnym `mainmenu_panel` wymaga bezpośredniego poprzedzania `settings_button` w tablicy dzieci tego samego rodzica. Każdy tekst należy do najbliższego przodka będącego przyciskiem, co zapobiega przypisaniu etykiety z zagnieżdżonego przycisku do przycisku nadrzędnego. Zachowane adresy i łańcuchy są ponownie sprawdzane przy mowie i zmianie wyboru. Wczytywane są wyłącznie podpisane pozycje; niepewny opcjonalny wpis jest pomijany. Nowa gra, Ustawienia i Wyjdź pozostają obowiązkowe. Dla każdej wypowiedzi liczba w komunikacie odpowiada rzeczywiście znalezionej liczbie (od 3 do 10). Pominięty przy odkrywaniu wpis pojawi się dopiero po ponownym odkryciu. Wąska pętla sprawdzania działa co około 100 ms; po strzałce nie wykonuje pełnego skanu pamięci.

Po starcie przy fokusie EU5 oczekiwany komunikat to „Lista [liczba] podpisanych przycisków menu z pamięci EU5…”. Jeżeli „Kontynuuj” ma w tym stanie jednoznaczną etykietę, jest pozycją pierwszą; następna strzałka Dół prowadzi do „Nowa gra”. Jeżeli jej brak, lista zaczyna się od „Nowa gra”. Dalsze strzałki Dół przechodzą po kolejnych potwierdzonych pozycjach; Góra wraca, bez zawijania i autorepeat. Każda wypowiedź nadal podaje „Widoczność i aktywność nieustalone”. Enter nie aktywuje. Ostateczną ocenę odsłuchu, pozycji widocznych na ekranie i wygody przejść wykona użytkownik.

Jeden przebieg `build-inprocess.ps1 -SelfTest` przeszedł: siedem eksportów proxy i 70 sprawdzeń syntetycznych 10 etykiet, braku opcjonalnej pozycji, odmowy przy braku obowiązkowej, pośredniego zapisu nazwy/tekstu, relacji dzieci/rodziców, nieznanych sygnatur okien, granic listy i przepuszczenia Entera. Nie testował prawdziwego haka ani NVDA. `Update-InProcessCore.ps1` zachował poprzedni rdzeń oraz manifest w `build/inprocess-backups/20260928-235128-692/` i zainstalował hash rdzenia `213E45F4705DBF8E58B282C5D7039C65D8D757065D4A31E4DF4929068F51B306`. Obserwator i host nie są używane.

## Zakres

Rdzeń `native/eu5access_inprocess.c` pozostaje wewnątrz EU5 po pierwszym odczycie. Wątek proxy wykonuje stałą pętlę; drugi wątek tej samej DLL obsługuje komunikaty haka klawiatury. Nie ma procesu pomocniczego, dodatku NVDA, OCR ani aktywacji gry. Proxy pozostaje bez zmiany kodu.

Lista obejmuje wyłącznie trzy pozycje potwierdzone w historycznych raportach i odsłuchu użytkownika: `single_player_button` — Nowa gra, `settings_button` — Ustawienia, `exit_button` — Wyjdź. Kolejność odpowiada ich kolejności strukturalnej w raporcie `20260927-200441-344-menu-buttons.json` (#10, #20, #22). Nie jest to pełne menu ani ustalona kolejność wizualna. Wybrana pozycja należy do warstwy dostępności; nie zmieniamy fokusu kontrolki EU5.

## Odczyt i cykl życia

- Dokładny SHA-256 EXE pozostaje obowiązkowy. Ponownie sprawdzono 28 września lokalizację `C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe`, hash `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`, FileVersion `1.0` i Steam buildid `24187685` z appmanifest_3450310.acf.
- Skan odkrywania jest ograniczony do 16 GiB; niepełny odczyt bloków lub nadmiar kandydatów odrzuca wynik. Ponawianie tylko przy braku struktury, nie częściej niż 30 sekund po ukończeniu poprzedniej próby, przy fokusie gry. Nie ma dawnego limitu całej sesji 10 minut.
- Po odkryciu wąski odczyt sprawdza trzy vtable przycisków, ich nazwy, rodziców, bezpośrednie teksty potomne i zapamiętane łańcuchy do tego samego `mainmenu_panel`. Każde połączenie sprawdza także tablicę dzieci rodzica (+0xF8, liczba +0x104). Tekst jest czytany z pamięci i dekodowany jako UTF-8; dopuszczono tylko potwierdzone etykiety w języku polskim. Zmiana języka lub etykiety wstrzyma wynik.
- Dwa znane okna są czytane przed i po etykietach. Wyłącznie dokładne `settings=0x4018`, `achievements=0x24018` pozwalają przedstawić listę. Usunięto dopuszczenie `0xFF304018`, którego znaczenia nie potwierdza przywołana para raportów. Otwarty lub nieznany stan wstrzymuje listę, ale zachowuje strukturę do wąskiej ponownej kontroli. Utrata tożsamości odrzuca cache i odracza nowe odkrywanie o 30 sekund.
- Zgodność sygnatur NIE dowodzi ogólnej widoczności, aktywności, braku innych nakładek ani modalności. Są to ograniczenia całej wersji; komunikat mowy mówi o nieustalonym stanie. Nie interpretujemy alpha lub pojedynczych bitów jako widoczności. Migawki nie są atomowe.
- Pętla czuwa także po utracie i odzyskaniu fokusu. Po ponownym potwierdzeniu kontekstu ogłasza obszar i bieżący wybór. Po ponownym odkryciu struktury wybór wraca do Nowej gry. Błąd NVDA blokuje nawigację i odkłada ponowienie mowy o 5 sekund.
- Eksport `EU5AccessRequestStop` pozwala zażądać uporządkowanego końca: wyłączenie wejścia, odłączenie haka i zwolnienie klienta NVDA przed powrotem do proxy. Zwykłe zamknięcie procesu kończy jego wątki. Nie wykonuje się oczekiwania ani odczytu gry w DllMain.

## Klawiatura i mowa — zachowania prototypowe do oceny

Po zamknięciu testera sprzętu i rozpoznaniu menu oczekiwany początek: „Lista trzech przycisków menu z pamięci EU5. Widoczność i aktywność nieustalone. Nowa gra. Przycisk, 1 z 3…”.

1. Naciśnij i puść Dół: „Ustawienia. Przycisk, 2 z 3. Widoczność i aktywność nieustalone”.
2. Dół: „Wyjdź”, 3 z 3. Kolejne Dół ogłasza „Koniec listy” i pozostaje na Wyjdź.
3. Góra wraca do Ustawień, potem Nowej gry. Góra na początku ogłasza „Początek listy”.

Jeden krok na osobne naciśnięcie, bez autorepeat i zawijania. To decyzje prototypowe, nie uzgodnione docelowe zachowanie. Enter, Spacja, Tab i strzałki poziome nie są obsługiwane przez moduł; mogą zachować dotychczasowe działanie gry/NVDA. W tej próbie nie używaj Entera do aktywacji.

Hak `WH_KEYBOARD_LL` działa w wątku EU5 z pompą komunikatów. Przejmuje wyłącznie pary góra/dół, gdy proces ma fokus, nie ma przytrzymanych modyfikatorów (również Insert/CapsLock), a wąska kontrola kontekstu jest młodsza niż 300 ms. Klawisz trzymany podczas instalacji haka wymaga puszczenia. Pasujące zwolnienie przejętego klawisza jest pochłaniane także po utracie fokusu. Kolejka mieści 16 naciśnięć; nie przechowuje innych klawiszy ani tekstu użytkownika. Callback nie skanuje pamięci, nie zapisuje logu i nie wywołuje mowy. Mowa przerywa poprzednią wypowiedź przez Controller Client.

Poza EU5 wejście przepuszczamy. Natywne okna dialogowe klasy #32770 oraz wyłączone okna są pomijane. Nie ustalono rozpoznawania każdej nakładki w obrębie okna gry. Rzeczywista współpraca haka z NVDA, możliwe ścieżki Raw Input EU5, brak konfliktów oraz fizyczny odsłuch wymagają próby użytkownika. Test logiki haka nie dowodzi, że systemowy hak działa w grze.

## Testy i instalacja

`build-inprocess.ps1 -SelfTest` buduje DLL i uruchamia dotychczasowy test siedmiu eksportów proxy oraz `native/inprocess_navigation_selftest.c`. Test nawigacji używa pamięci syntetycznej: trzy etykiety, UTF-8, zapis bezpośredni/pośredni, relacje dzieci, zmiana tożsamości, złe wskaźniki, stany otwarte/nieznane, powrót do sygnatury menu, granice listy, modyfikatory, utrata fokusu, przeterminowanie kontroli, autorepeat, kolejność kierunków i przepuszczenie Entera. Nie instaluje haka, nie uruchamia EU5 i nie wywołuje NVDA.

Pierwszy przebieg przeszedł (50 sprawdzeń). Po drobnej poprawce inicjalizacji klawisza trzymanego przy starcie wykonano ponowny przebieg; końcowy wynik i wdrożenie podaje najwyższa sekcja STATUS.md. Raport: `build/reports/inprocess-navigation-selftest.txt`.

`Update-InProcessCore.ps1` aktualizuje tylko własny rdzeń aktywnej instalacji: sprawdza EXE, brak procesu EU5, pełny manifest i hashe czterech plików. Zachowuje stary rdzeń i manifest w nowym podkatalogu `build/inprocess-backups/`, sprawdza kopię nowej DLL i aktualizuje hash w manifeście. `-CheckOnly` wykonuje same kontrole. `-CorePath` pozwala wybrać zachowaną własną DLL do wycofania. Skrypt nie uruchamia gry. Pełne usunięcie: dotychczasowy `Install-InProcess.ps1 -Mode Remove` po zamknięciu EU5.

Oddzielnie zachowano źródło i binarium pierwszego działającego rdzenia oraz manifest w `build/rollback-inprocess-20260928/`. Nowa wersja nie ma jeszcze potwierdzonego odsłuchu ani działania strzałek w prawdziwej grze; poprzednie potwierdzenie „Ustawienia” dotyczy wersji jednorazowej.





