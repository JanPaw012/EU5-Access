# Ustawienia: podpowiedź blokująca nawigację — 7 października 2026

## Pomiar i próba odwrotna

Core97A9, PID50060/creation134358099909470186. Po Zastosuj użytkownik
potwierdził menu przejściowe i późniejszą aktywację Twórców, Osiągnięć
oraz Nowej gry. Ustawienia odmawiały rozpoznania panelu i kontrolek.
Sonda sprawdziła bieżący EXE C0DB888D…332683EF w instalacji Steam,
bez wywołań gry, edycji konfiguracji i danych konta.

`settings-after-apply-50060-20261007.txt`: st_layout/st_model/st_load=1,
siedem zakładek, 41 pozycji Grafiki, trzy pozycje dolne; wszystkie
wiązania zakładek i rzeczywistych przycisków poprawne. Odmawiała dopiero
powierzchnia. `settings-after-apply-surface-50060-20261007.txt` pokazał
jeden wpis context+1C0/count1CC, stride20: widoczny vbox pod
_tooltip_root_, źródło TEXT należące do bieżących Ustawień.

Użytkownik przesunął mysz bez zmiany wartości i potwierdził powrót
nawigacji. `settings-mouse-out-inverse-50060-20261007.txt`: stos pusty,
primary/other_contexts/surface=1. Ten sam source jest tytułem pozycji2
Grafiki, z entry1532 w wybranej stronie. Przejściowy widget podpowiedzi
zniknął również z dzieci korzenia. Nie wolno dereferencjonować jego
starego adresu po usunięciu. To potwierdzona przyczyna tej odmowy,
nie dowód na błąd przebudowy modeli Ustawień po Zastosuj.

Pierwsza stara sonda zakończyła się kodem1 przed pomiarem, ponieważ
nie obsługiwała bieżącego wariantu argumentów. Do powyższych odczytów
skompilowano własną aktualną sondę; nie podmieniono wtedy DLL gry.

## Kontrakt i przygotowana poprawka

Wykorzystano istniejący raport Ghidry/instrukcji ContextPushWindowCandidate
31365E0. Nowa celowana Ghidra12.1.4, istniejący projekt TEMP EU5Static,
zgodny EXE, bez autoanalizy/importu: ContextClearWindowCandidates3136970.
Instrukcje potwierdzają ABI void(context), usuwanie kandydatów natywną
drogą30E5D10/30DCEA0 i zerowanie count1CC. Nowe zdekompilowane ciała
pozostają w TEMP (`settings-tooltip-pop-20261007.txt`); własne wnioski
i instrukcje w `build/reports/settings-tooltip-clear-instructions-20261007.txt`.
Robocza nazwa drugiej badanej funkcji3136AD0 była nietrafna: jest pickerem
kandydatów, nie usuwaniem według źródła. Nie użyto jej do aktywacji.

`native/settings_tooltip.inc` dopuszcza wyłącznie pojedynczą podpowiedź
bieżącej wybranej strony: dokładny stos/direct1, vbox6315CE8/flags4000,
reciprocal tooltip-root/context, TEXT setting_title/setting_desc,
supplied entry1532 i unikalne członkostwo w grupie wybranej strony.
Pozostałe podpowiedzi muszą być ukryte; dwie próbki muszą być zgodne.
Inne popupy, modalność, obce źródła/konteksty i dynamiczne modele nadal
blokują. Wyjątek w native_surface dotyczy tylko tej powierzchni Ustawień.
Nie udostępnia treści podpowiedzi.

Nawigacja może odczytać panel z taką podpowiedzią. Wyłącznie jawna akcja
użytkownika na właściwym HWND może usunąć ją metodą3136970. Następnie
wymagane są pusty stos, świeży dokument i ten sam request/model/wartość,
brak innych podpowiedzi, fokus i zwykłe bramki aktywności/zasłonięcia.
Bez kliknięć, surowych zapisów flag, ponowień i dereferencji starego tooltipa.
Log `settings_owned_tooltip_dismissed` zapisuje wyłącznie wynik bramek.

Werror; jeden celowany przebieg: settings content168, binding184,
input quarantine6197 PASS. Fixtures nie wywoływały gry ani metody usuwania.
SI_INPUT_ACTIONS_ENABLED=0 zachowane. CoreDBED:
`build/EU5AccessCore.DBED-settings-owned-tooltip.dll`, SHA256
DBED64AD54ACCC3B2DB382C32B3DA0BFC2DC5CD28D6E04BB52E3A5B097CE5F7C.
Stan instalacji i próby nowego aktora podaje najwyższy STATUS.

Użytkownik nie może celować niewidocznym wskaźnikiem w konkretny element.
Nie wymagamy ponownego odtworzenia podpowiedzi myszą. Zapisany pomiar i
próba odwrotna potwierdzają przyczynę odmowy97A9; fixtures nie zastępują
próby natywnego usuwania podpowiedzi w grze.
Po zwykłym zamknięciu potwierdzono brak EU5; instalator sprawdził EXE oraz
manifest czterech własnych plików i zainstalował CoreDBED z powyższym hashem.
Kopia97A9 i manifest: build/inprocess-backups/20261007-035637-001.
Proxy/Controller/licencja bez zmian; bez uruchomienia gry lub pomocnika.

## Wynik próby CoreDBED

Po osobnej jednorazowej zgodzie terminalowej launcher13 uruchomił
PID19360/creation134358144316662400 o02:40:31.6662400UTC. Użytkownik
7 października potwierdził: „Nawigacja w ustawieniach działa poprawnie”.
To ocena użytkownika z NVDA, oddzielna od technicznych fixtures.

Własny log `social-profile-activation-19360-20261007-024301.txt`:
otwarcie Ustawień token2 o02:41:53.123UTC, akcja zakładki token3
o02:42:00.609UTC i Zapisz/Zamknij token4 o02:42:14.480UTC.
Wszystkie na właściwym HWND/thread3632, full primary result7.
Świeże menu o02:42:14.574UTC, około94ms po callbacku zamknięcia.
Nie zmieniano wartości w instrukcji próby; log void/primary sam nie
potwierdza trwałego zapisu konfiguracji.

Nie wystąpiło `settings_owned_tooltip_dismissed`. Potwierdzono nawigację
w tej sesji, bez dowodu wykonania nowej metody usuwania widocznego tooltipa.
Nie wymagamy ręcznego celowania myszą ani powtarzania udanej próby.
Aktualizacja wyniku tylko dokumentacyjna, bez kompilacji i nowych testów.

## Oddzielne ograniczenie Zastosuj

Użytkownik potwierdził końcową zapowiedź o niepotwierdzonej zgodności
zestawu. Obecny post-Apply odczyt potwierdza sources/draft/digest=1,
trzy mody z poprawną kolejnością. Nie zachowano wcześniejszego prywatnego
pinu w tej zakończonej sesji oczekiwania; ten pomiar nie rozstrzyga przyczyny
wcześniejszej odmowy odczytu albo różnicy danych. Nie deklarować pełnego
sukcesu składu. Dodano osobne zdarzenia pin_read_refused/pin_mismatch,
bez wartości lub hashów w logu. Warunek porównania nie został osłabiony;
nie ponawiano Zastosuj.
