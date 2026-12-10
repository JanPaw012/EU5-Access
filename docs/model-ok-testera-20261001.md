# Model przycisku OK testera — badanie rozpoczęte 1 października 2026

## Zakres i instalacja

Etap prowadzi do jednej akcji: zamknięcia rzeczywistego testera przez jego OK.
Nie zmieniono zainstalowanych DLL i nie dodano aktywacji Enterem. Nie przywrócono
OCR ani paneli. Tymczasowa sonda jest odczytowa, nie wywołuje funkcji gry,
nie instaluje hooków i nie wykonuje szerokiego skanu pamięci.

Bieżącą instalację ponownie odczytano: `C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe`,
142 660 216 B, FileVersion 1.0, SHA-256
`C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`.
Manifest Steam wskazuje buildid 24187685. Podczas pierwszego odczytu gra była
zamknięta. Przed każdym startem launcher ponownie kontroluje EXE, manifest i
cztery własne pliki; każdy start wymaga odrębnej zgody terminalowej, bez prefiksu.

## Ustalenia statyczne

W GUI gry `ToolDialog.Buttons` tworzy listę, której element ma
`ToolDialogButton.Text` i `ToolDialogButton.OnClick`. Sam podpis nie identyfikuje
modelu. Wrapper OnClick RVA `0x3106740` bierze callback z modelu `+0x48` i wywołuje
jego virtual `+0x10`. Nadal nie wolno przekazywać temu wrapperowi widgetu.

Getter Buttons RVA `0x3106850` tworzy adapter wektora przy `ToolDialog+0x10`.
Metody adaptera `0x3121FC0` i `0x3121B40` wyliczają elementy o kroku **0x50**.
`0x31220A0` buduje deskryptor pozycji i zapisuje źródłowy wektor w jego `+0xD8`.
Ta struktura jest inna niż widget i jego pole flag `+0xD8`.

Mapa właściwości widgetu zaczyna się przy `+0x1A8`; tablica przy `+0x1B0`, maska
przy `+0x1BC`, rozszerzenie przy `+0x1C0`. Getter pozycji `0x30E8350` używa klucza
RVA `0x75F3FF8`. Getter modelu listy `0x30E5C40` używa `0x75ED470`; właściwość
kontekstu danych używa `0x75ED6E8` (`0xC50460`). Getter rozróżnia dane wpisane
w rekordzie od pośrednich przez najmłodszy bit klucza/typu. Sonda raportuje
surowe wartości; jej pole `id` dla właściwości **nie jest** dowodem identyfikatora
typu ToolDialogButton. W szczególności liczba wyglądająca jak adres może być
fragmentem wskaźnika, a inne bajty mogą być dopełnieniem.

`ToolDialog.Cancel` prowadzi do `0x30FF9E0`: sprawdza indeks `dialog+0x2C`
względem liczby przycisków `+0x1C`, wybiera `vector[index*0x50]` i wywołuje ten
sam slot callbacku `+0x10`; dla niepoprawnego indeksu ma odrębną drogę zamknięcia.
Nie zakładamy bez odczytu, że Escape i OK zawsze są równoważne.

`0x30FF710` opakowuje callback przycisku obiektem z vtable RVA `0x6563800`.
Jego slot `+0x10` to `0x311AB70`: gdy istnieje wewnętrzny callback `this+0x48`,
wywołuje go i sprawdza wynik AL. Dopiero przy sukcesie (lub braku callbacku)
wywołuje `0x30DAF70` dla okna z `this+8`. Bezpośrednie zamknięcie okna pomijałoby
tę sekwencję. Wywołania, ABI i wymagany wątek nie zostały jeszcze sprawdzone
w próbie aktywacji.

Źródła: własne raporty `build/reports/tool-dialog-*.txt` oraz
`tool-dialog-bindings-20261001.json`, wytworzone z hash-pinned EXE przez
`tools/survey_gui_flags.py`, `survey_gui_api.py` i nowe `survey_native_refs.py`.
Capstone pochodzi z lokalnego koła dostarczonego z przenośną Ghidrą;
użyto Capstone, nie dekompilacji Ghidry. Nie skopiowano EXE ani zasobów gry.

## Odczytowa próba PID 12400

Start po jednorazowej zgodzie: **01:34:30 lokalnie**, creation FILETIME
134352848709142650. Sonda `native/tool_dialog_probe.c` otwiera proces tylko
do odczytu/zapytania/synchronizacji, kontroluje hash EXE i odkrywa dialog przez
wąskie korzenie. Stosuje produkcyjne sprawdzenia tożsamości i relacji
rodzic/dziecko, przed i po odczycie. Maksymalny czas to 90 s; przechwyt obrazu
ma osobny limit 120 s. Żaden z nich nie jest zależnością zwykłej dostępności.

