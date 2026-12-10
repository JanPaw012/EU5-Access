# Koszt odczytu tooltipów i powroty lobby — 20 października 2026

17D9 jest zbudowana i zainstalowana. Pierwsza próba runtime dziecka Religii
nadal daje timeout. Na polecenie użytkownika obecnie wyłącznie zbieramy dane;
kolejne poprawki wymagają wcześniejszego planowania. Powroty Escape nie są jeszcze ukończone.
Statyka, syntetyczne testy, pomiar gry i ocena NVDA są osobnymi dowodami.

## Diagnoza 94AD

Źródło: `build/reports/tooltip-retirement-evidence-41124-134369316560886153-20261020-011755-9145435-29a0b594a98549d39e0b872d6b802d88.txt`.
Odczyt potwierdził EXE1.0/C0DB, loadedCore94AD, manifest i cztery pliki oraz
tę samą sesję przed/po. Start49 został zużyty. Użytkownik zgłosił niestabilne
tooltipy i powroty. Nie przypisujemy historycznych awarii startu własnej DLL.

- CHILD3599/ROOT4502: sync odmawiał na POST_READ, reason56/mask136.
  Pierwsza wersja dopuszczała append PRE, lecz porównywała POST ze starą listą.
  CHILD3602/4354 zatrzymały się na samym POST, bez kwalifikacji synchronizacji.
- ROOT4504: source_calls213/source_us838857, actor_us1612328.
  ROOT4506: timeout UI miał profile_valid0; dopiero retired podał własny
  serial/valid1, source_calls216/source_us825038, actor_us1600497.
  Koszt adaptera jest częścią kosztu aktora, nie osobną fazą do odejmowania.
- Statyczny przegląd kodu: POST może wywołać co najmniej dziesięć pełnych
  source_current. Istniejące memo nie obejmowało callbacków ani całego
  snapshotu. Transport dodatkowo robił pełny proof przed każdym wybudzeniem.
- MRW Close25–46: istniejący NativePick trafiał w inny element. Nie ma
  zgodnego MRW dispatch/ACK dla zgłoszonego wyjścia po wielu Escape.
- Rules Close47–52: block1/single0, TLS7 i niezmieniony prawidłowy model;
  Close53: block0/single1 i dispatch. To nie dowód zajętej klatki.
- Mapa: clause22/node3, odmowy1422ms i1860ms z886ms READY pomiędzy.
  Dawny reset500ms powodował kolejną zapowiedź. Clause22 nie rozróżniał
  błędu odczytu nazwy od rzeczywistego niezgodnego tekstu.

## Zakres odczytu

K-READ/K-TOOLTIP/K-HWND: `read_once_boundary` wykonuje jedną operację
tymczasową, po czym dwa świeże przebiegi wszystkich zależności RDS. Czysty
`read_boundary` nadal wykonuje próbkę dwa razy. Tylko jawnie zgodny owner,
źródło, serial, generacja, wątek, faza i epoka mogą dołączyć do scope.
Jedna pełna walidacja źródła jest współdzielona z kolejnymi wywołaniami;
indywidualny binding prefabu nie jest wynikiem tego cache.

Osobne scope: PRE, POST, normal→snapshot→normal, hidden document i runtime
wraz z przodkami dziecka. Callback wymaga aktywnego bit8; aktor i worker
odczytu dokumentu wymagają bezczynnej klatki. Wynik jest tymczasowy do final2.
Scope kończy się przed native call, bind/Show/Hide/Add/Remove, oczekiwaniem
lub publikacją. Nie zmienia terminów ani liczby wywołań gry.

WAIT_WITNESS korzysta z własnego numeru ukończenia POST, błędów obserwatora
i ograniczonej kontroli list. Wybudzenie bez postępu nie robi kolejnego
pełnego źródła/snapshotu. Transport zachowuje kontrole środowiska/terminu
każdego wybudzenia oraz pełny proof wejścia i zakończenia. Opt-in dotyczy
wyłącznie rezydentnego providera, który waliduje każdą własną operację.

