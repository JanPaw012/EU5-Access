# Escape z Zasad gry: odmowa natywnego Mode — 19 października 2026

Odczyt własnych logów start45, PID45604/creation134368441771887268,
przy załadowanej DLL91C9. Guard sesji, EXE, manifestu, czterech plików,
modułu i archiwum przeszedł przed i po odczycie. Źródła:
[pełny log aktywacji](../build/reports/social-profile-activation-45604-20261019-011820.txt)
oraz [agregat odczytu](../build/reports/tooltip-child-evidence-45604-134368441771887268-91C9-20261019-v45-20261019-011819-8337331.txt).
Użytkownik zgłosił wielokrotne próby Escape po awaryjnym powrocie z Zestawów.

## Wynik bieżącej sesji

OPEN Zasad ma entry116, CLOSE entry117; entry118 obejmuje osobne akcje
kontrolek. Token8 to otwarcie Zestawów o00:49:20.704Z. Następnie:

| Tokeny | Czas UTC | Własny wynik |
| --- | --- | --- |
| 9–18 | 01:15:37.630–01:15:54.916 | Dziesięć wysłanych CLOSE117; każde kończy ACT_DISABLED9, native_rejection2, age31–62ms. |
| 19 | 01:15:56.009 | CLOSE117 przechodzi do zdarzenia: ACT_MENU_DISPATCHED7, native_rejection0, dispatch79ms. |
| 20–23 | od01:16:30.140 | Osobne otwarcie Listy, wybór Anglii i zamknięcie Listy; nie są próbami CLOSE Zasad. |

Wiersze35–68 pełnego logu zawierają każde `rules_request_posted` i wynik
HWND. Nie ma w tym przedziale `rules_request_rejected`. Odmowy9–18 nie są
zatem utratą Escape przed wysłaniem żądania. Wspólny aktor przeszedł
`menu_action_state`, drzewo, NativePick i native Block, po czym oba
`Mode(manager,0,0)` oraz `Mode(manager,0,1)` zwróciły FALSE:
[menu_activation.inc](../native/menu_activation.inc),495–512.
Powtórny proof i zdarzenia12/13 nie zostały jeszcze wykonane. Brak
`menu_action_begin` dla odmów jest skutkiem zapisu tego eventu dopiero po
powrocie aktora, gdy rozpoczęto dispatch; nie oznacza braku callbacku HWND.

`expired_reason0` nie dowodzi wykonania późniejszej kontroli świeżości:
ten warunek leży za odmową Mode. Wynik rozdziela za to ModeNone2 od Block1
i poszczególnych odmów pickera3/4/5. Log nie zachował wewnętrznej przyczyny
FALSE z CE0110.

Token19 dowodzi dispatch, nie świeżego CLOSED ACK. Bieżący controller
potwierdza zamknięcie przez `mgr_current_state` i `mgr_ui_closed`, lecz nie
zapisuje dedykowanego eventu CLOSED_ACK:
[map_rules_controller.inc](../native/map_rules_controller.inc),100–164.
Późniejszy dostęp do Listy i relacja użytkownika wspierają faktyczny powrót,
bez zastępowania takiego brakującego wpisu. To odrębne od błędnego wymagania
równości warstw MRW, którego korekta917B nie była wtedy zainstalowana.

## Co dopuszcza istniejący kontrakt Mode

Ghidra CE0110 i niezależne instrukcje potwierdzają kolejność: bieżący
service context z31A09C0, zerowa blokada globalna83570CC, obecny model
wybranego trybu, następnie TRUE z modelowych slotów80 i90. Źródła:
[Ghidra warunków](../build/reports/menu-activation-ghidra-conditions-20261001.txt),5–43;
[instrukcje warunków](../build/reports/menu-action-tooltip-conditions-20261001.txt),4–60.
Primary button2 mapuje się na buttonCode0, nie indeks2:
[Ghidra button](../build/reports/menu-activation-ghidra-button-20261001.txt),435–442;
[instrukcje button](../build/reports/menu-activation-methods-20261001.txt),550–568.

Podklasa RulesClose jest węższa od ogólnego evaluatora. Świeży binding
wymaga single VT631D9B8, owner równego przyciskowi, descriptor0,
confirmNULL, jednego rekordu tag0, codesB4/B8/BC=0 oraz before/pendingNULL:
[map_rules_binding.inc](../native/map_rules_binding.inc),96–134.
Dla tej podklasy slot80 prowadzi doDB8070, slot90 doDB80E0; dobór rekordu
DB78B0 oraz te predykaty używają bitów rekorduD0. Bit0 dopuszcza rekord,
a wynik enabled wymaga również bit1. D0 nie jest porównaniem BOOL==1;
nie jest to gałąź skompilowanych predykatów. Źródła:
[historyczne mapowanie VT](../build/reports/menu-activation-state-21952-context-20261001.txt),26;
[Ghidra modelu](../build/reports/menu-activation-ghidra-bound-model-20261001.txt),5–34 i109–155;
[Ghidra doboru rekordu](../build/reports/settings-action-expression-ghidra-20261003.txt),117–218;
[instrukcje doboru](../build/reports/settings-action-expression-bounds-20261003.txt),162–260.
Natywny confirm jest tu nieobecny, więc jego FALSE jest spodziewane;
do rozstrzygnięcia pozostaje odmowa single.

31A09C0 korzysta z kontekstu właściwego wątku: TLS initialization4A28,
index47A8, rejestr75DE0A8/stride16 i osobny occupied byte+8. Potwierdzają
to [istniejące instrukcje](../build/reports/gui-context-release-instructions-20261006.txt),1–54
oraz wcześniejsze ustalenia [indeksu API](api-index.md).
Stałe adresy managera i modelu w logu nie dowodzą wartości TLS, blokady
globalnej lub D0 dokładnie podczas Mode. Te przyczyny pozostają
niezmierzone; nie przypisujemy żadnej z nich tokenom9–18.

## Granica diagnostyki bez nowych odczytów

Obecne `MenuActionBinding` i `MenuActionTiming` nie zachowują TLS,
blokady83570CC ani D0. `native_rejection2` już rozróżnia dokładnie oba
wyniki ModeFALSE, ale nie ich wewnętrzną przyczynę. Wcześniejszy, pełny
`mgr_button_binding_sample` odczytuje D0 do `MpButtonBinding.enabled`,
a świeży binding na HWND musi być identyczny z jobem przed NativePick.
Możliwy przyszły zapis tego już odczytanego byte miałby znaczenie wyłącznie
**D0pre z proof bindingu przed pickerem**. Brak bitów wskazałby niegotowy
rekord w tamtej próbce; obecność bitów nie dowodzi ich wartości podczas
Mode ani poprawności TLS lub braku blokady globalnej. Zapis nie wymagałby
nowego odczytu gry, lecz nie zapewnia pełnego rozróżnienia przyczyny.
Nie należałoby dodawać go do porównania binding/repeat ani guardów.

Nie rozszerzono teraz diagnostyki Mode, nie wykonano osobnego pomiaru
scalarów i nie dodano wywołania Mode/TLS. Awaryjne zamykanie samych Zasad
pozostaje nierozwiązane. Korekta źródła917B i diagnostyka listy tooltipu
nie są deklarowane jako jego naprawa.

Ten raport nie zmienia kodu, guardów, terminów, wejścia ani mowy.
Nie wykonywano nowych testów, Ghidry, odczytów gry ani wywołań natywnych.
Nie dodano nowej funkcji do próby.
