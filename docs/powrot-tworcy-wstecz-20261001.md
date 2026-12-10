# Escape przez rzeczywiste Wstecz panelu Twórcy — 1 października 2026

## Zgłoszenie i zakres

Użytkownik potwierdził poprawne zachowanie Osiągnięć oraz otwarcie Twórców
Enterem. Natywny Escape nie zamknął panelu Twórcy; ręczny OCR i kliknięcie
Wstecz przywróciły menu. Polecenie dalszej pracy obejmuje ten konkretny
powrót. Odczyt treści Twórców i obsługa innych nowych okien pozostają odłożone.

## Powiązanie i pomiar odwrotny

Odczytano aktualny `game/main_menu/gui/frontend_credits.gui`: główny widok
`JominiFrontEndCreditsView`, dziecko `mainmenu_load`, właściwy button_regular
z podpisem CREDITS_BACK i action_tooltip `FrontEndCreditsView.OnBack`.
Ma także zagnieżdżony button nazwany `back_button`, z tą samą akcją. Nie mylić
z `JominiCreditsWindow` przewijającym treść i przyciskami szybkości/pauzy.

PID **5640**, creation **134353604328024666**, zgodny EXE hash C0DB…3683EF,
baza 0x7FF7642D0000. Własny `menu_activation_probe.c` wykonał ograniczone,
odczytowe snapshoty, bez debuggera, wywołań metod gry, zapisu pamięci lub wejścia.
Użytkownik sam otworzył panel, następnie zamknął go Wstecz i potwierdził menu.

| Element tej sesji | Adres / dowód |
| --- | --- |
| View | 0x422A012C000, vtable RVA 0x6315CE8 |
| Właściwy przycisk Wstecz | 0x422A0158400, vtable 0x631BF20 |
| Jego ikona back_button | 0x422A0159000, rodzic = właściwy button |
| Podpis | 0x4229FCDEA00, rzeczywiste „Wstecz”, właściciel = właściwy button |
| Manager / single model | 0x422A01A0000 / 0x4229FF7D240 |
| Tożsamość modelu | vtable 0x631D9B8, +0x10 = właściwy button, index 0 |
| Kontekst / root widoku | 0x4224E2C2300 / 0x4224E43A200 |
| Otwarty view | raw D8 0x6020, alpha 1/1; button 0x4000, alpha 1/1 |
| Po Wstecz | view 0x6038, alpha 0/1; button 0x4008, alpha 1/0 |

Root i przodkowie pozostały te same. W obu odczytach pięć list priorytetowych
było pustych, a focus/pending/capture/drag zerowe. D8 & 8, zniknięcie alpha
oraz powrót menu stanowią wynik odwrotny; sama obecność obiektów nie dowodzi
widoczności. Niezależna klatka `069-20261001-203503-081.jpg` z poprzedniej
próby pokazuje cały ekran Twórców i przycisk Wstecz w lewym górnym rogu.
Powiadomienia Codex nie zasłaniają tego przycisku. Dane:

- `build/reports/credits-state-open-5640-20261001.txt`;
- `build/reports/credits-state-open-context-5640-20261001.txt`;
- `build/reports/credits-state-closed-5640-20261001.txt`.

Adresów sesji nie przenosi się do DLL. Ghidra 12.1.4 wcześniej zdekompilowała
używany teraz handler buttonu, akcje press/release, warunki managera oraz
rzeczywisty model 0x631D9B8. DB8070/DB80E0 sprawdzają deskryptor właściciela,
DB8390 wykonuje jego action_tooltip. [Raporty i ABI](aktywacja-menu-ghidra-20261001.md).
GUI + żywy właściciel modelu + struktura identyfikują właściwe Wstecz;
sam napis lub vtable nie wystarczają.

## Kod

`native/credits_back.inc` odszukuje dokładny widok w znanych korzeniach,
sprawdza jednoznaczny inner back_button, jego rodzica, dziewięć typów i
wzajemnych relacji do root oraz rzeczywisty podpis. Czyta najwyżej 64 węzły
poddrzewa tego widoku i stałe listy korzeni, bez pełnego skanu.