Osobny liczbowy plik `tooltip-read-cost-PID.txt` zawiera pełne proofy,
memo hits, final_us i liczbę pominiętych wybudzeń, z serialem konkretnego
zakończonego żądania. Nie zawiera nazw, treści ani nagłówków odnośników.
Historyczne schematy current78 i retired40 pozostają niezmienione.

## Powroty — dowody i granice

Celowana Ghidra zgodnego C0DB w istniejącym TEMP:
`lobby-block-key-selector-20261020-955816fd471343daabf56be43affcac4.txt`.
Funkcje CDEA60/929,322D530/340,322D870/FB; rozmiar ostatniej potwierdzony
sumą fragmentów .pdata i instrukcjami. Nie kopiujemy ciał funkcji do repo.
CDEA60 konstruuje CUIActionMessagePopup z publicznym zasobem
`gui/dialogs.gui/basic_confirmation_popup`, rejestruje callbacki i ustawia
83570CC. CE4520 zeruje flagę, lecz nie jest kontraktem zamknięcia i nie będzie
wywoływany bezpośrednio. Potrzebne pozostaje powiązanie aktualnego modelu,
widocznego okna, rzeczywistego Anuluj i świeżego ACK najwyższej warstwy.

MRW zachowuje close_window; selektor322D530 korzysta ze wspólnego przodka
i odwróconej kolejności dzieci. Także skrót może wskazywać lobby.
Obecność listenera MRW nie potwierdza zwycięzcy. Przed aktorem potrzebny
jest cały zbiór kandydatów, aktualne focus/modal, pełne down/up HWND i ACK.
NativePick/Mode nie są pomijane.

Pomiar MRK w otwartym przez użytkownika oknie Zestawów (20 października,
01:58 UTC, PID 41124 / creation 134369316560886153, loaded Core 94AD):
`rules-preset-key-resolver-41124-134369316560886153-94AD-20261020-20261020-015830-6129229-95a3b01e9f534cf9a3d5094bfaf410d2.txt`
w `build/reports`. Jedna spójna próbka z final2, 218 ms, 9054 odczyty,
98 562 bajty; EXE, sesja, manifest i cztery pliki zgodne przed i po.
Escape = 27, modifiers = 0, w GUI registry context+448: **zero grup,
zero listenerów, zero kandydatów close_window**. Focus, secondary focus,
capture, receiving i modal wynosiły zero. `winner_known=1` z indeksem
FFFFFFFF oznacza rozpoznany brak kandydata, nie zwycięstwo Zestawów.
Nie wysłano wejścia, nie wywołano gry i nie zapisano do jej pamięci.
Wynik nie uprawnia do aktora 3135A40. Wymaga sprawdzenia odrębnej drogi
`use_global_input_instance`; awaryjne Escape użytkownika nie dowodzi
zgodności tego rejestru ani pełnego zdarzenia planowanego aktora.

Otwarcie Zestawów rozdziela READY/BUSY/REFUSED. Tylko niedokończony czysty
odczyt BUSY może być dokończony w pierwotnych300ms. Nowy klawisz pozostaje
w kolejce i anuluje zamiar. Jedno postowanie jest terminalne, bez replay.

Pomiar MRG o 02:27:58 UTC zachował sesję, EXE i cztery pliki 94AD przed/po;
dwie próbki/final2 w 235 ms. Profil ma pięć akcji przypisanych do Escape.
Lista context+1D8 zawiera jeden callback BAA150, lecz następująca po pomiarze
Ghidra BAA150/C323D0 wykazała obsługę tooltipów. Wcześniejsze utożsamienie
tej listy z globalnym wejściem było błędną hipotezą. Raport i sonda pozostają
niezmienione jako dowód odczytanych liczb; nie potwierdzają zbioru odbiorców
Escape. Analiza rejestracji musi prześledzić właściwego konsumenta map akcji.

