# Tester otwarty po rozpoznaniu menu — 4 października 2026

## Obserwacja w39124

Użytkownik nie usłyszał testera w próbie Core6749 i pozostawił go otwartego. Proces39124 ma creation134356131196999218 i zgodny EXE C0DB…3683EF. [Własny log discovery](../build/reports/social-profile-menu-discovery-39124-20261004-184727.txt) ma core_entry18:45:22.479UTC, root_retry_begin18:45:22.618 i root_menu_confirmed18:46:01.801, bez tester_confirmed. Log aktywacji jeszcze nie powstał, co jest poprawne przed pierwszą akcją; poprawiono wyłącznie narzędzie zbierania logów, aby nadal kopiowało dostępny log discovery.

RootProbe trwał1s i miał dwie próbki od18:47:49.635. Potwierdził2 stabilne korzenie. PierwszyTools miał1 podłączony Window, drugiTools był pusty. Raporty `eu5-gui-dialogs-39124-134356131196999218-143748828.tsv` i `eu5-gui-contexts-39124-134356131196999218-143748828.tsv`. Są to metadane podłączenia, bez samodzielnego dowodu widoczności lub tożsamości testera.

## Tożsamość i tekst

Nowa ograniczona [sonda](../native/tester_identity_probe.c) przyjmuje PID i oczekiwane creation. Sprawdza exactEXE, korzenie tylko z ustalonej tablicy GUI, a następnie jeden aktywnyTools. Odtwarza istniejącą kolejność bramek `build_tester_at_root`, bez podwójnego BFS. Najwyżej128 węzłów, pojedynczy odczyt Pdx każdego TEXT z dwiema próbkami wewnętrznymi. Wypisuje wyłącznie liczby, adresy, typy, długości, dopasowania języka i pierwszy etap odmowy, bez payloadów tekstów. Nie wywołuje gry, nie skanuje sterty ani nie odczytuje konta.

[Wynik39124](../build/reports/tester-identity-39124-20261004.txt): production root discovery1/tools2, rootmatch before/after1, pierwszyTools1dziecko, drugi0. BFS26. Publiczny tytuł i intro pasują wyłącznie do polskiego wariantu locale6, jeden przyciskOK dla tej pary. Teksty read1, długości: tytuł14, body218, OK2; liczba tytułów/intros1. Typy okna, przycisku i wiersza oraz podłączenia zgodne. `identified1/tool_state1/roots_after1/first_stage0/native_calls0/payload_exported0`. To potwierdza przejście istniejących bramek tożsamości przy obecnym otwartym testerze, bez odsłuchu NVDA i bez jego aktywacji.

Sondę skompilowano zWerror. Pierwszy sandbox odmówił cache kompilatora; kompilację poza nim zatwierdzono terminalowo. Sam pomiar również uzyskał zgodę. Nie powtarzano pomiaru.

## Potwierdzony błąd kolejności własnego workera

W trybie DISCOVERY_MENU worker wywoływał `menu_native_surface` przed reakcją na noweTools. `native_surface` **sama wymaga pustychTools**. Przy niepustymTools surface zwracaFALSE, a worker wchodził w `!surface → Sleep100 → continue`. Późniejsza gałąź `!tool_dialogs_empty → DISCOVERY_NONE` była wtedy nieosiągalna. Tester otwarty po wcześniejszym rozpoznaniu menu mógł więc pozostać niewykryty przez cały ten stan. Nie jest to błąd formatu Pdx, niezgodnego języka ani callbackuOK.

Poprawka zachowuje kolejność rozpoznanych widoków. Dopiero przy wejściu do obsługi zwykłego menu helper [menu_entry_route](../native/menu_entry_route.inc) wykonuje pełne `tool_dialogs_empty` **przed** surface. Niepusty, nieznany albo niespójnyTools prowadzi doREDISCOVER: oddanie wejścia, unieważnienie potwierdzenia menu, DISCOVERY_NONE i wąskie odkrywanie w następnej iteracji. Nie potwierdza sam testera ani wyniku akcji, nie usuwa pending/result lub awaiting_menu_change. Dotychczasowe discover_context nadal wymaga pełnego tester identity, dialogstate i rootmatch. Native surface zachowuje własny niezależny świeży checkTools, zabezpieczając zmianę między próbkami.

Celowany [fixture](../native/menu_entry_route_selftest.c): **64 PASS**. Rzeczywisty reader dwóch syntetycznych korzeni sprawdza późnyWindow przy surfaceFALSE, odrzucenie przed wywołaniem surface, drugiroot, nieznanego siblinga, błędy parent/type/children/count oraz zmianęTools między kontrolami. PusteTools+blockedSurface pozostająBLOCKED; gotowy stan dajeREADY. Bez EU5, workerów, nativecalls, klawiatury i NVDA. Poprawka jest w źródle, jeszcze poza zainstalowanąCore6749; końcowy build zostanie połączony z wynikiem próby liczników.

Użytkownik otrzymał polecenie zwykłego Escape po zakończonym pomiarze i dalszej próby Podsumowania w tym samym uruchomieniu. Nie trzeba restartować gry tylko dla tego pomiaru. Nowa analiza Ghidry nie była potrzebna: błąd jest w kolejności własnego kodu, a tożsamość/format brane z wcześniej ustalonych kontraktów i aktualnego RPM.

## Routing zainstalowany w2D27, próba NVDA rozpoczęta

Poprawka routingowa jest już w zainstalowanej Core2D27, SHA256 `2D27485D2A432B2AE8F50E60C385F82B2F90AC861AD00761700B5ACA3007C38F`. Instalację wykonano po zamknięciu sesji39124 i niezależnym potwierdzeniu zeroEU5. CheckOnly i rzeczywisty updater zakończone; exactEXE i wszystkie4 zainstalowane własne pliki zgodne z manifestem. Wymieniono tylko Core. Zweryfikowana kopia6749 oraz manifestu: `build/inprocess-backups/20261004-215609-902/`, rollback SHA256 `6749366D610982B94A1EB02FD16D8BD2D4170DEEEB984094594215ACED098697`.

Wspólny build Core/ProductionProbe/ContentCategoriesProbe przeszedłWerror, a zmienione zakresy nazw/kategorii/transportu mają3531PASS. Wcześniejsze64PASS routingowego fixture zachowano bez ponawiania. Nie są to potwierdzenia odsłuchowe. Launcher przypięty do2D27, MapTrial -CheckOnly PASS; po świeżej jednorazowej terminalowej zgodzie **bez prefix** jeden start request2026-10-04 19:56:59.8838983UTC. Gra działa jako PID33080/creation134356174216733372 od19:57:01.6733372UTC; ścieżka i manifest4 ponownie zweryfikowane. Nie rozpoczęto kampanii.

Użytkownik otrzymał próbę odczytu i End → Enter na testerze, jeśli dialog wystąpi, a następnie wspólną próbę liczników i kategorii. Wyniku NVDA jeszcze nie otrzymano; rozpoznanie testera w2D27 pozostaje niepotwierdzone odsłuchowo. Proxy2s/60s narrow i pełne bramki testera pozostały; nie dodano OCR ani stałego pomocnika.
