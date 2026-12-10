# Osiągnięcia — badanie i prototyp, 2 października 2026

## Pochodzenie i zakres

Ponownie sprawdzony EXE: instalacja Steam Europa Universalis V, build24187685,
SHA256 `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`.
Odczyt aktywnego EU5 override `game/main_menu/gui/achievements/jomini_achievements_window.gui`
oraz współdzielonych typów; ogólny wariant jomini ma inne filtry i nie opisuje
tego okna menu głównego. Plików gry nie kopiowano do projektu.

Odrębnie zatwierdzony start diagnostyczny: PID27540, creation134353668834610845,
22:21:23.461UTC/00:21lokalnie. Użytkownik potwierdził otwarcie, filtr zdobytych,
powrót do wszystkich i zamknięcie Escape z działającym menu. Własna sonda tylko
czytała ograniczone poddrzewo oraz zidentyfikowaną tablicę modeli; bez metod gry,
debuggera, wejścia, zapisów czy skanowania całego procesu.

## Fakty z GUI i próby odwrotnej

- Wszystkie: 75 wpisów, pięć grup — 13,10,22,26,4. 1822 węzły,252 textboxy,
  325 przycisków (większość to pomocnicze kontrolki scrollArea, także ukryte).
- Dwa widoczne filtry: Pokaż wszystkie osiągnięcia i Pokaż zdobyte osiągnięcia.
  Possible jest ukryty w tym menu; nie ma pola wyszukiwania w aktywnym override.
- Każdy wpis ma rzeczywistą nazwę, opis i komplementarne widgety locked/unlocked.
  Nie ma OnClick na samym wpisie osiągnięcia. Dodatkowe ikony/DLC/warunki możliwe
  do zdobycia nie mają jeszcze wystarczającego mapowania dla tej funkcji.
- Model i teksty zostają po zamknięciu. Ten sam window przechodzi z low20
  0x24000 do0x24018. Alpha1/1 i obecność nie wystarczają.
- Po wyborze zdobytych model.filter=2, widocznych modelowych wpisów zero;
  172 węzły,27 textboxów,25 przycisków. Pięć pustych grup pozostaje. Napis
  „Ta lista jest pusta” nadal jest ukryty: warunek sprawdza listę grup,
  nie sumę osiągnięć w nich. Dostępność ma określać brak wyników z modelu,
  a nie ogłaszać ukryty textbox. Użytkownik przypuszczał związek z niezdobytymi
  osiągnięciami; próba filtra potwierdziła zerową liczbę zdobytych w tej sesji.
- Powrót do wszystkich przywrócił filter0 i75. Zamknięcie niezależnie
  potwierdzone przez użytkownika; model zachował filter0 ipełną zawartość.

Raporty: `build/reports/achievements-{restored,unlocked}-27540-20261002.txt`,
odpowiednie `*-model-*`, `achievements-closed-model-27540-20261002.txt`.
Pierwszy `achievements-open-*` ma błędną konwersję UTF8 stdout do PowerShell;
do pisowni stosować późniejszy restored z jawnym UTF8 i obraz, nie uszkodzone
znaki z pierwszego raportu. Obraz klienta: capture27540, klatka067.

## Ghidra i instrukcje zgodnego EXE

Celowana rzeczywista Ghidra12.1.4 w istniejącym projekcie TEMP, transakcje
wycofywane; bez pełnej autoanalizy. Wnioski sprawdzane Capstone i żywym modelem.
Raporty `achievements-model-ghidra-20261002.txt`,
`achievements-actions-ghidra-20261002.txt`,
`achievements-live-model-ghidra-20261002.txt` oraz raporty instrukcji.

