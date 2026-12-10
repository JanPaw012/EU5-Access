# Odmowa otwarcia Twórców DB67 — 12 listopada 2026

Stan historyczny poprawki BBFD. Późniejsze otwarcie MCP z ACK, odmowa
powrotu przy własnym tooltipie i wdrożenie pełnego dokumentu/Core2307:
[bieżący raport właścicielski](tworcy-menu-odczyt-db67-20261112.md).

Zainstalowany **CoreBBFD7BF63E28**, EXE DB67/build26377361.
Poprawka uzupełnia dokładny wariant `CPdxGuiFlowContainer` w preflighcie
pickera. Otwarcie i powrót nową DLL pozostają do potwierdzenia w grze.
Pełny dokument Twórców i pozostałe akcje menu nadal czekają na port.

## Rozdzielenie wyników

Użytkownik potwierdził zamknięcie testera w Core55BC, po czym zgłosił odmowę
otwarcia Twórców. Nie określił klawisza zamknięcia testera; nie traktować
tego jako osobnych dowodów obu dróg lub technicznego odczytu callback/ACK.
Potwierdzonego odczytu testera nie trzeba ponownie oceniać.

[Świeży MCP](../build/reports/credits-refusal-mcp-20261112.json) wskazał
PID2396/creation01DD72B5230546F6, zgodny EXE i Core55BC. Menu shown,
oba człony Twórców hidden, ready=true, busy/paused=false, OS foreground
poza grą. Jedna jawna próba `open_credits` została przyjęta, a odczyt
**tego samego ID** zwrócił rejected/picker_refused. Nie ponowiono akcji.
Dispatch zatrzymał się przed press/release. Wbudowane narzędzie MCP miało
stary profil (`invalid_install_manifest`); świeży klient STDIO przeszedł
kontrolę pochodzenia. Nie zmieniano konfiguracji Codex.

## Przyczyna i poprawka

[Sonda przed poprawką](../build/reports/menu-point-probe-runtime-20261112-145914-4323935.json)
przeszła obie niezależne warstwy tooltipów, lecz preflight głównego korzenia
zatrzymał się na VT `D00F5D8`. [PE/RTTI i sloty](../build/reports/menu-point-type-20261112.json)
exact EXE identyfikują `CPdxGuiFlowContainer`, bazę Widget pod offset0,
slot58=`90C8E90`. To ten sam predykat prostokąta Widget, potwierdzony
Ghidrą i instrukcjami w dotychczasowym
[raporcie statycznym](../build/reports/compat-ghidra-compat-db67-20261111-033725-8a2c2da166774cf3be13da63ce8deb63.json).
Preflight wymagał rozpoznanej klasy przed sprawdzeniem granic punktu;
tej klasy brakowało w obu listach dopuszczenia.

[Klasy pickera](../native/db67_stage_picker_zero_window.inc) oraz
[wariant cache](../native/db67_native_preflight.inc) dopuszczają teraz
wyłącznie ten exact VT jako rodzinę geometryczną. Bieżący typ, slot58,
geometria, kontekst, rodzic i cache wciąż podlegają kontroli. Nie dodano
ogólnego pomijania nieznanych klas. Bounds, forced traversal D8&20000,
proof/replay, NativePick, fokus/modalność, HWND/wątek, TTL i ACK pozostają.
Odbiorcy wspólnego preflightu: tester oraz menu/Twórcy; nie dodano akcji.

[Sonda po poprawce](../build/reports/menu-point-probe-runtime-20261112-150058-8020611.json)
przeszła wszystkie trzy powierzchnie: dwa tooltip_root i główny root.
14386 odczytów/175909 B, bez wywołań gry, zdarzeń i logowania tekstu.
Sonda używa własnego modelu transformacji opartego na istniejącej Ghidrze
022116/073422 i instrukcjach. **Nie jest to NativePick ani dowód trafienia
lub otwarcia okna.** Model pozostaje warsztatem odczytowym poza DLL.
Pierwszy przebieg sondy145849 miał własny błąd pustego RDS dla trzeciego
korzenia; poprawiono go przed pomiarem145914 i nie użyto jako dowodu gry.

## Sprawdzenia i instalacja

[Budowa160137-597](../build/db67-stage-20261112/20261112-160137-597/receipt.json):
**69367 PASS /11 fixtures /-Werror**, audyt i link tego samego IR.
Picker208 obejmuje znaną klasę, pominięcie zatrutego dziecka poza punktem,
wymuszone przejście do nieznanego dziecka, błędny slot i sąsiedni VT.
W każdym przypadku zachowano brak prywatnych odczytów. Pozostałe fixtures
obejmują tester, stan, wejście, preflight, propagację, animacje, czytnik,
aktora i worker. Niezmienione MCP zachowuje wcześniejsze28 testów.

SHA256 Core: `BBFD7BF63E28F6B1C4FC64902A69D418D5ACCD7E44A39FB00A78FCFB4D7C8DB6`.
[Instalacja](../build/reports/db67-stage-install-bbfd-20261112.json) sprawdziła
zamkniętą grę, exact EXE, manifest4 własnych plików i kopię do wycofania;
wymieniono tylko Core. Kopia55BC:
`build/inprocess-backups/20261112-150223-5399565-db67`.
Gra nie została uruchomiona i nie jest potrzebna do zakończonych pomiarów.

Następny krok: po uruchomieniu wybrać Twórców strzałkami i nacisnąć Enter.
Oczekiwane „Twórcy otwarci” oraz Wstecz; Enter na Wstecz powinien dać
„Powrót do menu potwierdzony”. Osobny Escape i MCP w tle nadal wymagają
własnego wyniku. Pełny dokument nie należy do tego ograniczonego portu.