Otwarty, aktywny panel uzbraja **wyłącznie Escape**. Nawigacja menu za nim jest
wstrzymana. Poza panelem oraz podczas pauzy Escape przechodzi do gry.
Pierwsza zapowiedź: „Twórcy. Escape aktywuje rzeczywisty przycisk Wstecz
i wraca do menu”. Jeden Escape przekazuje Wstecz na wątek HWND, tym samym
transportem co menu. Target ponawia tożsamość, model/właściciela, enabled,
alpha przodków, warstwy obu kontekstów, fokus, capture/drag i tooltipy.
Silnikowy picker kontroluje zasłonięcie rzeczywistego prostokąta; nie wykonuje
kliknięcia. Native button handler wywołuje press/release i właściwą akcję.
Nie wysyłamy natywnego Tab/Enter/Escape ani systemowego wejścia.

Sukces wymaga ukrytego **tego samego** panelu i stabilnego rozpoznania menu,
z wcześniejszymi bramkami listy. Dopiero wtedy zapowiedź „Panel Twórcy
zamknięty przyciskiem Wstecz”, dalej lista i strzałki. Limit potwierdzenia 3 s,
transport 500 ms, błędy nie prowadzą do zgadywania lub ponownej akcji.

## Testy przed instalacją

Celowy końcowy przebieg `build-inprocess.ps1 -SelfTest`: PASS 7 eksportów,
proxy 2062 ms, 510 nawigacji, 19 korzeni, **128** aktywacji/polityk klawiszy,
SEH caught=1. Sprawdzono Escape tylko w właściwym trybie, brak przejęcia
trwającego natywnego przytrzymania, brak powtarzania akcji i jednorazowy
transport Wstecz na rzeczywisty wątek własnego HWND. Fixture nie potwierdza
aktywacji w EU5 ani odsłuchu NVDA. Ostatni przebieg obejmuje też blokady
fokusu/capture/drag i warstw obu kontekstów.

Build Core: `0EC7DFAF9B8CC82575B5E93483F33B12A6B0D3E1CC199F160C55B636D3D86A43`.

## Nieudana pierwsza próba i poprawka

Powyższy build zainstalowano przy zamkniętej grze, z kopią E87D…84C4E
w `build/inprocess-backups/20261001-230634-546/`. Po jednorazowej zgodzie
terminalowej wystartował PID **29496**, creation **134353624273077129**,
`2026-10-01T21:07:07.3077129Z`. Enter na Twórcy wykonał jedno wywołanie
na wątku HWND **18604** o 21:07:52.642–643 (token 1, ID 8, wynik 7).
Użytkownik zgłosił, że Escape pozostawił panel otwarty. Brak wywołania
Wstecz w logu; nie zaliczamy tej próby jako sukcesu.

Odczytowy pomiar wykazał `credits_snapshot=1`, `native_surface=1`,
`menu_action_state=0`. Tożsamość/model/właściciel, alpha i flagi wszystkich
przodków, listy akcji, fokus i warstwy były zgodne. Porównanie brakującego
pola wskazało, że menu.panel i Twórcy mają **ten sam kontekst 0x35D343D2A00**.
Kod błędnie wymagał ich rozdzielenia. Wcześniejsze sformułowanie
„drugi kontekst” opisywało root widoku bez dowodu różnicy względem menu;
nie należy traktować go jako ustalonej właściwości.

Raporty: `credits-binding-failed-29496-20261001.txt`,
`credits-gates-complete-29496-20261001.txt`, `credits-context-29496-20261001.txt`.
Szeroka diagnostyczna enumeracja drzewa GUI zatrzymała się bezpiecznie na
2048 węzłach (kod 7); sam snapshot właściwego Wstecz mieści się w limicie 64.
Następne odczyty dotyczyły tylko jego bramek. Nie wykonano callbacku,
zapisu pamięci ani wejścia. Przechwyt 15204 zakończył się sam po 180 s,
57 klatek / 179 próbek / 60 948 883 B, stderr pusty, trzy logi skopiowane
do `build/reports/eu5-frames-29496-134353624273077129-20261001-210707-542/`.

Poprawka enumeruje wszystkie znane korzenie, dopuszcza współdzielenie
kontekstu przez menu i panel, a fokus/capture/drag oraz pięć list warstw
sprawdza także w pozostałych rzeczywistych kontekstach. Test zasłonięcia
obejmuje ich rzeczywiste tooltip_root, bez ponownego wskazywania menu.panel
jako rzekomo drugiego kontekstu. Brak gotowości Wstecz dostaje jednorazowy
zrozumiały komunikat i log odrzucenia.

Końcowy przebieg po poprawce: PASS 7 eksportów, proxy 2032 ms, 510 nawigacji,
19 korzeni, **152** aktywacji/bramek oraz SEH caught=1. Nowe przypadki
sprawdzają oba warianty aktywnego kontekstu i blokady drugiego korzenia.
Fixture nadal nie jest próbą EU5/NVDA.