| Model / metoda | Ustalenie |
| --- | --- |
| AchievementWindow ctor1F5BBD0 | vt642FD80, właściciel GUI+28, PdxString nazwy+40, grupa adapter+58 vt642FB58 |
| Rejestracja1F607E0 | vector listenerów manager+60, rekord72B, model+0, callback vt642F588+8, jego owner+16 |
| Singleton manager1F6AFC0 | wskaźnik globalny RVA8357198; w pomiarze dwa różne window modele, wybór przez dokładny owner+28 |
| ShowAll / ShouldShowAll | wrapper1F5F2E0/1F5F420, leaf1F5D3C0/1F5D400; filter uint32+78=0 |
| ShowUnlocked / ShouldShowUnlocked | wrapper1F5F360/1F5F4A0, leaf1F5D3E0/1F5D420; filter+78=2 |
| Grupy | array+60/count+6C wwindow, stride0x78, vt642FB08, PdxString nazwy+20 |
| IsCollapsed / ToggleCollapsed | 1F5F010/1F5F130, byte group+8; nie używać samej korelacji flag jako dowodu |
| All / Visible wgrupie | array+48/count+54 stride0x80 GUIAchievement; visible pointers+60/count+6C |
| GUIAchievement GetName / GetDescription | wrapper1F5F6D0/1F5F6F0, leaf6B3B10/6B37A0 zwracają PdxString+8/+18 |
| GetAchievement | wrapper1F5F990 zwraca pointer GUIAchievement+0 |
| IsUnlocked | wrapper1F5F5F0 bierze Achievement+10, virtual+28; żywy vt65459F0, getter19636D0 czyta byte API+40 |

Stan zdobycia nie jest zgadywany z licznika ani stałym „niezdobyte”. Wariant
gettera i wartość0/1 muszą być potwierdzone przy odczycie konkretnego wpisu.
Controller i akcje nadal działają wewnątrz EU5 na istniejącym wątku HWND.

## Prototyp i trwająca próba

Kod: `achievements_content.inc`, rozbudowany transport/menu_activation/AutoRun,
sonda `achievements_probe.c`, autotest `achievements_selftest.c`.
Lista logiczna: dwa filtry, informacyjne nagłówki grup i osiągnięcia (nazwa,
stan, opis), ostatni Zamknij. Cała filtrowana lista niezależnie od viewportu
i wzrokowego zwinięcia; samych przycisków zwijania ani scrollbars nie wystawia.
Enter na filtrze/przycisku, Escape na Zamknij; tekst nie ma akcji.
Zasłonięcie sprawdza silnikowy picker przy rzeczywistym prostokącie kontrolki,
bez wprowadzania OS input. Wynik filtra wymaga stanu0/2 i świeżej listy;
zamknięcie wymaga ukrytego tego samego window i stabilnego menu.

Jednorazowy celowany build/test: 30 osiągnięć,538 istniejącej nawigacji,
152 transportu/guardów aktywacji PASS. To syntetyczne testy, nie ocena NVDA.
Po małej korekcie nieprzerywania komunikatu filtra ponowna kompilacja,
bez ponawiania tych samych niezmienionych testów; próba EU5 sprawdza wynik.

Pierwszy prototyp Core6B4290EBEE1ECCD40BF21488F2FF6236D45BF330C97529777CC3779852408A18
zainstalowany przy sprawdzonej zamkniętej grze, EXE i4 własnych plikach.
Kopia poprzedniego6179 i manifestu: `build/inprocess-backups/20261002-004937-209/`.
Jednorazowa zgoda terminalowa bez prefix_rule: PID17540,
creation134353686102291156, start22:50:10.229UTC/00:50lokalnie, HWNDthread15316.
Użytkownik zgłosił odrzucenie modelu, później odrzucenie odczytu listy.
Odczytowa sonda nowych helperów potwierdziła layout/model i5grup,
ale document_load odrzucił zawartość. Przyczyna jest diagnozowana;
nie deklarować działającej listy ani zaakceptowanego prototypu.

Przyczyna: błędne policzenie stride z dekompilacji. `longlong* +0x10` oznacza
128B, nie rozmiar80B odczytanego bloku metadanych. Drugi wpis miał offset128,
więc był poprawnie odczytywany, lecz odrzucany przez błędną kontrolę członkostwa.
Poprawiono stride na0x80, zachowując kontrolę granic/tożsamości. W osobnym
odczycie tego samego otwartego okna poprawiona sonda potwierdziła dokładnie
75wierszy/83pozycje i delta128 we wszystkich pięciu grupach. Nie zapisywała
do procesu. Raport: `achievements-integration-corrected-17540-20261002.txt`.
Dodano test drugiego rekordu+128, błędnego+80, krańca tablicy i pustej grupy.
Komunikat odrzucenia modelu ma1s na stabilizację po otwarciu; bramki są aktywne
od pierwszego odczytu i w tym czasie klawisze listy nie są przechwytywane.

