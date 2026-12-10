# Sterowanie EU5 przez asystenta do pomiarów — 5 października 2026

**Aktualizacja28 października:** użytkownik zlecił wdrożenie kanału DLL
i serwera MCP na bazie542F. Bieżący wynik i sprawdzenia zawiera
[raport wdrożenia](mcp-diagnostyka-542f-20261028.md). Poniżej zachowano
wcześniejszą ocenę wykonalności; jej opis „niewdrożone” dotyczy daty oceny.

Użytkownik pyta o możliwość samodzielnego docierania przez asystenta do
jeszcze niedostępnych ekranów. To ocena możliwości, nie zlecenie wdrożenia
nowego kanału ani rozpoczęcia rozgrywki.

## Sprawdzone możliwości i ograniczenia

- Odczytano skill Computer Use oraz jego guidance/confirmations. Moduł
  `@oai/sky` załadował się w Node REPL; odczyt `list_windows()` zakończył się
  poprawnie: 7 okien, bez kandydata EU5. Osobny odczyt procesów dał zeroEU5.
  Nie aktywowano okien, nie wysyłano wejścia i nie uruchamiano gry.
- Narzędzie udostępnia obrazy okien oraz kliknięcia. Może pomóc przy
  jednoznacznie widocznych kontrolkach, bez wymagania ręcznego OCR użytkownika.
  Nie sprawdzono jeszcze obrazu ani reakcji EU5 na takie sterowanie. Dostępność
  systemowego drzewa UI Automation gry także nie jest potwierdzona.
- `native/new_game_input.inc:7` i jego wywołanie w hooku rdzenia celowo blokują
  syntetyczny Enter w gotowym, aktywnym kontekście mapy, drzewa i treści mapy;
  Nowa gra blokuje także Spację. Nie przedstawiać wysyłania klawiszy narzędziem
  Windows jako działającej drogi aktywacji tych ekranów. Nie usuwać tej ochrony
  jedynie po to, aby umożliwić automatyzację.
- Obecne sondy `menu_activation_probe.c` i `inprocess_live_diagnostic.c` są
  wyłącznie odczytowe. Rdzeń ma wewnętrzny transport żądań na wątek HWND
  (`tester_activation.inc:488`), lecz nie ma przygotowanego kanału poleceń
  diagnostycznych dla asystenta. Samo wysłanie z zewnątrz zarejestrowanego
  komunikatu okna nie tworzy ani nie upoważnia resident ActivationRequest.

## Proponowana droga projektu — jeszcze niewdrożona

Dodać ograniczony tryb diagnostyczny własnej DLL, przyjmujący wyłącznie
nazwane, wcześniej powiązane akcje: otwarcie określonego okna, wybór
zweryfikowanego elementu i powrót. Polecenie ma przejść przez istniejącą
kontrolę bieżącego modelu, widoczności, aktywności, zasłonięcia, fokusu i
właściwego wątku. Wynik potwierdzać zmianą rzeczywistego GUI. Błędu nie
ponawiać automatycznie. Nie przyjmować dowolnych adresów funkcji lub widgetów.

Jednorazowe narzędzie diagnostyczne może przekazać polecenie i zakończyć
działanie; zwykła dostępność nadal pozostaje wewnątrz EU5 bez stałego procesu
pomocniczego. Kanał nie powinien publikować treści prywatnych pól ani danych
konta. Nowe, nieznane callbacki wymagają celowanej analizy istniejących
raportów/Ghidry i pomiaru; samo rozpoznanie podpisu nie pozwala ich wywołać.

Taka droga pozwoli przygotowywać otwarcie i powrót przed pełnym odczytem
wnętrza nowego panelu. Computer Use może uzupełniać ją dla przycisków
jednoznacznie rozpoznanych w świeżym obrazie; bez zgadywania współrzędnych i
bez polegania na natywnym Tab/Enter gry. Nie automatyzować logowania ani
innych dialogów uwierzytelnienia przez Computer Use.

Każdy start EU5 przez asystenta nadal wymaga nowej jednorazowej zgody
terminalowej bez reguły prefiksowej. Przed wymianą DLL wymagane zamknięta
gra, zgodny EXE/manifest i kopia do wycofania. Samo pytanie o możliwość
sterowania nie upoważnia do uruchomienia kampanii, dołączenia do sesji ani
wysłania operacji konta.

## Zakres tego etapu

Audyt źródeł i odczyt dostępności narzędzia Windows; bez nowej Ghidry, zmian
kodu/config/DLL, kompilacji, testów funkcji lub próby NVDA. Wynik nie dowodzi
jeszcze działającego sterowania EU5 przez asystenta.

Następny krok po zleceniu wdrożenia: przygotować jeden kanał diagnostyczny
otwierający znany panel, z potwierdzeniem jego stanu i kontrolowanym powrotem.

## Lokalny MCP do pomiarów