Rozpoznano OK `0x5A94807B400`, w jednoelementowej liście pod
`0x5A94D3E6E00`, w oknie `0x5A94D331800`. OK i cały łańcuch do
`_tools_dialog_` miały bity 3 (ukrycie) i 1 (wyłączenie) wyzerowane. Flagi
znormalizowane: OK 0x4000, trzy kontenery 0x4020, okno 0x24900,
`_tools_dialog_` 0x4120. To tylko ten stan i jeden pomiar; samo wyzerowanie
bitów nie rozstrzyga zasłonięcia ani kompletnego warunku akcji.

Raport `build/reports/tool-dialog-read-20260930-233430-992.txt` kończy się
`TESTER_IDENTITY_STABLE` i po 56 766 ms `TESTER_GONE_MENU_RECOGNIZED`.
Pierwszy log rdzenia ma zmianę korzeni 1→2, potem końcową utratę dialogu
23:35:27.902 UTC i menu 23:35:28.007 UTC. Nie przypisujemy zmiany 1→2 zamknięciu.
Brak szerokiego skanu w zachowanym logu.

Niezależnie obejrzano klatkę 007 (23:34:38.307–38.367 UTC): tester i czytelny,
niezasłonięty OK. Klatka 057 (23:35:28.837–28.891 UTC): menu bez testera.
Obraz pokazuje wersję 1.3.11(Pavia); końcową sumę b08d. To obserwacje sesji.
Folder: `build/reports/eu5-frames-12400-134352848709142650-20260930-233431-186/`.
Przechwyt zakończył się automatycznie: 58 klatek, 119 próbek. Użytkownikowi
polecono odczekać i zamknąć Escape; nie otrzymano osobnej relacji odsłuchowej
tej próby ani śladu rzeczywistego klawisza. To nie próba aktywacji OK.

## Uzupełniona próba PID 448

Start po nowej zgodzie: **01:41:34 lokalnie**, creation FILETIME
134352852945532331. Raport `tool-dialog-read-20260930-234134-781.txt` potwierdził
ten sam układ i flagi, na nowych adresach. Widget OK `0x5E18407B400`
miał właściwość indeksu zero. Rodzic-lista wskazywał obiekt `0x5E1841B9000`,
którego tablica rekordów `+0x90` ma liczbę `+0x9C = 1`.
Jedyny rekord `0x5E225EF0B90` wskazuje **ten sam widget OK** w `+0` oraz
obiekt `0x5E225EF2E90` w `+8`; payload zaczyna się przy `+0x10` od zera.
To silniejsze powiązanie strukturalne niż podobny tekst.

Pierwsza wersja rozszerzenia próbowała odczytać `record+0x10` jako pointer;
wartość zero odrzucono, niczego nie wywołano. Dalsza analiza konstrukcji
deskryptora wskazuje źródłowy wektor w `descriptor+0xD8` i indeks w payload.
Przygotowano `EU5AccessToolDialogProbeDeep.exe`, który odczytuje ten łańcuch
i raportuje model/callback wyłącznie jako kandydatów do dalszej walidacji.
Dodatkowa próba Deep w już działającym PID 448 rozpoczęła się po zamknięciu
testera; nie uzyskała jego danych i została zatrzymana Ctrl+C. Nie odczytywano
zapisanych starych adresów. Gra nie została tym zatrzymana.

Sonda główna potwierdziła powrót menu po 36 766 ms. Przechwyt zakończył się
automatycznie: 37 klatek, 120 próbek, z kopiami dwóch logów.
Folder `eu5-frames-448-134352852945532331-20260930-234134-797/`.
Nie uzyskano jeszcze dowodu wątku callbacku.

## Trzecia próba PID 25040 — rzeczywisty model i callback

Start po nowej zgodzie: **01:52:39 lokalnie**, creation FILETIME
134352859596519317. Raport `tool-dialog-read-20260930-235239-865.txt`
rozstrzygnął wcześniejszą hipotezę: obiekt z `record+8` jest **bezpośrednio
natywnym modelem ToolDialogButton**, a nie deskryptorem adaptera. Opis
deskryptora w poprzedniej sekcji dokumentuje nietrafioną hipotezę.

Widget OK `0x3294C07E400` odpowiada jedynemu rekordowi listy
`0x329EFEF1E00`: `record+0` to ten sam widget, `record+8` wskazuje model
`0x329EFEF2E90`, znacznik wariantu `+0x38` wynosi 1, typ `+0x40` to 0x616.
Model zawiera mały napis „OK” o długości 2 oraz callback w `+0x48`:
`0x329EFEF2EE0`. Callback ma vtable RVA `0x6563800`; slot `+0x10`
wskazuje `0x311AB70`. Jego właściciel `+8` to **to samo okno testera**
`0x32951331800`, a wewnętrzny callback `+0x48` jest pusty.
To łańcuch rzeczywistych wskaźników, bez wywołania funkcji gry.

Poprawiona sonda sprawdza też zgodność typu rekordu z bieżącą zarejestrowaną
wartością ToolDialogButton przy RVA `0x844E208`, stabilność odczytu oraz
jednoelementową listę. Ta dodatkowa bramka czeka jeszcze na próbę żywą.
Surowy odczyt widgetu `+0xE8` nie jest wartością alpha; raport skorygowano
na `raw_E8`. Nie używać go jako dowodu widoczności.