Core **F5CC48AEC2B84EA4FEB011265F78357D5D0891E59402311BD9FC435F32F6155B**
zainstalowano po ponownym sprawdzeniu zamkniętej gry, zgodnego EXE oraz
czterech własnych plików. Kopia 0EC7…D86A43 i manifestu:
`build/inprocess-backups/20261001-231736-743/`. Najbliższa wcześniejsza
wersja z częściowo potwierdzoną aktywacją menu E87 jest w kopii 230634-546.

## Udana ponowna próba

Nowa jednorazowa zgoda terminalowa, bez prefiksu, dopuściła PID **27352**,
creation **134353630896941757**, start `2026-10-01T21:18:09.6941757Z`
(23:18:09 lokalnie). Jedno otwarcie Twórców i jedno Wstecz:

| Zdarzenie | UTC | Wątek / token / wynik |
| --- | --- | --- |
| Enter na Twórcy | 21:18:52.302–304 | 22768 = HWND, token 1, ID 8, wynik 7 |
| Escape → rzeczywisty Wstecz | 21:18:53.124–125 | 22768 = HWND, token 2, ID 16, wynik 7 |
| Ukryty panel + stabilne menu | 21:18:53.455 | worker 32564, potwierdzenie; **330 ms** po wyniku Wstecz |

Przejściowy odczyt o 52.387 odrzucił gotowość Wstecz podczas otwierania;
późniejsze stabilne bramki dopuściły jedną akcję. Nie ustawiano pól ani
nie ponawiano callbacku. Log wyjścia mowy zawiera pełne potwierdzenie
„Panel Twórcy zamknięty przyciskiem Wstecz” i listę. Jest to dowód API,
nie samodzielny dowód odsłuchu. Użytkownik zgłosił dokładnie:
**„Panel został zamknięty Escape, menu ponownie działa.”**

Klatka **042-20261001-211852-362.jpg** niezależnie pokazuje panel z Wstecz;
**043-20261001-211853-364.jpg** pokazuje menu bez panelu. Obie mają 3200×2000.
Widoczna wersja 1.3.11(Pavia), suma b08d. Log rozpoznania ma scanned_bytes=0
i brak pełnego skanu. Przechwyt 9188 zakończył się po zamknięciu gry:
50 klatek, 178 próbek, 53 945 893 B; stderr pusty, trzy logi skopiowane.
EU5 i oba pomocniki z tych prób nie działają przy końcowej kontroli.

Wszystkie dane tej próby są w
`build/reports/eu5-frames-27352-134353630896941757-20261001-211809-895/`.
Nie przeprowadzono prób innych języków, skal, overlayów lub kolejnych
cykli otwierania. Odczyt treści panelu nie został dodany.

## Końcowa zapowiedź i instalacja

Po udanej próbie zmieniono wyłącznie dawną końcówkę zapowiedzi listy
„Bez aktywacji” na **„Enter aktywuje przycisk po sprawdzeniu stanu”**.
Kod aktywacji i bramki pozostały jak w udanej próbie. Build z ostrzeżeniami
jako błędami przeszedł. Pierwszy przebieg istniejącego testu nawigacji
odrzucił porównanie tekstu fixture (linia 368), niezwiązane z formatowaną
zapowiedzią. Po dodaniu diagnostyki rozbieżności ponowny przebieg zaliczył
510 sprawdzeń. Nie zmieniono oczekiwań ani kodu dekodera dla uzyskania PASS.

Przyczyna nie jest dowiedziona. `read_text_field` najpierw próbuje krótkiego
UTF-8 z bajtów pola, później wskaźnika; niektóre adresy mogą przypominać
drukowalny tekst. To hipoteza niestabilności zależnej od adresu, do celowej
diagnozy reprezentacji PdxString przed rozszerzeniem odczytu. Nie uznawać
powtórnego PASS za naprawę tego wcześniejszego odczytu.

Przy zamkniętej EU5, zgodnym EXE i czterech własnych plikach zainstalowano
Core **9AEC66CC6252316B212887FDB6876E990525E22E3328712B425103EF99374729**.
Kopia wersji F5CC…F6155B z udanej próby i manifestu:
`build/inprocess-backups/20261001-232303-946/`. Nowa zapowiedź nie ma
osobnego odsłuchu; nie uruchamiano gry ponownie ani nie powtarzano udanej
próby Escape. CheckOnly launchera przeszedł bez startu lub pomocnika.
