# Kopiowanie informacji menu i drzewo Osiągnięć — 2 października 2026

## Zlecenie i zakres

Użytkownik zlecił zamianę dwóch informacji menu na przyciski kopiujące wybraną
wartość do schowka, a następnie drzewo grup rozwijanych Prawą strzałką. Zmiany
dotyczą własnego widoku dostępności. Przyciski Wersja/Suma są wirtualnymi
akcjami rdzenia, nie są nowymi natywnymi widgetami gry. Rozwijanie grup nie
wywołuje wizualnego ToggleCollapsed ani nie modyfikuje pola modelu EU5.
Natywne filtry i Zamknij pozostają przy sprawdzonej drodze HWND/native picker.

## Kopiowanie

`menu_entries.inc` ogłasza dwie pozycje jako Przycisk, z instrukcją Enter
kopiuje. Enter odczytuje aktualny, ścisły `version_label` i kopiuje **samą
wartość** (bez prefiksu Wersja gry/Suma kontrolna), jako CF_UNICODETEXT.
Nie podstawia EXE FileVersion ani historycznej wartości. Menu i właściciel
informacji muszą być nadal potwierdzone; wartość musi zgadzać się z ogłoszoną
pozycją. Maksimum63znaki, świeży klawisz<300ms, pauza/generacja/modifiers,
aktywny HWND/fokus bez modalnego OS okna i powtórzone odczyty menu obowiązują
przed otwarciem schowka i ponownie przed jego opróżnieniem.

`clipboard_text.inc` alokuje własny bufor przed zmianą schowka, używa
OpenClipboard(aktualny HWND gry), EmptyClipboard/SetClipboardData i ponownego
odczytu CF_UNICODETEXT podczas tego samego otwarcia. Weryfikuje długość i treść;
dopiero wtedy mówi „Wersja gry/Suma kontrolna skopiowana do schowka”. Zajęty
schowek i zmiana kontekstu mają osobne komunikaty. Po powodzeniu pamięć należy
do systemu; przy błędzie własna alokacja zwalniana, schowek zamykany.
Nie ma wywołania callbacku gry ani OS wejścia. Użytkownik może wkleić Ctrl+V
w dowolnym miejscu po skopiowaniu; zwykła obsługa kopiowania pozostaje w EU5.

## Drzewo

`AchDocument` zachowuje pełną zweryfikowaną listę modelu, a `achievements_tree.inc`
buduje ograniczony widok indeksów. Początek: oba filtry, zwinięte niepuste
grupy, na końcu Zamknij. Filtr bez wyników ma informację o braku osiągnięć.

| Klawisz | Zachowanie |
| --- | --- |
| Góra/Dół | Poprzedni/następny element widocznego drzewa, bez zawijania |
| Prawa na zwiniętej grupie | Rozwija, zostaje na grupie i ogłasza rozwinięcie |
| Prawa na rozwiniętej grupie | Wchodzi na pierwszy wpis |
| Dół po rozwinięciu | Wybiera pierwszy wpis, dalej kolejne wpisy i grupy |
| Lewa na wpisie | Wraca na jego grupę, pozostawiając ją rozwiniętą |
| Lewa na rozwiniętej grupie | Zwija i pozostaje na grupie |
| Home/End | Pierwszy filtr / Zamknij |
| Enter | Filtry i Zamknij jak dotąd; na grupie instrukcja Prawa/Lewa |
| Escape | Ten sam rzeczywisty Zamknij |

Góra/Dół przechodzą także przez inne rozwinięte grupy, zgodnie z typowym
drzewem. Poziom1/2 i zwinięta/rozwinięta są ogłaszane. Wersja grupowania
dotyczy prezentacji dostępności; treść i liczniki nadal pochodzą z gry.
Zmiana filtra lub nowe otwarcie zaczyna od zwiniętych grup. Przy odświeżeniu
tego samego okna/modelu/filtra zachowujemy rozwinięcie tylko tych samych modeli
grup i wybór tej samej pozycji; utrata wybranego wpisu wraca do jego zachowanej
grupy. Błąd formatu/odczytu wstrzymuje nawigację, nie wybiera przypadkowego wpisu.
Lewa/Prawa są przechwytywane tylko w gotowym drzewie; pauza/modifiers/fokus
i zasady jednego naciśnięcia pozostają, inne konteksty dostają te klawisze.

## Źródła i sprawdzenie techniczne

Wykorzystano istniejące mapowanie GUI/Getters/PdxString, Ghidrę i odwrotną
próbę z `osiagniecia-20261002.md`, bez ponownej pełnej analizy EXE. Nie dodano
nowych wywołań gry; dekompilacja własnej logiki schowka/drzewa nie jest potrzebna.
Nowe lokalne funkcje nie kopiują gry do projektu, nie korzystają z OCR/paneli
ani stale działającego pomocnika. Proxy2s/60s wąskich odczytów zachowane.