Ocena z28 października2026. Użytkownik chce ograniczyć ręczne otwieranie okien podczas pomiarów,
pozostawiając sobie odbiór rzeczywistej obsługi i NVDA. Poniżej jest
zweryfikowana ocena wykonalności i wstępny zakres, **bez implementacji**,
rejestracji serwera, zmiany konfiguracji Codex lub instalacji DLL.

Oficjalna dokumentacja OpenAI opisuje połączenia Codex z lokalnym MCP
przez STDIO i konfigurację projektową lub użytkownika:
[Model Context Protocol](https://learn.chatgpt.com/docs/extend/mcp?surface=cli).
Potwierdza to możliwość transportu. Nie potwierdza gotowego sterownika EU5.
Przedstawiony niżej most do DLL jest projektem EU5 Access.

Docelowy przepływ: asystent →lokalny serwer MCP →lokalny IPC →broker
diagnostyczny wewnątrz EU5 →istniejący aktor HWND →świeże potwierdzenie GUI.
MCP służy tylko podczas prac; zwykła dostępność nadal działa w DLL bez
uruchomionego serwera. Kierunek ten nie wymaga nowego czytnika podpisów
z BE00/93E3; może bazować na rodzinie542F.

### Pierwszy zakres do zaimplementowania

Jeden jawny cykl: `status` →`open_credits` →odczyt metadanych/pomiar
→`back_from_credits` →`status`. Każda akcja jest osobnym poleceniem,
a asystent sprawdza wynik przed następnym krokiem. Bez samoczynnych
sekwencji otwierania i bez ponawiania po odmowie lub timeout.

Istnieją rozpoznane menu ID8, przycisk Wstecz, pełne zdarzenia na HWND,
resident ActivationRequest i kontrole wyniku w pętli DLL. Brakuje:

- Lokalnego IPC, np. named pipe bieżącego użytkownika, i sesji związanej
  z PID/czasem utworzenia, wersją Core, identyfikatorem polecenia oraz terminem.
- Brokera tworzącego własny request z aktualnie rozpoznanego stanu.
  Zewnętrzny proces nie tworzy resident żądania samym komunikatem Win32.
- Osobnego dopuszczania żądań diagnostycznych. Obecny `post_activation`
  wymaga świeżego fizycznego klawisza; wpisanie bieżącego GetTickCount
  w key_tick nie jest poprawną implementacją nowego pochodzenia polecenia.
- Jednego właściciela wykonania i odbioru rezultatu. Istniejący
  `poll_ok_activation` konsumuje wynik; MCP nie może być drugim konsumentem.
- Statusu per request_id: przyjęto, wysłano zdarzenie, potwierdzono GUI,
  odmowa lub skutek niepotwierdzony. Odczyt statusu nie wykonuje akcji drugi raz.

Polecenia przyjmują nazwy paneli i zatwierdzone identyfikatory; nie adresy,
RVA, dowolny callback ani ogólne wysyłanie klawiszy. Fokus, stan okna,
modalność, disabled, tożsamość, sesja i Ctrl+Shift+F12 nadal obowiązują.
Po timeout po dispatch nie wolno twierdzić, że nic się nie wydarzyło.
Metadane pomiarów nie zawierają wartości konta, edytorów ani zapisów.
Start EU5 pozostaje poza tym API i wymaga osobnej zgody terminalowej;
kampania, sesje sieciowe i operacje konta są poza pierwszym zakresem.

### Gdy pełna obsługa badanego okna nie działa

Do otwarcia i zamknięcia nie trzeba najpierw kończyć pełnego czytnika
dokumentu lub nawigacji NVDA. Potrzebny jest mały osobny kontrakt przycisku,
powierzchni docelowej i powrotu. Dla Twórców istniejący `credits_snapshot`
pomaga sprawdzić zewnętrzny przycisk i stan panelu. ACK musi jednak
potwierdzać obie części Twórców niezależnie od sukcesu parsowania dokumentu.
Obecna obsługa zachowuje okno dokumentu po jego poprawnym załadowaniu;
kanał badawczy wymaga wcześniejszego wąskiego rozpoznania tej części.

To pozwoli asystentowi samodzielnie wykonywać wiele pomiarów mimo
niegotowego odczytu wnętrza panelu. Nie umożliwia dowolnego wejścia do
nierozpoznanego GUI: nieznane otwarcie, powrót lub blokada wymagają analizy
i osobnego pomiaru. Ewentualny Computer Use pozostaje osobną drogą
wymagającą świeżego obrazu i sprawdzenia zgodności z EU5, a nie fallbackiem
do zgadywanych współrzędnych lub syntetycznego Entera.

MCP może przejąć czynności pomiarowe i techniczne potwierdzanie stanów.
Użytkownik nadal ocenia mowę, wygodę i rzeczywiste skróty klawiaturowe:
wywołanie polecenia diagnostycznego nie testuje fizycznej drogi klawisza.
Nie wdrożono ani nie przetestowano jeszcze tego kanału z grą.