Osobny CFP tego samego pomiaru nie znalazł basic_confirmation_popup w
bieżącym root przy block0 (401 węzłów, jeden ukryty modal). Jest to próba
ujemna, nie wyjaśnienie historycznego RulesClose/block1. [Kontrakt i
następny potrzebny dowód](potwierdzenie-anuluj-kontrakt-20261020.md).

## Mapa i sprawdzenia

Nowe klauzule48/49/50 rozróżniają odczyt pola, reprezentację i odczyt
pośredni nazwy. Reset zapowiedzi1500ms nie zmienia guardów ani whitelisty.
Rzeczywisty blokujący wariant wymaga dalszego pomiaru przy odmowie.

Pierwsza kompilacja Core z Werror przeszła. Fixtures natural_frame 633,
natural_provider 259, natural_read 67, map_boundary 773 i map_read_boundary
330 przeszły. Kompilację testu transportu zatrzymał brak lokalnej zmiennej
wyniku w nowej fixture; poprawiono go. Następny wspólny przebieg zakończył
się 20 października o 02:14:50 UTC: Core Werror i **10 553 PASS**, w tym
10 088 sprawdzeń C w 14 zestawach oraz 465 sprawdzeń parsera.
[Artefakt C473](../build/reports/lobby-stabilization-artifact-C473560F2899-20261020.json)
pozostaje niezainstalowany. Odbiór runtime wymaga rzeczywistego
tekstu w dotychczasowym limicie, niższe liczniki same nie oznaczają sukcesu.
Próby: ustawienie, Dyplomacja, dziecko Religii i Escape przez warstwy;
osobno pojedyncze zamknięcie MRW/Zasad, wybór kraju/opis Anglii/filtry/sort.
Pełne operacje zestawów dopiero po stabilnym powrocie. Bez kampanii.

## Uzupełnienie 17D9 i pomiar rzeczywistego stosu

MRI20, 03:02 UTC: dwie zgodne próbki/final2, pełne źródło otwartych Zestawów,
219 ms. Profil ma close_window przypisane do Escape, lecz jedyny aktywny
kontekst stosu nie zawiera tej akcji w swoich193 wpisach. Literalnej
właściwości use_global_input_instance nie znaleziono w listach Close.
Nie dowodzi to braku innych dróg klawiatury ani wcześniejszej rejestracji.
Właściciel lobby ma zero modeli popupu przy block0. Szczegóły i granice:
[raport Zestawów](zestawy-admission-20261020.md).

[17D9](tooltipy-read-cost-17D9-20261020-artefakt.md), ukończona03:04:28 UTC,
zachowuje powyższe poprawki i dodaje liczbowy odczyt właściciela popupów
bezpośrednio po odmowie RulesClose/Mode. Sampler ma prywatne final2 i limity;
nie wpływa na wynik odmowy. Core Werror i10595 PASS, z ponownym użyciem
zgodnych checkpointów niezmienionych jednostek C473. Bez runtime/NVDA
nowego kodu i bez nowego aktora Escape. Pełna edycja zestawów pozostaje
dalszym etapem.

## Runtime 17D9 — wyłącznie zbieranie danych

20 października, odczyt15:06:23 UTC. Użytkownik zgłosił timeout dziecka
Religii podstawowej. [Pełny odczyt własnych logów](../build/reports/tooltip-read-cost-evidence-49028-134369820776835771-20261020-150623-6470805-ea48420303cf4f01bbb814879e74b8af.txt)
potwierdził przed/po PID49028/creation134369820776835771, loaded17D9,
EXE1.0/C0DB, manifest i cztery pliki. Nie czytano pamięci gry, nie wysyłano
wejścia ani nie wywoływano jej funkcji. Nie zmieniano kodu i nie uruchamiano testów.

