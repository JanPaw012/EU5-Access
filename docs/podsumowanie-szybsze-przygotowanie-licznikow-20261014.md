# Podsumowanie: szybsze przygotowanie liczników — 14 października 2026

Użytkownik zlecił skrócenie przygotowania podpisów liczników przed wymianą
wspólnej DLL. Obok [szybszych zakładek kraju](zakladki-kraju-szybszy-odczyt-20261014.md)
przygotowano optymalizację katalogu liczników i pełnej walidacji wpisu.
Stan instalacji i jeden następny krok podaje wyłącznie najwyższy STATUS.

## Skąd bierze się opóźnienie

`mco_entry_current` przed/po getterze ponownie sprawdza cały owner, kraj,
źródło, stronę, kolejność modeli, ścieżkę wiersza i Itemy wybranej kategorii.
W jednym odczycie nazwy występuje pięć takich kontroli: dwie w aktorze,
trzy w `mco_name_hwnd`. Są potrzebne po obu stronach rzeczywistych wywołań
GetConcept/GetName. Odczyty wspólnych adresów w każdej pojedynczej kontroli
były jednak wielokrotnie powtarzane.

[Własny log Core7FC2, pobrany14 października01:37:50UTC](../build/reports/social-profile-activation-28752-20261014-013750.txt)
zawiera wcześniejsze16 wyników id114/token43–58/result15/age515–562 ms
i pełne apply16 o00:31:52UTC. Age obejmuje transport i odczyt, nie jest
osobnym pomiarem getteru. Później są również odczyt i odmowa po powrocie
użytkownika do kraju; nie przedstawiamy wszystkich18 wyników jako sukcesu.

## Jedna porównawcza próba odczytowa

[Sonda](../build/reports/overview-timing-28752-134364111150009629-20261014.txt)
przed01:43UTC potwierdziła bieżący EXE C0DB, manifestActive4 oraz plik
i załadowany Core7FC2, PID28752/creation134364111150009629. Rozpoznane
Podsumowanie wybranego kraju ma16 kategorii. Sonda nie zmienia gry,
nie wywołuje getterów, nie eksportuje treści, foreground_proof0.

| Odczyt | Dawny czas | Nowy czas | Dawne RPM | Nowe RPM |
| --- | ---: | ---: | ---: | ---: |
| Pełny katalog liczników | 341,216 ms | 17,206 ms | 370728 | 6909 |
| Pełna kontrola jednego wpisu | 166,872 ms | 8,166 ms | 186376 | 4146 |

Oba katalogi były identyczne bajt po bajcie. Dawna i nowa kontrola tego
samego wpisu zakończyły się TRUE; nie interpretujemy BOOL jako dokumentu.
Nowa ścieżka dodatkowo sprawdziła wszystkie16/16 wpisów w132,433 ms,
66174 RPM, bez wywołań natywnych. Katalog:2303 zakresy/21090 B, wpis:
1382/14881 B; reason0/pass0, każda zależność sprawdzona dwa razy na końcu.
To nie jest pomiar pełnego czasu przygotowania podpisów ani odsłuchu NVDA.

## Wąskie zakresy bez zmiany getterów i transportu

[map_overview_read_scope.inc](../native/map_overview_read_scope.inc) używa
istniejącego RdsScope wyłącznie dla czystego RPM. Zachowano wszystkie
porównania, oba pełne katalogi, cały ordered source i oba odczyty wiersza.
Przed uznaniem wyniku za bieżący każda zależność jest odczytywana dwa razy
z żywej pamięci. Mutacja lub zmiana czytelności odmawia; dokument jest
czyszczony. Reentrancy odmawia. Przekroczenie pojemności optymalizacji
wykorzystuje dawny pełny czytnik od nowa; nie korzysta ze starej próbki.

Każda kontrola przed/po natywnym wywołaniu ma własny, zakończony zakres.
GetConcept, GetName i cleanup nigdy nie działają w RdsScope. Fixture
sprawdza to przy każdym substytucie wywołania. Nie zmieniono ABI, warunków
HWND/fokusu/generacji, lokalizacji, serialu, własności resident mailboxu,
limitu4 wpisów i25 ms na partię ani trybu przerwania Tab/Escape/pauzą.
Nie zwiększono czasu blokowania wątku gry i nie dodano automatycznego retry.

Adapter tooltipów dla liczników korzysta z jawnego `mpwo_item_sample`
wewnątrz swojego szerszego, finalizowanego proof. Zwykła nawigacja nadal
używa osobnych pełnych `current`. Unika to zagnieżdżania zakresu i odmowy
odczytu, którą spowodowałoby wywołanie wrappera z już otwartego RdsScope.
Wspólne formatowanie i kontrole lokalizacji pozostają takie same.

Wykorzystano istniejącą celowaną Ghidrę i instrukcje getterów z
[kontraktu Podsumowania](podsumowanie-kategorie-kontrakt-20261004.md).
Nowa zmiana dotyczy własnych odczytów zależności, bez nowych funkcji gry.

## Sprawdzenia i artefakt

- Czytnik kategorii/getterów175 PASS: oba końcowe source mutations,
  wyczyszczenie katalogu, reentrancy, zmiana po getterze, wątek/fokus,
  rodziny typów/PdxString i cleanup; native substitutes poza RdsScope.
- Aktor227 PASS; workspace1106 PASS. Core O2/Wall/Wextra/Werror i nawigacja816 PASS.
- Wcześniejsze sprawdzenia wspólnych zakładek: scope109/parser324/
  dependency366 PASS. Nie powtarzano ich po zmianach samej dokumentacji.

Gotowy wspólny `build/EU5AccessCore.overview-speed-E64C84E9BEF9.dll` zawiera
także przyspieszenie zakładek oraz poprawki tooltipów i listy Zasad gry.
SHA256 DLL: `E64C84E9BEF94D3858F01C32691E61289808DA32A39221400CFBE2CC4F2DD444`.
SHA256 PDB: `68B763FEA6A06020B8B7F6DC9A37CF970D65EC89DDEF75867AD12984CC528866`.
Jeszcze niezainstalowany. Niewykorzystany launcher29 przypięto do tego hash;
każdy start wymaga nowej jednorazowej zgody terminalowej.

Po instalacji: wybrany kraj, Podsumowanie, Tab do treści, oczekiwany
komunikat przygotowania podpisów i następnie czytelne nazwy z wartościami.
Pozostawienie fokusu gry do zakończenia pozwoli ocenić opóźnienie; strzałki
czytają wpisy. Tab/Shift+Tab/Escape nadal przerywają przygotowanie, a już
wysłany wynik musi być odebrany bez częściowej publikacji. Nie trzeba
powtarzać każdego kraju ani rozpoczynać kampanii.
