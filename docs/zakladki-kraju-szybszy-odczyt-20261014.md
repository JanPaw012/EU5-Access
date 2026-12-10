# Szybszy odczyt zakładek kraju — 14 października 2026

Użytkownik poprosił o skrócenie zauważalnego opóźnienia przy przechodzeniu
między zakładkami informacji o wybranym kraju, przed wymianą wspólnej DLL
tooltipów i Zasad gry. Przygotowano optymalizację wspólnego odczytu pełnej
zakładki, pojedynczej pozycji i podpisu zakładki. Klawisze pozostają te same.
Instalację i bieżący jeden następny krok podaje wyłącznie najwyższy STATUS.

## Pomiar i granice wyniku

14 października, przed 01:29 UTC, odczytowa sonda sprawdziła bieżący EXE
C0DB, manifest Active z czterema wpisami oraz plik i załadowany Core7FC2.
Sesja28752/creation134364111150009629; użytkownik wrócił Escape z Zasad
do wybranego kraju. Rozpoznana aktywna zakładka to Podsumowanie,361 węzłów,
16 pozycji. Nie zmieniano zakładki ani kraju narzędziem, nie wywoływano gry,
nie eksportowano tekstu, nie uruchamiano kampanii. foreground_proof0:
to pomiar czytnika, a nie dowód fokusu, aktywacji lub odsłuchu NVDA.

[Jedna porównawcza próba](../build/reports/country-panel-timing-28752-134364111150009629-20261014.txt)
uruchomiła dawny i nowy czytnik na tym samym rzeczywistym modelu.

| Odczyt | Dawny czas | Nowy czas | Dawne RPM | Nowe RPM |
| --- | ---: | ---: | ---: | ---: |
| Pełna zakładka | 320,533 ms | 37,462 ms | 358296 | 16749 |
| Jedna pozycja | 150,480 ms | 8,610 ms | 171779 | 3951 |
| Podpis zakładki | 134,020 ms | 7,588 ms | 171671 | 3813 |

Wszystkie trzy wyniki były identyczne bajt po bajcie. Pełny dokument użył
5583 różnych zakresów/45705 B, pozycja1317/14449 B, podpis1271/14126 B;
każdy zakres został ponownie odczytany w obu końcowych kontrolach.
reason0/pass0. Przed optymalizacją niezależny
[pomiar bazowy](../build/reports/country-tab-before-28752-20261014.txt)
dał282 ms dla pełnej zakładki i125 ms dla pozycji. Nie wyciągamy z jednej
próby rozkładu czasów ani gwarancji wszystkich zakładek/języków/krajów.

[Kontrola integracji adaptera tooltipów](../build/reports/tooltip-map-timing-28752-134364111150009629-20261014.txt)
potwierdziła source_snapshot/frozen_copy/frozen_current i konflikt Alt+T
na reprezentatywnej rzeczywistej pozycji; user_focus_proof0. Oddzielny
[pomiar dokładnego źródła poprzedniej odmowy](../build/reports/tooltip-map-source-28752-134364111150009629-20261014.txt)
ponownie potwierdził parser OK/1 odnośnik i brak własnej treści popupa.
Raport czasu ma odtąd osobną nazwę, aby nie nadpisywał raportu źródła.

## Mechanizm i bezpieczeństwo odczytu

[map_country_panel_read_scope.inc](../native/map_country_panel_read_scope.inc)
obejmuje tylko istniejące czyste odczyty RPM i parser publicznego tekstu.
W obrębie jednego żądania wspólne adresy korzystają z niezmiennej próbki
przez istniejący [RdsScope](../native/read_dependency_scope.inc).
Zachowano oba pełne dokumenty, porównania i wszystkie warunki tożsamości,
źródła, kraju, strony, widoczności oraz przodków. Przed udostępnieniem wyniku
każda zależność jest sprawdzana dwa razy od nowa w żywej pamięci. Zmiana
wartości lub czytelności odmawia odczytu i usuwa wynik.

Zakres jest lokalny dla wątku i pojedynczego odczytu; nie przechodzi przez
akcję, natywne wywołanie, klatkę obsługi ani następny klawisz. Reentrancy
odmawia; cleanup działa również przy wyjątku. Adapter tooltipów używa
wewnętrznych workers `_sample` wyłącznie w swoim już istniejącym szerszym
zakresie, finalizowanym przez `ttm_source_snapshot`. Sam worker nie publikuje
wyniku tooltipu. Nie zmieniono aktorów przycisków, ABI ani zdarzeń HWND;
optymalizacja nie wymaga nowych wywołań lub dekompilacji Ghidry.

Jeżeli bardzo duży dokument przekroczy limit zakresów/bajtów optymalizacji,
czytnik porzuca całą próbkę i stosuje wcześniejszy pełny odczyt od nowa z
żywej pamięci. Nie wykorzystuje dawnych wartości. Tylko brak pojemności
pozwala na tę drogę: mutacja, zły model, nieczytelność i wyjątek jej nie
uruchamiają. Odczyt dużej Zawartości może więc zachować wcześniejszy koszt;
nie powinien utracić dotychczasowego zakresu obsługi przez limit cache.

## Sprawdzenia i wspólna DLL

- Core: O2/Wall/Wextra/Werror PASS.
- [Wrappery publikacji](../native/map_country_panel_scope_selftest.c):109 PASS,
  obie końcowe mutacje, odmowa worker/read, reentrancy, cleanup wyjątku,
  czyszczenie wyniku oraz świeża droga dużego dokumentu.
- [Rzeczywisty parser i przodkowie](../native/map_country_panel_selftest.c):324 PASS,
  private_reads0/native_calls0.
- ReadDependencyScope366 PASS; nawigacja816 PASS.
- Zawiera gotowe i wcześniej sprawdzone
  [poprawki tekstu tooltipów i zajętości Zasad](tooltipy-tekst-elementu-i-zasady-busy-20261014.md).
  Nie powtarzano tych testów po zmianach samej dokumentacji.

Wspólny artefakt: `build/EU5AccessCore.country-tab-speed-C16788551B7D.dll`.
SHA256 DLL: `C16788551B7D303CC1362FEFDC76B7043E9BF5D5F12E4CC8CC91EAD3D852C3A8`.
SHA256 PDB: `ED50E5E32CEBD546A273DA62FE24E2275C5E625C9534779CC4120B80688950A8`.
Przygotowany, jeszcze niezainstalowany; podczas pomiaru działa7FC2.

Po instalacji: w obszarze Zakładki informacji Góra/Dół wybiera nazwę,
Enter przełącza, oczekiwane „Przełączenie zakładki potwierdzone. Tab
przechodzi do jej treści”, następnie Tab i Góra/Dół czytają pozycje.
Użytkownik oceni odczuwalne opóźnienie. To nie dowodzi jeszcze szybszego
odsłuchu ani działania nowych tooltipów i listy reguł w zainstalowanej DLL.
