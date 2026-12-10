# Odmowy liczników Podsumowania i kategorii Zawartości — 4 października 2026

Użytkownik zgłosił brak publikacji dodatkowych liczników Podsumowania oraz odmowę rozwinięcia kategorii Zawartości. Następująca automatyczna zapowiedź pozycji przerywała komunikat odmowy. Odczytowe sondy w kolejnej sesji potwierdziły poprawny odczyt wszystkich 16 liczników. Przegląd kodu wykazał osobny, deterministyczny błąd zachowania cache po pauzie lub zmianie fokusu. Przyczyna odmowy żądania kategorii nadal wymaga sprawdzenia w grze po przygotowanej poprawce transportu.

## Obserwacje w PID 21148

Źródłem jest [własny log aktywacji](../build/reports/map-rejections-activation-21148-20261004.txt). Pierwsze przygotowanie nazw Podsumowania zawiera 16 zakończonych odczytów `id=114`, `result=15`, tokeny 99–114. Ten wynik potwierdza zakończenie transportu odczytu nazw na HWND. Nie gwarantuje poprawnej treści każdej nazwy ani jej późniejszej publikacji i odczytu przez NVDA. Użytkownik nie potwierdził działania tych liczników.

W zachowanym logu nie ma żądania kategorii o `id=115`. Nie uznajemy tego za wykonanie callbacku ani za potwierdzone rozwinięcie. Sama nieobecność żądania nie wskazuje warunku, który odmówił jego przygotowania. Późniejszy odczyt nazw Podsumowania również został przerwany: po sześciu wynikach 15 nastąpił wynik 2 dla `id=114`.

Przygotowanie drzewa zakończyło się z `elapsed_ms=1109`, `batches=8`, `countries=1714`. Poprzednia sesja PID 38524 miała 40547 ms i 458 partii dla tego samego rozmiaru źródła; źródłem porównania jest [poprzedni log](../build/reports/social-profile-activation-38524-20261004-012705.txt). Użytkownik potwierdził wyraźnie szybsze pojawienie się drzewa. Zmieniono strategię: początkowo przygotowywane są grupy, a nazwy krajów dopiero po świadomym rozwinięciu podgrupy. Porównanie nie oznacza identycznego zakresu gotowych nazw ani gwarancji czasu następnego uruchomienia. Pełna geografia i rzeczywiste liczniki nadal obejmują całe źródło.

## Odczytowe sondy w PID 22792

Sesja ma `creation=134356094474147721`. Obie sondy sprawdziły zgodny EXE, bieżącą mapę, źródło i panel. Nie wykonywały funkcji gry, pełnego skanu sterty ani odczytu prywatnych payloadów.

[Sonda publicznych liczników](../build/reports/overview-public-counters-22792-20261004.txt) potwierdziła:

- 16 modeli kategorii ze źródła o count 16 i capacity 19, powiązanych z widocznymi wierszami;
- dla wszystkich 16 pozycji: `entry_current=1`, `parsed=1` oraz `exact_count=1`;
- końcowo `completed=16`, `exact_counts=16`, `stable=1`, przy `native_calls=0` i `private_payloads=0`.

Publiczne liczniki mają zrównoważoną otoczkę stylu: `U+0015 L;`, spację, liczbę oraz `U+0015 !`. Parser usuwa potwierdzone znaczniki i zachowuje samą liczbę; wynik dokładnie zgadza się z liczbą Itemów modelu. W tej próbce nie wykazano odmowy parsera ani rozbieżności licznika.

[Sonda zastosowania do dokumentu](../build/reports/overview-apply-proof-22792-20261004.txt) dwukrotnie wykonała rzeczywistą procedurę `mpwo_apply` na świeżo odczytanym panelu. Każdy przebieg zwiększył własny dokument z 16 do 32 pozycji i usunął 16 pominiętych liczników: `omitted_category_counts=0`. Stempel lokalizacji był aktualny; oba przebiegi miały `stage=13`, `completed=16`, a końcowy wynik `applied=1`, `cache_applied=1`, `stable=1`.