ROOT1501 zakończył się wynikiem OK, jedną linią i jednym odnośnikiem,
elapsed969ms. W logach są dwa odrębne żądania CHILD; nie wymagamy ich
ponawiania. Log nie pozwala przypisać ostatniego komunikatu użytkownika
jednoznacznie tylko jednemu z nich.

| Pomiar | CHILD1504 | CHILD1508 |
| --- | ---: | ---: |
| UI timeout, elapsed ms | 2469 | 2453 |
| Późny wynik tego samego żądania, elapsed ms | 2656 | 2657 |
| Rzeczywiste pełne proofy źródła | 66 | 59 |
| Użycia memo w zakresie | 342 | 247 |
| Wywołania source_current w profilu | 133 | 121 |
| Czas source_current, µs | 883685 | 719709 |
| Czas aktora, µs | 1982485 | 1465915 |
| Końcowe sprawdzanie zakresów final2, µs | 203304 | 175824 |
| Granice pure read w profilu | 31 | 21 |
| Czas tych granic, µs | 734151 | 501289 |
| Pełne próbki oczekiwania | 3 | 6 |
| Pominięte wybudzenia | 0 | 4 |
| Ostatni wynik PRE / POST | 5 / 5 | 17 / 5 |

Liczniki read_cost i późny profil są przypięte do odpowiednich seriali;
UI timeout miał profile_valid0, dlatego jego zera nie oznaczają braku pracy.
Czasy źródła, zakresów, final2 i aktora częściowo się zawierają; nie należy
ich sumować. Full_proofs obejmuje też wywołania poza memo. source_calls
jest inną metryką i nie służy jako liczba rzeczywistych pełnych proofów.

Oba żądania: failure_phase6 = WAIT_WITNESS, wait_result1 = WAIT,
wait_stage7 = SNAPSHOT_READY, engine_stage141 = GAME_MODEL,
environment_reason5 = READ_TIME. sync_state31 oznacza wykonaną jedyną próbę,
kwalifikację, rozpoczęcie i zakończenie przerejestrowania oraz rearm, bez zapisanej późniejszej odmowy
synchronizacji. To nie dowód uzyskania dwóch nowych zgodnych klatek.
PRE/POST5 oznacza IDENTITY; PRE17 w drugim żądaniu oznacza
SEMANTIC_CHANGED. Ten wynik może też powstać, gdy próbka lokalnie się udała,
ale końcowe sprawdzenie całego zakresu nie przeszło. Kod5 nie rozróżnia
konkretnej klauzuli źródła, właściciela lub granicy; nie ma podstaw,
by nazywać go potwierdzoną zmianą źródła.

Potwierdzone: memo jest używane, lecz nadal wykonuje się wiele pełnych
proofów, a koszt walidacji pozostaje znaczący. Część wybudzeń pominięto,
jednak logi nie pokazują rozkładu proofów pomiędzy callbackami, etapami
aktora, osobnymi zakresami i sprzątaniem. Nie dowodzą, że całość timeoutu
wynika wyłącznie z powtórnej walidacji ani że jeden zakres robi więcej
niż jeden pełny proof. Dokładna odmowa PRE/POST pozostaje do ustalenia.
Na tym etapie zapisujemy obserwacje, bez projektowania i implementacji poprawki.

### Dyplomacja: timeout z odmienną odmową POST

Użytkownik potwierdził timeout także w Dyplomacji. [Odczyt15:10:16 UTC](../build/reports/tooltip-read-cost-evidence-49028-134369820776835771-20261020-151016-9232515-b5082bd57c7d44abb2936ad266089639.txt)
ponownie potwierdził tę samą sesję50/17D9, EXE i cztery pliki przed/po.
Zawiera dwa nowe żądania ROOT z różnymi źródłami; nazwa konkretnej kategorii
lub relacji nie została przekazana i nie przypisujemy jej na podstawie adresu.

