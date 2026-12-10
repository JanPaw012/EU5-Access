# Artefakt 17D9: koszt tooltipów i diagnostyka odmowy powrotu

20 października 2026, kompilacja zakończona 03:04:28 UTC. Wersja zainstalowana
05:10 lokalnie po osobnej zgodzie. Pierwsza próba NVDA dziecka Religii nadal
daje timeout; obecnie na polecenie użytkownika wyłącznie zbieramy dane.

- Core SHA-256: `17D98BBBBBACF1554EBEFEEA62B5DBCABA56738C7FC166D112E3DAAE64E7B350`, SizeOfImage 9764864.
- [DLL](../build/EU5AccessCore.lobby-stabilization-17D98BBBBBAC.dll) i [metadane](../build/reports/lobby-stabilization-artifact-17D98BBBBBAC-20261020.json).
- Hash metadanych: `CD2CF6354BFB4F32C219874D3C3AE12B9F66CCCCDA063A8549C7D85FFE9B62C3`.
- Core Werror, 14 zestawów C: 10130 PASS; parser: 465 PASS; razem **10595 PASS**.

Wersja zachowuje [zakres C473](tooltipy-read-cost-C473-20261020-artefakt.md).
Dodaje wyłącznie małą diagnostykę po rzeczywistej odmowie obu Mode przy
zamknięciu Zasad i świeżo potwierdzonym block1. Odczyt listy właściciela
popupów ma limit 3 ms, 48 zakresów, 384 bajtów i dwóch modeli, z dwoma
końcowymi sprawdzeniami. Brak aktualnych danych zeruje payload. Log zawiera
tylko liczby i `activation_proof=0`; wynik nie zmienia odmowy akcji.

Wznowienie z C473 wykorzystało zgodne checkpointy niezmienionych jednostek.
Core i zmienione zależności skompilowano ponownie; actual-Core retired
104/104 obejmuje 41 nowych sprawdzeń samplera oraz kontrolę ich wyniku.
Builder pozostał niezmieniony. Audyt końcowy jest osobnym odczytem hashów,
bez powtórnych testów.

[Audyt](../build/reports/lobby-stabilization-audit-17D98BBBBBAC-20261020.json)
PASS: 432 zgodne hashe przed/po/obecnie, closure206, 35 jawnych dopuszczonych
zmian, 384 bazowe C/H/INC bez zmian. Potwierdzono wszystkie30 checkpointów,
w tym9 kompilacji i10 testów odziedziczonych z C473. Audyt nie uruchamiał
testów. SHA raportu: `DEEAAA6A2886E79361B603E30E18F9D0F30FD8501A7ED4AA2A5223CDB50F17D6`.

Instalacja: closed/EXE1.0/C0DB/manifest4/pliki4 PASS; kopia94AD i manifestu
w `build/inprocess-backups/20261020-051021-424-tooltip-read-cost-07cee31d/`.
Start nie był częścią instalacji. Po osobnej jednorazowej zgodzie
[start50](../build/reports/tooltip-read-cost-start-20261020-50.json) wykonał
jeden start20 października15:01:15 UTC. PID49028/creation134369820776835771,
loadedCore17D9, EXE i cztery pliki zgodne. Start50 zużyty, bez automatycznego
wejścia lub kampanii. Wynik NVDA dziecka Religii: nadal timeout.
[Odczyt logów 17D9](tooltipy-koszt-i-powroty-20261020.md#runtime-17d9--wyłącznie-zbieranie-danych)
potwierdził dwa żądania dziecka, memo hits i nadal wiele pełnych proofów,
sync31 oraz oczekiwanie na gotową klatkę z odmową POST identity5.
Szczegółowa klauzula odmowy pozostaje niepotwierdzona; nie przygotowano poprawki.

[MRI20](zestawy-admission-20261020.md) potwierdził metadane otwartych
Zestawów, lecz nie odbiorcę ich Escape. Właściciel lobby miał zero popupów
przy block0; do wyjaśnienia odmowy Zasad nadal potrzebny jest stan block1.
Powroty, Anuluj i pełne operacje zestawów nie są przedstawiane jako naprawione.

Następna próba: rzeczywisty odczyt tooltipu w dotychczasowym terminie,
następnie analiza jego kosztu i przyczyny ewentualnej odmowy. Osobne zgody
na wymianę DLL oraz start50. Kampania pozostaje poza zakresem.
