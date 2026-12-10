# Bieżąca spójność zestawu — 7 października 2026

Zlecenie użytkownika: „Sprawdź zgodność obecnego zestawu”. Działająca
CoreDBED, PID19360/creation134358144316662400. Bez ponownego Zastosuj,
zapisu, otwierania panelu lub zmiany zaznaczeń. Każda sonda sprawdziła
tożsamość procesu i EXE C0DB888D…332683EF w bieżącej instalacji Steam.

## Wynik

- Wybrany i aktywny zestaw: ID14. Busy/changed/saved/dirty0, CanApply0.
  Panel zamknięty, gotowe menu, LoadingPhase ABSENT.
- Frontend i backend: po trzy mody, zgodne ID w tej samej sesji oraz
  kolejność wszystkich wpisów. Każdy mod ma jednego członka katalogu.
- Trzy pozycje katalogu DLC mają odpowiadające klucze i zgodne stany
  rzeczywistego gettera modelu/backendu. Nie jest to niezależny pomiar
  wzrokowego checkboxa lub faktycznie załadowanych plików zasobów.
- Backend ma cztery klucze DLC, z czego jeden dodatkowy włączony nie
  występuje w katalogu GUI. Nie ustalono jego rodzaju; nie przedstawiać
  go automatycznie jako brakującego dodatku lub przyczyny dawnej odmowy.
- dap_draft/dap_digest(FALSE) są odczytywane. Dwie pełne próbki z tym
  samym grafem i stanem procesu są identyczne; prywatna nazwa, klucze
  i digest pozostają wyłącznie w pamięci sondy i są czyszczone.
- Agregat problemów +90 jest niepusty. Źródło +70 puste, +80 niepuste.
  Rozpoznanie stałych fraz ostrzeżeń z zainstalowanej PL/EN lokalizacji
  nie ustaliło typu problemu. Zera liczników fraz nie oznaczają braku
  problemów ani potwierdzenia zgodności modów z wersją gry.

Wynik potwierdza spójność **obecnych danych** listy i backendu. Nie dowodzi
zgodności wszystkich modów, kompletności pobrania/zasobów, zapisu na dysku
ani zgodności z oczekiwanym składem w wcześniejszej próbie PID50060.
Dawny prywatny pin po Zastosuj nie został zachowany. Odczyt nowej sesji
nie może odtworzyć jego porównania i nie rozstrzyga wcześniejszego
`dlc_mods_apply_menu_content_unconfirmed`.

## Narzędzia i pochodzenie

`native/dlc_playset_verify_probe.c`: ograniczona odczytowa sonda korzysta
z istniejących dm_snapshot/dmc_sources/dap_state/dap_draft. Backendowe
mod entries +40, stride8, count+4C porównuje z frontendowymi wpisami
VT6507EC0/ID+18/order+1C. ID porównywane tylko wewnątrz tej samej sesji.
Katalog DLC i rzeczywiste checked: istniejący kontrakt2B7D030/2EFED40.
Brak metod gry, inputu, konta, szerokiego skanu i outputu prywatnych
wartości lub hashów. Sonda nie jest zależnością zwykłej dostępności.

Wykorzystano istniejące raporty Ghidry6 października:
dlc-edit-save-and-mod oraz konstruktor2B7C540, sprawdzone z własnymi
instrukcjami dlc-edit-save-complete i dlc-edit-entry-id. Niezależne
instrukcje2F044D7–2F04548 potwierdzają ptr/count/stride8 i pole stanu+4.

Celowana Ghidra12.1.4 w istniejącym TEMP EU5Static, bez importu EXE lub
autoanalizy: ComposePlaysetIssues2B7D220, span21C. Raport ciała wyłącznie
w TEMP/eu5-ghidra-static/dlc-current-issues-builder-20261007.txt;
własne instrukcje w build/reports/dlc-current-issues-builder-instructions-20261007.txt.
Funkcja łączy pola +70 i +80 do +90; przy obu pustych źródłach wraca
bez zerowania agregatu. Tutaj +80 jest niepuste, więc pomiar nie dowodzi
takiego przypadku zachowanego starego agregatu.
Kompilator Java zgłosił AccessDenied dla jednego JAR; sam przebieg Ghidry
zakończył się exit0 i complete=true, a raport zawiera zgodny hash/funkcję.
Wnioski dodatkowo potwierdzone instrukcjami.

Kompilacja sondy Werror; początkowo piaskownica odmówiła kompilacji Zig,
przebieg ponowiono po zgodzie terminalowej. Pomiar klasyfikacji ponowiono
po ustaleniu osobnych źródeł w Ghidrze i poprawce obsługi pustego źródła;
nie powtarzano niezmienionych testów DLL.

Końcowe dowody:

- build/reports/dlc-current-state-19360-20261007.txt
- build/reports/dlc-current-verify-final-19360-20261007.txt

Wcześniejsze verify/verify-issues/verify-sources są etapami diagnostyki;
read0 w verify-sources wynikał z pominiętej obsługi pustego źródła w sondzie,
nie z wykazanego błędu gry. Żaden przebieg nie wywołał akcji EU5.
DLL/konfiguracja bez zmian. Brak nowej funkcji lub próby NVDA w tym etapie.