| Pomiar | ROOT3925 | ROOT3927 |
| --- | ---: | ---: |
| UI timeout, elapsed ms | 2156 | 2156 |
| Późny wynik, elapsed ms | 2250 | 2250 |
| Pełne proofy źródła | 120 | 140 |
| Memo hits | 200 | 183 |
| Source calls | 161 | 187 |
| Source µs | 531676 | 555208 |
| Aktor µs | 1450854 | 1111836 |
| Final2 µs | 314893 | 239510 |
| Próbki oczekiwania / pominięte wybudzenia | 19 / 13 | 31 / 21 |
| Ostatni PRE / POST | 0 / 20 | 0 / 20 |
| Sync state | 31 | 0 |

Oba żądania: failure_phase6 = WAIT_WITNESS, engine_stage282 =
ROOT_MODEL_READBACK, environment_reason5 = READ_TIME. PRE0 oznacza OK,
POST20 oznacza UNSUPPORTED. To odmienny wynik od POST identity5 w dziecku
Religii; nie traktujemy obu jako potwierdzonej jednej przyczyny.

Statycznie UNSUPPORTED w obserwatorze może pochodzić z nierozpoznanego
wariantu list właściwości, odmowy semantic_sample albo kontraktu pary
klatek dla rateFE. Log nie rozdziela tych klauzul ani nie wskazuje węzła.
wait_result5/stage0 może oznaczać nieukończenie walidacji przed snapshotem;
nie jest szczegółowym powodem wcześniejszej odmowy POST. Podobnie jak
w dziecku, zerowy witness_result nie oznacza udanego potwierdzenia klatki,
gdy failure_phase wskazuje oczekiwanie przerwane terminem.

Sync31 w3925 i brak sync w3927 nie zmieniły wyniku POST20; nie ma podstaw
do ogłoszenia, że synchronizacja naprawiła treść. Czas źródła nadal stanowi
znaczący koszt, ale sam nie wyjaśnia UNSUPPORTED. Czasy częściowo się
zawierają. Brak node/klauzuli i rozkładu proofów pozostaje ograniczeniem danych.
Nie zmieniano kodu, DLL ani konfiguracji; nie uruchamiano kompilacji,
testów, pamięciowej sondy lub gry. Zapisano wyłącznie wyniki i ich interpretację.

### Ostrzeżenie mapy i stan zbioru danych

Użytkownik potwierdził z pamięci jedno wystąpienie komunikatu o braku
potwierdzenia bieżących kontrolek mapy podczas pierwszego ładowania lobby
w sesji50 z17D9. Nie żądano powtórnego startu ani wejścia do lobby.
To obserwacja NVDA; nie przypisano do niej konkretnej klauzuli48/49/50
ani nie uznano jej za dowód zasłaniającego okna. Jeden komunikat nie
potwierdza jeszcze wszystkich warunków resetu1500ms.

Bieżący zbiór obejmuje timeout dziecka Religii, timeout Dyplomacji,
[odmowę RootPick Zestawów](zestawy-admission-20261020.md#próba-17d9--pojedynczy-escape-wyłącznie-dane),
[odmowę kontrolera powrotu Zasad](potwierdzenie-anuluj-kontrakt-20261020.md#próba-17d9-po-awaryjnym-powrocie-z-zestawów)
oraz pojedyncze ostrzeżenie mapy. Rzeczywiste koszty i różne etapy odmowy
pozostają oddzielone od hipotez. Nie uzyskano konkretnej klauzuli identity5,
węzła/klauzuli unsupported20, tożsamości trafionego widgetu MRW ani wyniku
każdego warunku guardu Zasad. Brak uruchomienia samplera popupu nie jest
dowodem braku dialogu.

Na tym kończy się obecny zbiór. Zgodnie z poleceniem użytkownika dalsze
projektowanie implementacji nastąpi dopiero w trybie planowania.
Nie przygotowano nowej poprawki, nie zmieniono kodu ani zainstalowanej DLL.
