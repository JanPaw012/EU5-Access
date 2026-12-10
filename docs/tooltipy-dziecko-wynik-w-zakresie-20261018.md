# Dziecko tooltipu: wynik źródła w jednym zakresie — 18 października 2026

Na E136/start41 użytkownik nadal usłyszał timeout dziecka religii.
Następnie otwarcie Zasad oraz wykonywanie/potwierdzanie zmian trudności
zostały potwierdzone. Udanej próby wariantu nie powtarzać. Zachowujemy
[obsługę Entera Zasad](zasady-enter-bramka-20261018.md).

## Nowy dowód, bez przypisywania starych profili dziecku

[Własne logi41](../build/reports/tooltip-child-evidence-38388-134368328510748134-E136-20261018-v41-20261018-214220-2596024.txt)
potwierdziły PID38388/creation134368328510748134, EXE C0DB/version1.0,
manifest4/pliki4, archive i loadedE136/base140714750050304/size8466432
przed/po. Bez RPM, treści, wejścia i wywołań gry.
[Runtime](../build/reports/tooltip-runtime-requests-38388-134368328510748134.txt):
root OK, dziecko TIMEOUT3/presentation12/2421ms, stage131=GAME_AFTER_BUILD.
11 zakończonych runnerów boundary zajęło1738773us, maks187228us;
factory_calls0. To dolna granica kosztu całych runnerów, obejmujących dwie
próbki, final2 i guards; nie czas pojedynczego sourceproof lub buildera.

Log powstał podczas resident BUSY. Provider=NULL daje zerowe natural_phase,
failure_phase i ledger; nie są dowodem START ani braku przygotowania.
Engine3 jest w tym stanie wstępnym UNCONFIRMED z poll, nie ustalonym wynikiem.
Profile source/actor są identyczne z rootem i nie profilują dziecka.
Stage131 trwa także po cleanup prepare i przez początek BIND aż do140.
Zwykły prepare może wykonać8 runnerów; normal/hidden guards przy BIND
wyjaśniają kolejne3. To zgodność statyki z logiem, nie terminalny phase.

RDS współdzielił już bajty RPM, lecz nie wyniki obliczeń. Każdy runner
robi2 próbki; przy inline rodzicu każda wywołuje5 pełnych sourceproof,
każdy z2 MapSource samples. Do20 pełnych samplerów na jedną boundary
powtarzało te same layout/model/path obliczenia. Nie twierdzimy, że cały
zmierzony czas jest jednym z tych składników.

## Wąski kontrakt współdzielenia wyniku

[Memo źródła](../native/tooltip_map_source_memo.inc) jest opcjonalnym,
provisional wynikiem pierwszego **pełnego** frozen-current proof z jego
dwoma source samples. Następne identyczne pytania w tej samej pure boundary
korzystają z wyniku; wszystkie pierwotne zależności nadal przechodzą final2.

- [Runner](../native/tooltip_map_read_boundary.inc) udostępnia memo tylko
  przy exact owner/token==rds_current. TLS epoch odróżnia nowy zakres nawet
  przy ponownym użyciu adresu alokacji. Pozostają obie próbki callbacku,
  brak reentrancy i wszystkie końcowe kontrole oraz live guard po nich.
- [Access](../native/tooltip_access.inc) tworzy nowy zerowy memo na stosie
  dla każdej boundary; duża kopia MapUi jest na heap. TLS znika przed final2;
  outer finally zeruje i zwalnia kopię również po SEH. Brak memo poza zakresem
  zachowuje dotychczasowy pełny czytnik.
- Każdy hit nadal sprawdza current generation, loaded/view, dokładny
  adapter-owned origin/pins, idle/foreground, scope/epoch/proof/view oraz
  cały niezmieniony MapUi, frozen source i label. Zmiana zatruwa memo do
  końca zakresu; nie rozpoczyna innego proof ani fallbacku.
- Frozen snapshot i jego prywatne kopie pozostają niemutowalne do drain,
  zgodnie z istniejącą własnością żądania TTA. Memo nie zastępuje walidacji
  żywej pamięci gry. Game dependencies pierwszego proof pozostają w RDS.
- Expected key obejmuje rzeczywistą tożsamość MapSource (`ttm_source_matches`).
  Pola body/cache odrębnych przodków nie są tożsamością mapy. Początkowy
  zbyt szeroki memcmp całego expected source został poprawiony po review;
  mieszane root/enriched sources mają dodatni test. Body/link/header/raw,
  dokumenty przodków i native gates nadal są sprawdzane niezależnie.

Każda kolejna boundary po nativecall zaczyna pełny proof od nowa. Brak memo
przez nativecall, frame, wait, mowę lub publikację. Nie zmieniono RDS,
MapSource API, TteOps, ABI, kolejności native, TTL ani disabled/modalności.
Istniejące raporty Ghidry pozostają właściwe; nowa zmiana to nasze odczyty,
bez potrzeby ponownej dekompilacji tych samych funkcji gry.

## Sprawdzenia i ograniczenia

Fixtures używają rzeczywistego runnera/RDS/memo:10 wywołań w dwóch próbkach
daje jeden pełny snapshot z zachowanymi2samplerami. Obejmują przodków,
poison, obcego ownera/scope, epoch/ABA, zmianę wejść, oba finalpass i SEH.
Transytywny MapSource fixture nadal jest wariantem TTM_BACK ze stubami
czystego snapshot/current/surface; nie mierzy rzeczywistej Religii ani NVDA.

[AE34/Core Werror i1997 sprawdzeń PASS](../build/reports/tooltip-source-memo-artifact-AE342EF85652-20261018.md);
źródła przed/po identyczne, niezależny review bez blockerów.
Aktualna instalacja i jeden następny krok w STATUS.
Klawisze bez zmian: Alt+T, Tab do odnośników, Enter dziecka, Escape jedna
warstwa. Szybkość i body dziecka nadal wymagają próby nowej DLL.
