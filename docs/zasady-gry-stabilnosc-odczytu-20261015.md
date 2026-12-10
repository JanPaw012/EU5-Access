# Stabilność odczytu Zasad gry — 15 października 2026

Nowsza próba F9F9: Enter działa zwykle, ale raz był wstrzymany na
Historycznym SI; strzałki nadal czasami nie reagują.
[Dalsza poprawka](tooltipy-przodkowie-i-odczyt-zasad-20261015.md) zachowuje
krótko czysty odczyt po BUSY. Poniższy opis F9F9 pozostaje historyczny.

Użytkownik na E64C potwierdził opcje i opis, ale zgłosił niestabilność:
początkowo wstrzymany Enter i kontrole stanu przerywające odczyt strzałkami.
Wspólna CoreF9F9 zawiera tę poprawkę oraz
[własny prefab tooltipu](tooltipy-dziecko-wlasna-warstwa-20261014.md).
Bieżącą instalację i jedną następną próbę opisuje STATUS.

## Źródła problemu i pomiar

Odczytowy rules-tree11988/creation134364765794897386 na potwierdzonym E64C
rozpoznaje WINDOW/state2,284 węzły i dziesięć reguł. Sześć próbek roota
było zgodnych po normalizacji samego licznika klatki. Nie dowodzi to
stabilności odczytu w NVDA.

Kod miał dwie bramki: mgr_current_state w tle i mre_read dla wybranej
reguły. BUSY okna natychmiast wyłączało input i usuwało kolejkę. Hook
przejmował niedostępny Enter i wystawiał enter_unavailable_notice;
worker ogłaszał go później, przerywając mowę. Zajęty odczyt strzałką
korzystał też z komunikatu dla nieudanej akcji.

[Porównawcza sonda](../build/reports/rules-read-timing-11988-134364765794897386-20261014.txt)
mierzy rzeczywiste czyste mp_snapshot/mrc_root_sample/mrc_item_current,
bez dispatch, fokusu lub biletu aktora. Root8693→3065 µs,11044→3597 RPM;
wyniki poprawne i identyczne bajt po bajcie po normalizacji frame.
Surowa próba itemu odmówiła na view_stage4/update8; scoped przeszła
w4008 µs/3993 RPM. To różne chwile: nie przypisujemy temu porównania
treści obu itemów ani współczynnika poprawy ich czasu. Odmowa przy
update była właściwa i nie dowodziła zmiany źródła.

Natywny model i ABI pozostają z celowanych raportów Ghidry w
[kontrakcie Zasad](zasady-gry-odczyt-i-zmiana-20261014.md). Nowa delta
zmienia wyłącznie czysty odczyt i własny kontroler; nie dodaje wywołania
gry, callbacku ani ręcznego layoutu.

## Zmiany

[Kontrola okna](../native/map_rules_state_read_scope.inc) i
[reguła/dokument](../native/map_rules_edit_read_scope.inc) zachowują
dotychczasowe pełne czytniki w jednym scope zależności. Każdy zakres
jest sprawdzany dwukrotnie w żywej pamięci przed zwrotem. Scope nie
przechodzi przez native call, klatkę, kolejny klawisz ani mowę. Zmiana
frame/context168 oznacza BUSY; modelu, ścieżki lub tekstu — odmowę źródła.
Niepełny wynik jest czyszczony także po wyjątku i nieudanym odczycie
dużego dokumentu. Wyłącznie przekroczenie pojemności optymalizacji
uruchamia stary pełny czytnik od nowa, bez starego/częściowego wyniku.
Reentrancy odmawia bez przejęcia cudzego scope. Aktory i ich guards bez zmian.

[Właściciel okna](../native/map_rules_controller.inc) przy BUSY zachowuje
wyłącznie dotychczasowy input lease, bez odnawiania. Hook nadal ma
limit300 ms i zwykłe klawisze nawigacyjne; NVDA, pauza i system pozostają
dostępne. Nie czyta starej wartości, nie mówi i nie działa podczas BUSY.
Anuluje zamiar/potwierdzenie zmiany. Faktyczna utrata źródła lub fokusu
natychmiast odbiera input i usuwa kolejkę.

[Kontroler reguł](../native/map_rules_edit_controller.inc) po świeżym state2
sprawdza wiek oryginalnego klawisza:300 ms lub więcej jest odrzucane.
To pierwsze przetworzenie zachowanego zamiaru, bez ponowienia native akcji.
Pełna reguła jest ponownie sprawdzana przed odczytem lub zmianą. Zajęty
odczyt strzałką/Tabem nie przerywa mowy i nie przesuwa nieodczytanej pozycji.
Jawny Enter/Lewa/Prawa może nadal podać jedną odmowę BUSY. Nie ma
samoczynnego odczytu po odmowie ani przywrócenia potwierdzenia zmiany.

## Sprawdzenia i artefakt

- Core Werror; read_scope64/64, edit_controller595/595, edit_actor88/88,
  navigation816/816 PASS. Wyniki tooltipów map_layer72/engine501 z poprzedniej
  delty pozostają oddzielnymi wynikami; nie powtarzano testów po dokumentacji.
- [Scope fixture](../native/map_rules_read_scope_selftest.c): real RPM,
  model/frame/update, częściowy wynik, pojemność, reentrancy i wyjątek.
- [Wspólny fixture kontrolerów](../native/map_rules_edit_controller_selftest.c):
  opis, strzałki, brak mowy z tła, kolejka przy krótkim BUSY, odmowa klawisza
  300 ms, anulowanie drugiego Entera, utrata źródła/fokusu, deadline/ACK
  i brak automatycznego ponowienia. Bez gry, NVDA i zmiany wartości.
- [DLL](../build/EU5AccessCore.tooltip-rules-stability-F9F94BF6B7FF.dll):
  SHA256 F9F94BF6B7FF59F144A88376ABFA9D94F1F3317BDCF0C8BE0824E848DBF2831A.
- [PDB](../build/EU5AccessCore.tooltip-rules-stability-F9F94BF6B7FF.pdb):
  SHA256 85B74BEB80E1CF0325B4FB5DD187B3529F81A0B49ADC52B8DD93B2DE7063A0A4.

Klawisze bez zmiany. Próba NVDA: Zasady, Tab do Reguł, Enter na opisie
trudności gracza, potem Góra/Dół. Oczekiwane nazwy i wartości bez mowy
z kontroli w tle; bez zmiany wartości w tej próbie. Wygoda/stabilność
wymagają oceny użytkownika, nie potwierdzono wszystkich stron/modalności.

Po zwykłym zamknięciu, świeżej kontroli EXE i manifestu4 zainstalowano F9F9.
Kopia do E64C: build/inprocess-backups/20261014-221307-145/.
Start30: nowa jednorazowa zgoda terminalowa bez prefix_rule; żądanie
2026-10-14T23:04:21.9465749Z, PID32092 od23:04:23.5368500Z,
creation134364926635368500. Świeży Read-EU5TooltipEvidence potwierdził
załadowany F9F9 i zgodne EXE/manifest; przed próbą brak logu tooltipów.
Nie zmieniono zasad/konfiguracji i nie rozpoczęto kampanii.