Poprawka Core0B381103B8DA95A02963697FE3F2C616C25DE7CC1FC25822F113D6A646956E3D
zainstalowana przy ponownie sprawdzonej zamkniętej grze/EXE/manifest4.
Kopia prototypu6B42: `build/inprocess-backups/20261002-010102-436/`;
ostatnia udana wersja Twórców6179 nadal w004937-209. Poprawiony test36 PASS;
nie ponawiano niezmienionych testów538/152 ani startupu/proxy.
PID17540/capture18232 zakończone: helper104klatki/179próbek/128088946B,stderr pusty.
Następny świeżo zatwierdzony start: PID28512,23:01:37.305UTC/01:01lokalnie,
capture40360limit180s. CheckOnly pinów nowej DLL zgodny.

## Odczyt potwierdzony; odrzucenia aktywacji i poprawka

W PID28512 użytkownik potwierdził odczyt listy. Enter na filtrze zdobytych
i Zamknij zgłaszał wygaśnięcie albo zmianę fokusu. Żądania dotarły do HWNDthread
25016, powiązanie modeli/managerów zostało odczytane; wynik ACT_EXPIRED=4
nastąpił wewnątrz menu_checked_call, przed zdarzeniem native. Token6 przeszedł
pierwszą końcową bramkę i zapis menu_action_begin, lecz druga odrzuciła akcję.
Starszy log nie rozróżniał czasu, fokusu i zmiany modelu — koszt walidacji jest
hipotezą, nie zmierzonym jeszcze powodem tych odrzuceń.
Końcowe własne logi: `achievements-first-read-{activation,menu-discovery,startup}-28512.txt`.
Użytkownik potwierdził także działanie Wyjdź z menu; token10/id9 miał wynik7
na tym samym wątku, 23:16:08.546UTC. To osobne potwierdzenie tej akcji.

Dodano menu_picker.inc: liniowe przejście ograniczone do4096węzłów widocznego
korzenia, grupowany odczyt nagłówka, dwa odczyty listy z powtórnym nagłówkiem,
odwrotne powiązania każdego dziecka (także ukrytego), odrzucenie duplikatów/cykli
przez ograniczoną tablicę, kontrola funkcji z cache tylko na czas jednego
przejścia. Picker gry nadal sprawdza zasłonięcie; stan/model/fokus powtarzane
bezpośrednio przed akcją. **Nie wydłużono ani nie odnawiano limitu500ms.**
Usunięto synchroniczny zapis pliku pomiędzy końcowymi bramkami a wykonaniem.
menu_action_begin jest teraz emitowany po powrocie wywołania, gdy przekroczyło
bramki; nie interpretować daty zapisu jako dokładnego czasu rozpoczęcia.
Nowy menu_validation zapisuje wiek żądania po kolejnych etapach i wiek dispatch;
UINT32_MAX oznacza nieosiągnięty etap. expired_reason:1fokus/okno,2modyfikator,
3pauza,4generacja,5czas,6ponowny stan/model. Logi powstają po próbie.

Celowane sprawdzenie:29testów drzewa (ukryte/błędne dziecko, cykl/duplikat,
nieprawidłowy kod/material, zmiana listy, limity głębokości/węzłów) PASS.
Pełne własne4096węzłów:16896odczytów,1kontrola wspólnego adresu kodu,16ms.
To pomiar fixture z ReadProcessMemory w swoim procesie, nie pomiar EU5.
Transport/bramki wraz z rozróżnieniem powodów:159PASS. BuildCore z-Werror PASS;
nie ponawiano niezmienionego startupu/proxy/listy36/538. Corepoprawki:
7A663CF089D8CF15625CE23B9A086CBDDC94E954AE975ACFD2AC89A924750A60.
Przed instalacją użytkownik zamknął grę, brak eu5 ponownie sprawdzony;
EXEhashC0DB…3683EF, FileVersion1.0/142660216B i manifest4 zgodne.

