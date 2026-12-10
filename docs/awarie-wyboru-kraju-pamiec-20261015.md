# Dwie awarie ładowania wyboru państwa — 15 października 2026

Po instalacji D0C4 użytkownik zgłosił dwie awarie podczas ładowania
wyboru państwa. Nie doszło do nowej próby tooltipu ani Zasad gry.
Asystent nie ponawiał startu, nie kończył procesów i nie zmieniał ustawień.

## Dowody z chwili awarii

Raporty pozostają w oryginalnym katalogu crashes gry:
Europa Universalis V20261015_195257 i Europa Universalis V20261015_195606.
Odpowiadają godzinom 21:52:57 i 21:56:07 czasu polskiego.

[Odczyt systemu](../build/reports/crash-system-D0C4-20261015.txt) potwierdził
znany EXE, wszystkie cztery własne pliki i zainstalowany D0C4; aktualnie
zero EU5. Oba zdarzenia Windows Resource-Exhaustion-Detector/2004
pokrywają się z awariami, drugie ostrzeżenie powstało około 10 s przed dumpem:

| Zdarzenie UTC | Commit systemu / limit, bajty | SteelSeriesCaptureSvc.exe, bajty | eu5.exe, bajty |
| --- | --- | --- | --- |
| 19:52:57.9785248 | 136632524800 / 136647503872 | 92646649856 | 10424590336 |
| 19:55:56.5496298 | 136392417280 / 136647503872 | 92875399168 | 9204080640 |

Do limitu pozostawało odpowiednio około 14 MiB i 243 MiB.
SteelSeries zajmował około 86–87 GiB, a EU5 około 8,6–9,7 GiB.
To pamięć zadeklarowana (commit), obejmująca zobowiązanie RAM/pagefile;
nie oznacza 87 GiB fizycznego RAM. Komputer ma około 32 GB RAM.

Po obu awariach EU5 nie działała, a aktualny SteelSeriesCaptureSvc/PID28520
nadal miał 93492678656 bajtów private memory, około 87 GiB.
Bieżący pomiar nie jest próbką z chwili awarii; historyczne wartości wyżej
pochodzą z zapisanych zdarzeń Windows, a nie z późniejszego Get-Process.
Nie odczytywano tytułów okien, argumentów procesów ani prywatnych treści.

## Zrzuty i ograniczenia

[Odczyt offline](../tools/read_eu5_crashes_20261015.py) nie kopiuje dumpów,
ustawień ani bajtów gry do projektu. Zapisuje jedynie metadane modułów,
znane symbole i adresy względem modułów w
[raporcie](../build/reports/crash-metadata-D0C4-20261015.txt).
Identyfikator RSDS Core w obu dumpach zgadza się z dokładnym D0C4.
Oba zrzuty nie mają ExceptionStream, więc nie podajemy domniemanego kodu
wyjątku. Kandydaci adresów ze stosu nie są odtworzonym call stackiem.

Raportowane ramki exception.txt przechodzą przez tę samą ścieżkę
6AC5F0/5B09230, a niższe funkcje ładowania różnią się między próbami.
Eksporty typu NVSDK_NGX_D3D12_Shutdown1 lub AK::WriteBytesMem::Size są
jedynie kotwicami do obliczenia RVA; ich nazwy nie ustalają przyczyny.
Wyznaczono granice funkcji z pdata zgodnego EXE, bez eksportu kodu.

Podjęto celowaną próbę Ghidry w istniejącym TEMP; narzędzie odmówiło
GHIDRA_TEMP_PROJECT_MISSING. Katalog EU5Static.rep i wcześniejsze raporty
są obecne, ale brak markera EU5Static.gpr. Nie tworzono projektu zastępczego,
nie wykonano nowej dekompilacji ani pełnej autoanalizy. Nie oznaczamy
tej próby jako dowodu błędu alokacji w konkretnej funkcji.

Wyczerpanie commit jest potwierdzone i silnie wspiera przyczynę zasobową.
Głównym konsumentem jest osobny proces SteelSeries, także po zamknięciu gry.
Nie dowodzi to całkowitego braku błędów DLL ani nie zastępuje następnej
próby przy dostępnej pamięci. Brak podstaw do automatycznego wycofania D0C4.

## Następny krok

Poproszono użytkownika o zwykłe zamknięcie SteelSeries i potwierdzenie.
Potem jeden odczyt stanu procesu/pamięci; nie kończyć go automatycznie,
nie zmieniać konfiguracji przechwytywania/pagefile. Powrót do próby EU5
dopiero po zwolnieniu pamięci. Każdy start asystenta wymaga nowej,
jednorazowej zgody terminalowej bez prefix_rule. Start31 wykorzystany.

Nie zmieniono kodu funkcji DLL i nie powtarzano jej testów.

## Zwolnienie pamięci i osobne wyłączenie Moments

Użytkownik zakończył proces Moments, który zajmował najwięcej pamięci.
Pozostawia całe GG, ponieważ potrzebuje obsługi słuchawek. Asystent nie
kończył żadnego procesu. Nowy odczyt CurrentOnly potwierdził zeroEU5,
brak SteelSeriesCaptureSvc oraz działające GG/Engine/Sonar.
[Raport](../build/reports/memory-after-moments-20261015.txt): wolny fizyczny
RAM18023236 KiB (około17,2 GiB), free virtual36751832 KiB (około35 GiB).
Limit virtual zmniejszył się; nie utożsamiać różnicy limitów z samym spadkiem
zużycia. SteelSeriesMoments nadal istnieje, private34869248 bajtów,
więc samo zakończenie dużego procesu nie dowodzi trwałego wyłączenia modułu.

Sprawdzono15 października oficjalną instrukcję
[Turning off Moments](https://support.steelseries.com/hc/en-us/articles/48589408010125-Turning-off-Moments):
w sekcji Moments rozwinąć menu w prawym górnym rogu i wybrać
„Turn off Moments”. Wyłącza to zarówno przechwytywanie, jak i przegląd
dawnych klipów; instrukcja nie wymaga zamknięcia GG ani Sonara/Engine.
[Dodatkowe wyjaśnienie producenta](https://support.steelseries.com/hc/en-us/articles/360060414552-Will-inactive-apps-in-GG-effect-performance-even-though-I-don-t-use-them)
wskazuje wyłączanie poszczególnych aplikacji w GG, zamiast samego zamykania
okna. Nie utożsamiać wyłączenia samego auto-clip lub nakładki z tym przełącznikiem.

Asystent podał ścieżkę, nie zmieniał konfiguracji. Aktualny krok w STATUS.