Jeden celowany przebieg: buildCore z-Werror PASS,33testy schowka PASS
(prawdziwa pamięć ruchoma, atrapa schowka: nie zmieniono schowka użytkownika),
81testów modelu/formatowania/drzewa PASS,553nawigacji/menu/input PASS.
Testy drzewa obejmują przejścia, krańce, wiele grup, pusty filtr, odświeżenie,
utratę wybranego wpisu, błędną strukturę i granicę1288elementów. Wynik
techniczny nie dowodzi NVDA ani rzeczywistego API schowka w grze.

Core przygotowany: F13AE95A2E1EABD3A05071F6AF6A3E8D6B76231AF2B77596BA62240EF0BA5A41.
Przed wymianą brak EU5, znany EXE142660216B/FileVersion1.0/hashC0DB…3683EF
i manifest4 własnych plików ponownie sprawdzone. Próba ma najpierw potwierdzić
kopiowanie obu wartości, a następnie nawigację drzewa w tej samej sesji.
Instalacja tylkoCoreF13A przy zamkniętej grze i manifest4 zakończona;
kopiaudanej7A66/manifest `build/inprocess-backups/20261002-024435-475/`.
Pierwsza próba kopiowania pliku zatrzymana przez sandbox; ponowiono skrypt
z uprawnieniami, wszystkie jego kontrole przeszły. CheckOnly launchera PASS.
Nowa jednorazowa zgoda terminalowa bez prefix_rule: PID52168,
start00:45:54.467UTC/02:45lokalnie, helper3824limit180s/capture004552-361.
Creation134353755544671703. Użytkownik wkleił rzeczywiście skopiowane wartości
**1.3.11(Pavia)** i **b08d**. To potwierdzenie pierwszego etapu kopiowania,
bez osobnej oceny fizycznego odsłuchu obu potwierdzeń. Wysłano pytanie o próbę
rozwijania, odczytu wpisów, powrotu/zwijania, kolejnej grupy i End→Enter
po zmianie struktury nawigacji.

## Potwierdzenie drzewa i wynik końcowy

Użytkownik odpowiedział **„Wszystko działa”** na próbę Prawa/Dół/Lewa,
zapowiedzi zwinięta/rozwinięta, nazw/opisów, powrotu do grupy/zwijania,
kolejnej grupy i End→Enter. Odczyt menu-discovery potwierdził cały75wierszowy
model. Własne stany drzewa mają testy i tę ocenę użytkownika; nie są stanem
wizualnego GUI ani logiem każdego naciśnięcia.

Kopiowanie wersji00:46:51.819UTC i sumy00:47:03.158 pojawiło się w logu dopiero
po sprawdzeniu zawartości schowka. Użytkownik wkleił obie wartości, więc
powodzenie nie opiera się wyłącznie na API/logu mowy. Fizycznego odsłuchu obu
potwierdzeń kopiowania nie oceniano osobno.

Zamknij po zmianie struktury: pojedynczy token2/ID22,00:49:38.864UTC
na **816 = wątek HWND**, świeże bramki, dispatchwiek16ms, result7,
expired_reason0. Windowlow20=24018 i stabilne menu00:49:39.048,
**184ms później**. Wiek jest mierzony GetTickCount, data menu_action_begin
zapisana po wywołaniu. Brak odrzucenia, błędu czy pełnego skanu w tej próbie.

Przechwyt180s sam zakończony:110klatek/179próbek/133995848B,stderr pusty,
trzy własne logi w `build/reports/eu5-frames-52168-134353755544671703-20261002-004554-516/`.
Zamknij nastąpił po limicie, więc dodatkowo zachowano końcowe własne logi
`build/reports/copy-tree-final-{activation,menu-discovery,startup}-52168.txt`,
bez kolejnego startu/obserwatora. Helper3824 nie działa, EU552168 nadal działa
przy końcowej kontroli. Nie zamykano gry automatycznie.

CoreF13A pozostaje zainstalowany; udany wcześniejszy7A66 i manifest
w `build/inprocess-backups/20261002-024435-475/` (druga kopia z odmowy sandboxu
w024415-221). Pozostałe3 własne pliki zgodne, proxy2s/60s wąskich odczytów
zachowane, brak OCR/paneli i stałego pomocnika. Końcowo tylko dokumentacja,
bez dodatkowych testów, wymiany DLL czy uruchamiania.

Filtry używają poprzednich zweryfikowanych natywnych akcji; nowy reset
rozwinięcia po filtrze ma test syntetyczny, bez osobnej nowej próby użytkownika.
Escape korzysta z tej samej ścieżki Zamknij, bez osobnej próby w tym etapie.
Jedna sesja polskiego wariantu nie dowodzi innych języków/kont/zdobytych wpisów
ani pełnej zgodności NVDA. Obecne zlecenie zakończone. Następny etap po zleceniu
Ustawień: lista zakładek i pierwsza kontrolka, model/Ghidra/próba odwrotna.