Instalacja tylkoCore7A66 zakończona; kopia0B38 i manifestu
`build/inprocess-backups/20261002-011959-042/`. CheckOnly nowego pinowania PASS.
Nowa jednorazowa zgoda terminalowa bez prefix_rule: PID23984,
creation134353741195601091,start00:21:59.560UTC/02:21lokalnie,
helper13488limit180s.

## Udana próba aktywacji i stan końcowy

Użytkownik potwierdził „Wszystkie 3 akcje działają”: filtr zdobytych, powrót
wszystkich i End→Enter Zamknij/menu. Każdy odpowiada osobnemu tokenowi2/3/4
na **HWNDthread27780**. Granularny log ma expired_reason0 i result7. Czasowy
limit500ms nie zmienił się; wiek dispatch47/32/31ms. GetTickCount ma zgrubną
rozdzielczość, zera między etapami nie oznaczają braku ich kosztu.

- 00:22:24.732–734UTC token2/ID18: native ShowUnlocked, następnie
  filter2/świeże0wierszy potwierdzone00:22:24.812 (około80ms).
- 00:22:32.076–077UTC token3/ID17: ShowAll, filter0/świeże75wierszy
  potwierdzone00:22:32.162 (około86ms).
- 00:23:08.967UTC token4/ID22: Zamknij, ten sam windowlow20=24018
  i stabilne menu00:23:09.142 (**175ms**).

menu_action_begin jest zapisywany po wywołaniu, zatem daty pliku nie są
dokładnym timestampem wejścia do engine. Wiek dispatch jest przechwycony
w pamięci przed wywołaniem. Dodatkowe otwarcie i drugie zamknięcie token6
również potwierdzone w logu; nie ustalono użytego klawisza, więc nie przypisuj
tej obserwacji Enterowi/Escape. Escape korzysta z tej samej ścieżki Zamknij,
bez osobnej próby użytkownika w tym etapie.

Raporty i niezależny obraz: `build/reports/eu5-frames-23984-134353741195601091-20261002-002159-669/`.
activation-23984.txt, menu-discovery-23984.txt; klatki026 (puste grupy0/0),
033 (rzeczywiste wpisy po Wszystkie),070 (okno zniknęło/menu).
Nie było ACT_EXPIRED, błędu native ani pełnego skanu w tej próbie.
Zmiana usunęła problem; poprzedni log nie podawał powodu1..6 i nie dowodzi
jednoznacznie, która stara bramka odrzucała każdy token. Fizycznego odsłuchu
każdej wypowiedzi osobno nie oceniano; użytkownik potwierdził działanie akcji.

Ograniczony przechwyt sam zakończył180s:52klatki,179próbek,62676274B,
stderr pusty, trzy własne logi skopiowane. Helper13488 zakończony,
EU5PID23984 nadal działa przy końcowej kontroli. Nie ma stałego pomocnika.
Core7A66 pozostaje zainstalowany,0B38 do wycofania w011959-042;
ostatni ukończony Twórcy6179 w004937-209. Po udanej próbie tylko dokumentacja,
bez dodatkowej wymiany DLL, testów czy uruchomienia.

Lista jest logiczna, nie zależy od wzrokowego zwinięcia i viewportu; puste
grupy pomija, a wynik0 ma informację „Brak osiągnięć spełniających wybrany filtr”.
Brak próby konta z faktycznie zdobytymi osiągnięciami, innych języków/układów,
nieustalonych ikon/DLC/predykatów z tooltipów. Jedna udana sesja nie dowodzi
pełnej zgodności NVDA. Następny konkretny etap, po kolejnym zleceniu Ustawień:
powiązanie zakładek i pierwszej kontrolki z modelem, Ghidrą i próbą odwrotną.
Nie powtarzać udanej próby Osiągnięć tylko dla ponownego potwierdzenia.
