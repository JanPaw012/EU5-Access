# Lokalny MCP diagnostyczny EU5 Access

Serwer `server.py` działa przez STDIO, używa wyłącznie biblioteki standardowej
Pythona 3.12 i nie potrzebuje klucza API. Codex uruchamia go jako swój proces
narzędziowy. Nie uruchamia EU5. Zwykła dostępność DLL nie zależy od serwera.

Konfigurację Codex zapisuje się osobno, za zgodą na zmianę poza projektem:

```toml
[mcp_servers.eu5_access]
command = '%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe'
args = ['-B', '%USERPROFILE%\Documents\Codex\EU5 Access\tools\mcp_eu5\server.py']
startup_timeout_sec = 10
tool_timeout_sec = 10
```

Serwer domyślnie sprawdza `build/inprocess-install.json` i znaną instalację
Steam. `--manifest` oraz `--game-exe` są parametrami uruchomienia serwera,
nie argumentami narzędzi MCP. Nie ma ogólnego dostępu do ścieżek, pamięci,
callbacków, klawiszy ani współrzędnych.

11 listopada2026: profile pochodzenia wiążą exact EXE C0DB z tagiem
`542F-diagnostic-v1-20261028`, a DB67 z `DB67-stage-menu-credits-v1-20261111`.
Zamiana tagów albo nieznany EXE daje odmowę. Core362D został zainstalowany
dla DB67; zakres to menu ID1–9 i akcje Twórcy/Wstecz. Pełny dokument i inne
okna czekają na port. 28 testów serwera PASS, w tym własny named pipe;
runtime MCP nowego Core nie został jeszcze potwierdzony.
Proces serwera działający przed zmianą źródeł musi wczytać je ponownie;
jednorazowy klient poniżej zawsze uruchamia świeży proces.

## Narzędzia

- `eu5_status`: odczyt sesji i metadanych rozpoznanego procesu EU5.
- `eu5_metadata`: świeży stan menu i obu części Twórców, pauza, fokus,
  zajętość, gotowość. Bez treści konta, edytorów, zapisów lub dokumentu.
- `eu5_focus_game`: jedna jawna próba przekazania fokusu rozpoznanej grze.
  Windows może odmówić. Nie otwiera okna ani nie ponawia automatycznie.
- `eu5_open_credits`: znana akcja menu ID8 przez broker DLL i aktora HWND.
- `eu5_back_from_credits`: rzeczywisty przycisk Wstecz w Twórcach.
- `eu5_request_status`: odczyt rezultatu wcześniejszego polecenia bez akcji.

Po `eu5_status` należy przekazać dokładną `session`. Każda mutacja wymaga
nowego `request_id` (32 znaki szesnastkowe). `queued` i `dispatched` nie są
potwierdzeniem skutku. Dopiero `acked` oznacza potwierdzony wynik GUI.
Po utracie odpowiedzi lub timeout należy pytać o **ten sam request_id**,
bez ponowienia mutacji z nowym ID. DLL zachowuje do128 receiptów przez całą
sesję; limit nie usuwa wcześniejszych ID, a odmawia nowych akcji.

Jedno polecenie na połączenie named pipe, ASCII/tab z zakończeniem LF,
do512 B żądania i1024 B odpowiedzi. Pipe:
`\\.\pipe\EU5Access.Diagnostic.v1.<PID>`. DLL sprawdza SID klienta;
klient sprawdza PID właściciela pipe, ścieżkę EXE, czas utworzenia procesu,
ścieżkę załadowanego modułu Core, hash EXE i czterech własnych plików
wobec manifestu oraz identyfikator wersji bridge. Hash pliku na dysku
nie jest deklaracją hashowania mapowania kodu w pamięci.

`snapshot/stale` zwraca `fresh:false` bez dawnych flag GUI. Błędy nie
odsyłają treści wejścia ani częściowego payloadu. Wynik `outcome_unknown`
zachowuje sesję i ID żądania. Brak gry lub stare Core daje odmowę, bez
próby ich uruchamiania albo wymiany.

## Jednorazowy klient terminalowy

`client.py` uruchamia tylko proces serwera, wykonuje prawdziwe MCP
`initialize` → `notifications/initialized` → pojedyncze `tools/call`
i zamyka proces serwera. Można go użyć, zanim Codex odświeży listę narzędzi.

```powershell
& '%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe' -B .\tools\mcp_eu5\client.py status
```

Dalsze osobne polecenia to `focus_game`, `open_credits`, `metadata`,
`back_from_credits` z `--session <session>`. `request_status` wymaga
dodatkowo `--request-id <oryginalne_ID>`. Dla nowej mutacji klient może
wygenerować ID przed wysłaniem; wypisuje je także po utracie odpowiedzi.
`list` pokazuje katalog narzędzi, bez kontaktu z grą.

## Sprawdzenia i źródła protokołu

`test_mcp.py` testuje JSON-RPC/STDIO, walidację sesji i payloadu,
odmowy/proweniencję, duplikaty ID i utratę odpowiedzi. Cztery próby Windows
korzystają z named pipe własnego procesu, nigdy z procesu EU5.

```powershell
& '%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe' -B .\tools\mcp_eu5\test_mcp.py -v
```

Implementowany podzbiór MCP udostępnia capability `tools` w protokole
inicjalizowanym2025-11-25 oraz zgodne starsze wersje2024-11-05,
2025-03-26 i2025-06-18. Nie deklaruje zasobów, promptów, samplingu ani
zadań asynchronicznych. Podstawy:
[STDIO](https://modelcontextprotocol.io/specification/2025-11-25/basic/transports),
[inicjalizacja](https://modelcontextprotocol.io/specification/2025-11-25/basic/lifecycle),
[narzędzia](https://modelcontextprotocol.io/specification/2025-11-25/server/tools).
Jednorazowe przekazanie prawa do fokusu używa
[AllowSetForegroundWindow](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-allowsetforegroundwindow)
wyłącznie ze zweryfikowanym PID; właściwy wynik potwierdza DLL.

Próby fixtures i IPC nie dowodzą jeszcze działania z EU5 lub odbioru NVDA.
Status wdrożenia i odbioru należy sprawdzać w głównym STATUS projektu.
