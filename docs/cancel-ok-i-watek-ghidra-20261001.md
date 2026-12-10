# Cancel, OK i wątek zamknięcia testera — 1 października 2026

## Wynik

W PID 46944 tester miał `ToolDialog+0x2C = -1`. Zwykłe zamknięcie
przez Escape przeszło przez Cancel i bezpośrednio do zamknięcia okna;
nie wywołało OnClick ani callbacku OK. To wyjaśnia brak trafienia punktu
na OK w poprzednich próbach. Cancel i zamknięcie wykonały się na wątku
**17260**, równym wątkowi głównego HWND EU5.

Nie wdrożono Entera i nie wymieniono żadnej produkcyjnej DLL. Pozostałe
warunki stanu przycisku wymagają dalszego powiązania. To potwierdzenie
drogi Cancel/zamknięcia, nie żywa próba callbacku OK ani odsłuchowy test NVDA.

## Ponownie sprawdzona instalacja

EXE `C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe`
ma 142 660 216 B, FileVersion 1.0 i SHA-256
`C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`.
Hash odczytano ponownie przed analizą; launcher przed próbą sprawdził także
manifest i cztery własne pliki. Zainstalowane proxy 2 s / Core 60 s
wąskich odczytów pozostały bez zmian.

## Rzeczywista dekompilacja Ghidry

Użyto lokalnej **Ghidry 12.1.4 i JDK 21.0.12.1+1**, nie tylko Capstone.
Wcześniejsze skrypty Java uruchamiane przez OSGi nie dawały dekompilacji.
Nowe własne narzędzia `tools/Eu5TargetDecompiler.java` i
`tools/Invoke-EU5TargetGhidra.ps1` wywołują bezpośrednio bibliotekę
Ghidry i jej natywny dekompilator. Odczytano istniejący projekt
`%TEMP%\eu5-ghidra-static\EU5Static`; jego hash sprawdzono niezależnie
w metadanych Program. Nie importowano gry do katalogu projektu EU5 Access.

Wyłączono pełną autoanalizę. W wybranych zakresach odtworzono instrukcje
i funkcje w roboczej transakcji, a po uzyskaniu wyniku transakcję cofnięto.
Nie zapisano zmian programu w bazie. Usuwanie kolidujących definicji funkcji
dotyczy tylko tej transakcji. Raporty i własne źródła zachowano w workspace.
Profile APPDATA/LOCALAPPDATA Javy są procesowe, w `build/tools/ghidra-user`.
Nazwy funkcji w raportach są **etykietami analityka**, nie symbolami gry.

Pierwsze wywołania kompilatora zgłaszały AccessDenied przy zamykaniu JAR
w sandboxie. Przebiegi przyjęte jako źródło wykonano po eskalacji terminalowej.
Poprawiono także typ iteratora i zakresy funkcji; wynik końcowy ma
`decompileCompleted=true` dla wskazanych funkcji.

Raporty:

- `tool-dialog-ghidra-routes-20261001.txt`: Cancel, callback OK,
  zamknięcie okna, wrapper OnClick i opakowanie callbacków przycisków.
- `tool-dialog-ghidra-state-20261001.txt`: filtry zdarzeń i obsługa
  naciśnięcia/zwolnienia, IsVisible i ustawianie widoczności.
- `tool-dialog-ghidra-render-20261001.txt`: obsługa zdarzeń, przechodzenie
  po widgetach i procedura potomków `0x31BE5B0`. Nazwa `RenderWidgetTree`
  w tym raporcie jest robocza: kod obejmuje układ/rozmiary potomków;
  **nie ustalono, że jest pełnym predykatem renderowania/alpha**.

RVA i pseudokod odnoszą się wyłącznie do powyższego EXE. Typy i prototypy
odzyskane przez Ghidrę są częściowe; krytyczne offsety i wywołania porównano
z wcześniejszym dekodowaniem instrukcji, nie przyjęto samego pseudokodu za ABI.

## Różnica dróg

Cancel RVA `0x30FF9E0` sprawdza `dialog+0x2C` względem liczby
`dialog+0x1C`. Poprawny indeks wybiera `vector[index*0x50]+0x48`
i wywołuje slot callbacku `+0x10`. Indeks ujemny lub poza zakresem prowadzi
do `CloseGuiWindow` RVA `0x30DAF70` dla `dialog+0x30`.

Wrapper OnClick RVA `0x3106740` wymaga argumentów systemu bindingów;
nie wolno przekazać mu widgetu zamiast modelu. Rzeczywisty callback modelu
ma vtable `0x6563800`, slot `+0x10` → `0x311AB70`. Ten callback najpierw
wywołuje ewentualny wewnętrzny callback `+0x48` i sprawdza AL, następnie
zamyka okno z `this+8`. W badanym testerze wewnętrzny callback jest pusty.
Zatem funkcją docelową callbacku OK jest to samo zamknięcie, ale drogi
wejścia Cancel i OK pozostają odrębne.

## Celowany pomiar PID 46944