**Granica tej sondy:** zamiast pobierać nazwy z gry ustawiła wyłącznie we własnym buforze pojedynczy znak zastępczy `1` dla każdej nazwy. Miała `no_native_names=1`, `native_calls=0` i `nvda_calls=0`. Wynik potwierdza odczyt liczników, walidację i ich dołączenie do własnego dokumentu. Nie potwierdza rzeczywistych lokalizowanych nazw ani ich odsłuchu. W działającej DLL nazwy pochodzą ze zwykłego getteru na HWND przez własne żądanie `id=114`.

## Potwierdzony błąd cache Podsumowania

W Core 7E3E unieważnienie po pauzie lub utracie fokusu usuwało `overview_ready`, mimo że ukończony katalog i nazwy pozostawały w pamięci. `overview_attempted` pozostawało TRUE. Ponowne wejście do obszaru nie stosowało zachowanego cache, ponieważ wymagało `overview_ready`, i nie rozpoczynało przygotowania, ponieważ wcześniejszą próbę oznaczono jako wykonaną. Poprawne zachowane dane mogły więc pozostać niedostępne. Jest to potwierdzony błąd cyklu życia własnej prezentacji; nie dowodzi, że wyjaśnia każdy wcześniejszy moment odmowy w PID 21148.

Poprawka rozdziela ukończony cache od gotowości bieżącej prezentacji przez `overview_cached`. Pauza lub zmiana fokusu wstrzymuje prezentację, lecz nie uznaje zachowanych danych za aktualne bez sprawdzenia. Ponowne zastosowanie wymaga świeżego tego samego kraju, ownera, modeli, pełnego źródła i stempla lokalizacji, aktualnych ścieżek GUI oraz dokładnej zgodności publicznych liczb z modelem. Odmowa usuwa prawo użycia cache. Nie dodaje automatycznych getterów ani ponowienia przerwanej akcji. Nowe testy workspace/controller potwierdziły ten cykl życia z substytutami, a odczytowy przegląd nie znalazł blokera; wynik NVDA wymaga próby.

## Hipoteza czasu żądania kategorii i przygotowane poprawki

Rozbudowana weryfikacja kategorii przed wysłaniem żądania mogła przekroczyć dotychczasowy limit wieku klawisza 300 ms. Brak wysłanego żądania `id=115` jest zgodny z odmową przed transportem, lecz nie rozstrzyga jej konkretnej przyczyny. W PID 21148 nie zapisano szczegółowego etapu i czasu tej odmowy. Nie przedstawiamy hipotezy czasu jako potwierdzonego błędu ABI lub callbacku gry.

Przygotowany transport kategorii rozpoznaje fizyczny klawisz przed kosztowną weryfikacją. Dopuszczenie wymaga wieku poniżej 300 ms, zapamiętuje rzeczywisty czas klawisza, kategorię, podpis, wiersz, panel, kraj, sesję, HWND, generację i bieżące pola fokusu GUI. Powstaje jednokrotne upoważnienie wyłącznie dla tej kategorii, oznaczone własnym tokenem intentu. Cały termin wynosi najwyżej 3 sekundy od fizycznego klawisza; czasu nie odświeża się po drodze. Ostateczne żądanie i aktor powtarzają dotychczasowe bramki i wymagają tych samych tożsamości. Odmowa, anulowanie i wysłanie żądania zużywają token; nie ma automatycznego odtworzenia akcji. Pozostałe akcje nie otrzymały szerszego limitu.

Poprawka mowy zapisuje udane przekazanie komunikatu odmowy lub potwierdzenia jako zapowiedź bieżącego obszaru. Następne puste przebiegi nie zastępują go automatycznym odczytem nagłówka. Nawigacja jest ponownie dostępna; świadoma strzałka i Tab lub Shift+Tab nadal odczytują nową pozycję lub obszar. Enter przełącza stan kategorii, Prawa rozwija, a Lewa zwija. Lewa na wpisie wraca do nagłówka bez akcji gry. Podstawowe wpisy pozostają odczytowe, bez aktywacji linków i tooltipów. Te poprawki są zamrożone do kompilacji i próby użytkownika.

Wykorzystano wcześniejsze [kontrakty Podsumowania](podsumowanie-kategorie-kontrakt-20261004.md), [kontrakty Zawartości](zawartosc-kategorie-kontrakt-20261004.md) oraz [tożsamość lokalizacji](lazy-nazwy-lokalizacja-20261004.md). Ich źródłami są zgodne zasoby GUI, wcześniejsze celowane raporty Ghidry, niezależne instrukcje i pomiary. Obecne poprawki dotyczą własnego cache, prezentacji i transportu; nie wprowadzają nowego ABI funkcji gry. Tooltip body pozostaje poza zakresem.