Sonda zakończyła się po limicie 90 s. Osobny przechwyt zakończył się sam
po 120 s: 102 klatki, 119 próbek, kopie logów. Log wskazuje końcową utratę
testera o 23:54:22.957 UTC i rozpoznanie menu o 23:54:23.061.
Nie jest to wynik aktywacji OK. Próba pomiaru wątku w już działającym PID
odmówiła działania (`TRACE_REFUSED_NO_VERIFIED_MODEL`), ponieważ tester
był już zamknięty; debugger nie został podłączony.

## Tymczasowy pomiar wątku i następna bramka

`native/tool_dialog_thread_trace.c` czeka na tester przez wąskie odczyty,
sprawdza model, a następnie na najwyżej 120 s podłącza debugger z punktem
sprzętowym przy `0x311AB70`. Nie zapisuje kodu, nie wywołuje gry i nie
generuje wejścia. **Tymczasowo zmienia rejestry debugowania wątków**;
przy końcu przywraca je i odłącza debugger. Nie jest zależnością dostępności.
Rzeczywiste zamknięcie Escape ma pozwolić porównać RCX callbacku z modelem
i ID wątku z wątkiem głównego HWND, następnie potwierdzić rozpoznane menu.
Nie zakładamy przed pomiarem, że te wątki są jednakowe.

Autotest na własnym procesie diagnostycznym potwierdził przechwycenie
właściwego obiektu/wątku, przywrócenie rejestrów, odłączenie i normalny
koniec procesu (`tool-dialog-thread-selftest-20261001.txt`). Nie jest
testem EU5 ani NVDA. `Start-EU5ToolDialogReadTrial.ps1 -Trace` wymaga
nowej zgody na jeden start i nie wymienia DLL.

Następny krok: rozróżnić drogi Cancel i OK oraz zmierzyć właściwy wątek.
Pełne warunki widoczności, aktywności, zasłonięcia i modalności
nadal wymagają ustalenia; same wyzerowane bity ukrycia/wyłączenia nie
wystarczają. **Enter pozostaje wyłączony do przejścia tych bramek.**

Kompilacje sond odbyły się z ostrzeżeniami jako błędami. Jedna pierwsza próba
zatrzymała się na odmowie dostępu do cache Zig; ponowiono ją z eskalacją.
Nie uruchamiano ponownie testów produkcyjnej nawigacji, bo jej kod się nie zmienił.

## Pomiary debuggera PID 28544 i 12364

PID 28544: start **02:10:16 lokalnie**, creation FILETIME
134352870162997237, raport `tool-dialog-read-20261001-001016-435.txt`.
Potwierdzono wszystkie bramki modelu, w tym zarejestrowany typ **1558 (0x616)**.
Pomiar nie trafił callbacku w 60 s; `restored=1 detached=1 detach_error=0`.
Końcowe zniknięcie testera w logu o 00:11:28.448 UTC nastąpiło już po limicie.
Menu o 00:11:28.552. Przechwyt sam się zakończył (61 klatek/119 próbek).
Nie rozstrzyga to żadnej z dróg zamknięcia.

PID 12364: nowy osobno zatwierdzony start **02:13:22 lokalnie**, creation
FILETIME 134352872029801824, raport `tool-dialog-read-20261001-001323-131.txt`.
Potwierdzono model `0x32373EF2E90`, callback `0x32373EF2EE0`, właściciela
`0x322D7331800` i typ 0x616. Pomiar trwał **120 031 ms**, zakończył się
bez trafienia, z poprawnym przywróceniem i odłączeniem. Tym razem tester
zniknął o **00:14:06.012 UTC**, a menu rozpoznano o **00:14:06.119**,
jeszcze w oknie pomiaru. Niezależnie obejrzana klatka 043 o
00:14:06.512 pokazuje menu bez testera. Nie rejestrowano samego klawisza.

To negatywna obserwacja callbacku OK podczas zamknięcia, a nie dowód
na konkretny wątek lub pewność, że Escape zawsze omija OK. Statyczny Cancel
ma drogę bez callbacku przy niepoprawnym indeksie. Z tego powodu nie wolno
uznać wcześniejszego planu „Escape wywoła OK” za potwierdzony. Kolejny
pomiar powinien rozróżnić Cancel, zamknięcie okna i OK, zamiast powtarzać
ten sam punkt. Nie dodano aktywacji ani nie zmieniono produkcyjnych DLL.

Autotest debuggera początkowo wykrył błędne zamykanie uchwytów należących
do zdarzeń Windows. Poprawiono użycie własnych duplikatów i usuwanie
zakończonych wątków. Końcowy test miał `match=1 same_thread=1 restored=1
detached=1 fixture_exit=0`. Tę wersję użyto w obu próbach EU5 powyżej.
Definicja button_default i button_common_template została odczytana z
bieżących main_menu/gui/shared/main_menu_buttons.gui oraz
loading_screen/gui/shared/defaults.gui. Nie znaleziono w tych użytych
szablonach jawnego warunku enabled; to nie dowodzi bieżącej aktywności.