Start po **nowej jednorazowej zgodzie terminalowej**, bez reguły prefiksowej:
**02:28:42 lokalnie**, `2026-10-01T00:28:42.9125746Z`, creation FILETIME
134352881229125746. Raport `tool-dialog-read-20261001-002843-126.txt`.

Potwierdzony łańcuch:

| Obiekt | Adres sesji |
| --- | --- |
| Widget OK | `0x557E207E400` |
| Model ToolDialogButton | `0x55881EF2E90` |
| Callback OK | `0x55881EF2EE0` |
| Okno testera | `0x557E7331500` |
| ToolDialog przy Cancel | `0x557E7270C80` |

Typ modelu 1558 (0x616) zgadzał się z bieżącą rejestracją. Model zawierał
„OK”, callback był związany z tym samym oknem i miał pusty callback wewnętrzny.
Przy trafieniu Cancel dodatkowo sprawdzono, że jego wektor wskazuje ten
sam model, liczba wynosi 1 i właściciel `+0x30` wskazuje to samo okno.

Zmieniona sonda `native/tool_dialog_thread_trace.c` obserwuje cztery punkty
sprzętowe: callback OK, Cancel, CloseGuiWindow i wrapper OnClick. Nie zmienia
kodu, nie wywołuje gry ani nie generuje wejścia. Tymczasowo ustawia rejestry
debugowania wszystkich napotkanych wątków, używa RF przy kontynuacji trafienia,
a przy końcu przywraca zapisane rejestry i odłącza debugger. Limit 120 s.

Raport:

```text
Cancel: matches=1 thread=17260 window_thread=17260 cancel_index=-1
CloseWindow: matches=1 thread=17260 window_thread=17260
elapsed_ms=31485 ok_seen=0 restored=1 detached=1 detach_error=0
ROUTE_SUMMARY ok=0 cancel=1 close=1 onclick=0 cancel_index=-1
menu_recognized=1
```

W obu trafieniach caller RVA `0x817A88`, zgodnie z tail-jumpem z Cancel
do zamknięcia. Log rdzenia: utrata testera **00:29:20.730 UTC**,
rozpoznane menu **00:29:20.834 UTC** (104 ms później). W zachowanym logu
brak pełnego skanu. To czas wykrycia przez rdzeń, nie zmierzony czas renderowania.

Niezależnie obejrzano pełne klatki 009 (00:28:52.165) — tester i odsłonięty
OK — oraz 038 (00:29:21.604) — menu bez testera. Folder
`eu5-frames-46944-134352881229125746-20261001-002843-048/`.
Przechwyt skończył się sam po 120 s: 39 klatek/119 próbek; po utracie
fokusu nie zapisywał klatek. Jego proces zakończył się; nie pozostawiono hosta.
EU5 nadal działało przy ostatnim odczycie, asystent nie zamykał gry.

## Testy i granice

Jeden celowany autotest zmienionej sondy na własnym procesie: cztery trafienia
po jednym, poprawne obiekty, indeks Cancel i wątek, przywrócenie, odłączenie,
normalny koniec fixture — PASS (`tool-dialog-routes-selftest-20261001.txt`).
Potem jedna próba EU5 powyżej. Zmiany późniejszych nazw komunikatów nie
zmieniały punktów ani sterowania. Nie powtarzano testów produkcyjnej nawigacji.
Nie otrzymano osobnej oceny słuchowej nowej funkcji; nowej funkcji nie ma.

**Ustalony wątek:** natywne zamknięcie tego testera odbywa się na wątku HWND,
a nie workerze dostępności. Dla callbacku z pustym wnętrzem wątek HWND jest
uzasadnionym miejscem kontrolowanego wywołania jego operacji docelowej.
Sam callback OK nadal nie był obserwowany w naturalnym kliknięciu. Należy
sprawdzić wywołanie w pierwszej kontrolowanej aktywacji, po domknięciu stanu.
Nie wykonywać go w wątku haka WH_KEYBOARD_LL lub pętli rdzenia.

**Pozostała bramka stanu:** Ghidra potwierdza IsVisible `!(flags & 8)`,
propagację i odrzucanie części zdarzeń przy `flags & 2`. Przycisk ma także
filtr `0x32921B0`: bajty `+0x8E8`, `+0x8EC`, `+0x8F8` oraz obecność
odpowiednich list akcji. Nie jest to uniwersalne IsEnabled. Te pola nie
zostały jeszcze zmierzone dla OK; nie pomijać ich na podstawie widocznego
podpisu. Nie ustalono kompletnego bieżącego zasłonięcia, przejść alpha
ani innych modalnych powierzchni. Warunki Win32 foreground/focus również
muszą być sprawdzone na wątku wykonania.

Jeden następny krok: odczytowo powiązać bieżące bramki zdarzeń i blokujące
warstwy GUI z rzeczywistym OK przed przygotowaniem jego aktywacji Enterem.
Nowy start wymaga świeżej zgody terminalowej; DLL wymieniać tylko przy
zamkniętej grze i z zachowaniem kopii do wycofania.