## Wyniki techniczne i stan instalacji

Root potwierdził celowane wyniki po zmianie intentu i mowy:

| Zakres | Wynik |
| --- | --- |
| Aktor kategorii | 470 PASS |
| Transport | 1521 PASS |
| Helper Zawartości | 265 PASS |
| Workspace z cyklem życia cache | 852 PASS |
| Controller ze zmianami ownera i własnością pending | 483 PASS |

Źródła wyników: `build/reports/map_content_category_activation_selftest.20261004.txt`, `tester_activation_selftest.20261004.txt`, `map_workspace_content_selftest.20261004.txt`, `map_workspace_selftest.20261004.txt` i `map_controller_selftest.20261004.txt`. Łącznie **3591 PASS**. Fixtures korzystają z substytutów granic gry i nie są oceną NVDA. Po dodaniu pól stubu pierwszy test workspace nie skompilował starego inicjalizatora; poprawiono wyłącznie fixture i ponowiono tylko workspace/controller. Core i ProductionProbe już wcześniej przeszły Werror, a końcowy CountryPanelProbe także skompilowano z Werror bez powtarzania żywego pomiaru. Sandbox odmawiał zapisu cache kompilatora; potrzebne przebiegi poza nim uzyskały terminalową zgodę.

**Core6BEE zainstalowano:** SHA256 `6BEEFB4B35B51899B3791A17B6FAE9F4598225178C89DE0115CC197FB715F9EA`, zachowany jako `build/EU5AccessCore.6BEE-overview-cache-category-intent.dll`. Po odpowiedzi „Zamykam” root niezależnie potwierdził zeroEU5; CheckOnly i updater ponownie sprawdziły zgodny EXE, manifest4 i zero przed copy. Wymieniono wyłącznie Core. Zweryfikowana kopia7E3E i manifestu: `build/inprocess-backups/20261004-201017-072/`. Wszystkie cztery pliki zgodne z nowym manifestem, launcher pin6BEE/CheckOnly PASS. Instalacja nie uruchomiła gry. SI_INPUT_ACTIONS_ENABLED=0, proxy2s/60s narrow i brak OCR/news/pomocnika zachowane. Dokument nie potwierdza jeszcze działającego rozwinięcia kategorii ani publikacji dodatkowych liczników w NVDA.

Nową próbę6BEE uruchomiono dopiero po świeżej jednorazowej zgodzie terminalowej bez prefix: PID31876/creation134356111261821287, 18:12:06.1821287UTC (20:12 Warszawa). Proces ponownie potwierdzono. Użytkownik otrzymał próbę rzeczywistych liczników i zachowania cache po wyjściu do innego okna i powrocie. Wynik oczekuje odpowiedzi; następnie kategorie w tej samej sesji. Nie wybrano kraju ani nie rozpoczęto kampanii przez asystenta.

## Osobne zgłoszenie dotyczące testera

W PID 22792 użytkownik nie usłyszał odczytu testera, zamknął go zwykłym Escape, a nawigacja menu wróciła. [Log odkrywania](../build/reports/social-profile-menu-discovery-22792-20261004-174754.txt) ma wejście rdzenia o 17:44:10.311 UTC, inicjalizację po 156 ms i potwierdzenie menu o 17:44:54.066 UTC, około 43,8 sekundy od wejścia. Nie ma w nim wpisu rozpoznania testera ani szerokiego skanu.

Odczytowy audyt nie wskazał ewidentnej regresji: ścieżka testera nadal poprzedza pełne menu, dopuszcza jeden lub dwa stabilne korzenie i działa podczas okresu wczesnych ponowień. Brak szerokiego skanu przed upływem 60 sekund jest zgodny z kodem. Wąskie odmowy nie mają szczegółowego logu, więc brak wpisu nie ustala pierwszego odrzuconego warunku. Dalszy dowód wymaga pomiaru podczas widocznego testera: etapu odmowy, liczby i stabilności korzeni/dialogów, struktury i odczytu TEXT, fokusu oraz wyniku API mowy. Nie przygotowano naprawy testera i nie deklarujemy usunięcia przyczyny.
