# Przywracanie aktywacji Twórców na 5D52

Etap dotyczy otwarcia Twórców z menu (ID 8) i powrotu przez Wstecz
(ID 16). Odczyt dokumentu, podpis Wstecz i próba odwrotna po zamknięciu
mają osobny [dowód runtime 5D52](port-odczytu-5d52-20261202.md).
[Kontrakt DB67](tworcy-menu-odczyt-db67-20261112.md) wyznacza warunki
odtworzenia zdarzenia i wcześniejsze odmowy związane z podpowiedziami.

## Świadkowie w EXE

Profil 5D52 daje exact `CPdxGuiUberButton` VT `CD404A8` oraz
`CPdxGuiUberButtonClickAction` VT `CD37678`. Sprawdzono instrukcje
i celowaną dekompilację właściwych wejść w obrazie zgodnym z SHA256
`5D52D6329A34D3978533BE7492882A807A92AA964E25D94E991B3233865C4BDE`.

| Element | Świadek 5D52 | Weryfikacja |
|---|---|---|
| Pełne zdarzenie przycisku | VT+68 → `A0FB540` | Rozróżnia zdarzenia 12 i 13 oraz używa pola przycisku +14. |
| Naciśnięcie i zwolnienie | VT+108 → `741B310`, VT+110 → `741B560` | Obie ścieżki wiążą manager przycisku przez +9F8. Zachowano osobne ścieżki managera. |
| Obserwator i propagacja | VT+50 → `A0FC730`, VT+240 → `A0FD620` | Są zależnościami pełnego zdarzenia. Wymagają kontroli stanu i zakresu propagacji. |
| Model kliknięcia | VT+80 → `737B7E0`, VT+90 → `737B800` | Oba odwołują się do selektora `737ACA0`. Zgodne są tablica +A00, count +A0C, stride 270 i pola B4/B8/BC/D0/268. |
| Bieżące GUI i modyfikatory | `5AEE4A0`, `47D6140` | Getter GUI ma zależność TLS +DC8/+DD0 i rejestr kontekstu. Ścieżki managera odwołują się także do globalnej blokady `FBF5E90`. |

Raport statyczny nie dopuszcza wywołania. Kod wywoływany przy otwarciu
i powrocie musi zachować osobne kontrole widoczności i modalności, aktualne
TLS wątku HWND, dokładny model, stan przycisku i rodziców, preflight
animacji i propagacji oraz trzy próby pickera. Wynik otwarcia wymaga
pokazania widoku i dokumentu. Powrót wymaga ich ukrycia oraz menu.
[Celowana Ghidra](../build/reports/compat-ghidra-compat-5d52-20261202-203344-cee0dfdf827d4727b099e3b342387706.json).

Do kolejnego pomiaru wyznaczono typy `CPdxEnumValueSetting<unsigned>`
(VT główna `C4AF038`, podobiekt +8 `C4AF120`) oraz odrębne rodziny
callbacków startu i stopu animacji `lambda_73` (`CBAF5D8`) i `lambda_74`
(`CBAF678`) w `SetFromCallbackProperty`. `CPdxNewDeleteAllocator` ma
VT `C3FCBF8`, instancję pod `EC927A8` i sloty +8/+10 do `5180`/`5200`.
To statyczne punkty odniesienia do walidacji wskaźników w obu
przyciskach i w cache, bez pomiaru aktywnych kolejek.

## Pierwszy pomiar i testy

[Sonda](../native/compat_5d52_credits_action_probe.inc) wybiera jedną rolę
według bieżącej powierzchni. Weryfikuje zewnętrzny przycisk, kontekst,
model z właścicielem, relację z podpisem, sloty zdarzenia i prosty wariant
deskryptora. Powtarza wiązanie i odczyt. W raporcie pozostają wyłącznie
kategorie odmów, liczby i zgodność metadanych. Profil modelu jest
[ograniczony do sondy](../native/compat_5d52_credits_probe_profile.h).

Składnia i link sondy przeszły z `-Werror`. Wspólne fixtures czytnika
(167 kontroli) i modelu kliknięcia (759 kontroli) przeszły bez wywołań gry
lub odczytów prywatnych. W AFFA pozostają dotychczasowe klawisze i odczyt.
W sesji 16236 pierwszy pomiar odbył się z otwartym testerem. Sonda
poprawnie odmówiła wtedy wiązania akcji Twórców i pozostawiła
`credits_operation=0`. Jest to próba zasłonięcia menu, bez zdarzeń.
[Start sesji](../build/reports/core-5d52-credits-start-20261202-06.json)
· [Sonda zasłoniętego menu](../build/compat-5d52-reader/20261202-203814-4513985.json).

## Odczyt przycisku Twórcy po zamknięciu testera

W tej samej sesji (16236) sonda potwierdziła poprawne powiązanie ID 8
z publicznym Textboxem pod +900, kontekst i właściciela modelu.
Jedyny deskryptor należy do statycznej gałęzi primary 0, kind 0, bez
modyfikatorów. Wszystkie wymagane sloty zdarzenia mają adresy z profilu.
[Powiązanie i deskryptor](../build/compat-5d52-reader/20261202-205126-4158113.json).

Odczytowa rekonstrukcja geometrii przeszła dwa korzenie podpowiedzi i
główny korzeń menu. Kontrola metadanych potwierdziła materiał, bramki
naciśnięcia, kształt propagacji, politykę potwierdzenia i początkowy
stan animacji. Sonda nie uruchomiła natywnego pickera ani zdarzeń
naciśnięcia i zwolnienia. Fixtures preflightu (50257 kontroli),
propagacji (14733) oraz animacji (1361) przeszły z `-Werror`.
[Geometria i preflight](../build/compat-5d52-reader/20261202-205543-3901674.json).

Ostatni odczyt potwierdził jedno właściwe HWND, gotowy rekord TLS
jego wątku i zgodność odczytanego kontekstu z kontekstem przycisku.
Przeszła też kontrola backendu SDL i blokady wejścia. Po wydzieleniu
wspólnego odczytu TLS fixture Mode ponownie dał 759 kontroli PASS.
[HWND, TLS i wejście](../build/compat-5d52-reader/20261202-205853-2360270.json).

Na tym kończy się pomiar odczytowy przycisku menu. Do aktywacji pozostaje
włączenie sprawdzonej pary zdarzeń na właściwym wątku i potwierdzenie
pokazania widoku oraz dokumentu. Następnie osobny pomiar modelu i zdarzeń
Wstecz przy otwartych Twórcach. Systemowa warstwa dostępności w aktualnej
sesji udostępniała tylko całe okno, bez elementów menu. Uruchomiona
gra nie jest potrzebna do zakończonych pomiarów.

## Otwarcie i powrót myszą — 9 grudnia

W jednym procesie EU5 5D52, PID 27196, po zamknięciu testera zbadano
menu, otwarty widok Twórców i menu po powrocie. Do wejścia i powrotu
użyto zwykłych kliknięć w widoczne „Twórcy” i „Wstecz”. Sonda odczytowa
nie wyznaczyła zgodnego przeliczenia geometrii gry na obszar Windows.
Kliknięcia oparto na bieżącym podglądzie okna z zasłoniętym obszarem
profilu, a skutki potwierdził odczyt stanu gry.

| Stan | Dowód odczytowy |
| --- | --- |
| Menu przed otwarciem | Menu dostępne. Widok i dokument Twórców ukryte. Przycisk otwierający ma potwierdzony model i osobny publiczny podpis. |
| Otwarci Twórcy | Widok i dokument pokazane, odczytanych 2312 pozycji dokumentu. Obie powierzchnie poza listą priorytetową w sondzie warstw. Wspólny kolektor znalazł jeden złożony „Wstecz” z obiektem i źródłem podpisu zgodnym z czytnikiem. |
| Menu po powrocie | Menu ponownie dostępne, obie powierzchnie Twórców ukryte. |

Dla obu przycisków sprawdzono jednoznaczny prosty deskryptor, trzy
odczytowe ścieżki geometrii, metadane zdarzeń i zgodność kontekstu TLS
z właściwym HWND. To dowód przejść po zwykłym kliknięciu i punkt
odniesienia do użycia pełnego zdarzenia w Core. Natywne wywołanie z DLL
i odbiór Entera pozostają do próby. Tryb `-CurrentSession -CreditsRoute`
[sondy](../tools/Read-EU5Compat5D52Frontend.ps1) łączy odczyt tych stanów
z pomiarem składu okna. Budowa trybu przeszła z `-Werror`.
[Zbiorczy wynik](../build/reports/credits-route-5d52-20261209.json).

## Próba klawiatury na FF90 — 9 grudnia

Celowana Ghidra potwierdziła `A0FB660` jako predykat blokady zdarzenia.
Odczyt instrukcji Capstone w zgodnym EXE niezależnie potwierdził odczyt
`button+8E0`, `+8E4`, `+8F0` oraz `event+14`. Kontrakt pozostawia
rzeczywisty predykat w ścieżce przed naciśnięciem.
[Pokwitowanie Ghidry](../build/reports/compat-ghidra-compat-5d52-20261208-233209-00f02bf9e32e402f88fb5896e189fe28.json).

[Obsługa klawiatury](../native/core_5d52_credits_control.inc) przyjmuje
wyłącznie fizyczny wybór „Twórcy” albo rozpoznany złożony „Wstecz”.
Istniejący aktor przekazuje komplet zdarzeń naciśnięcia i zwolnienia do
tego przycisku na jego wątku HWND. Przed zdarzeniem i pomiędzy jego
częściami sprawdza aktualny cel, wejście i stan gry. Potwierdzenie wymaga
dwóch świeżych odczytów widoku, dokumentu oraz dostępności menu. Utrata
fokusu, pauza, zmiana celu lub termin kończą żądanie bez ponowienia.

W menu **Enter** otwiera wybraną pozycję „Twórcy”. W dokumencie **End**
wybiera „Wstecz”. **Enter** na „Wstecz” albo **Escape** z dokumentu wraca
do menu. Oczekiwane komunikaty to „Twórcy” z odczytem dokumentu i
„Zamknięto Twórców” z odczytem menu.

Budowa FF90 przeszła 60 kontroli Core i 42 czytnika menu z `-Werror`.
Instalator zachował kopię CDD7 i manifest do wycofania, a osobno
zatwierdzony start wczytał FF90 z klientem NVDA. 9 grudnia użytkownik
potwierdził całą trasę menu → Twórcy → menu klawiaturą. Sonda w tej
sesji potwierdziła ponowny odczyt menu, a komunikat Core zawierał
`5d52_credits_ack op=16 native_phase=2 reason=gui_confirmed`. Zapis
techniczny dotyczy powrotu. Escape nie miał osobnego odbioru.
[Próbka po powrocie](../build/reports/frontend-overlay-menu-before-20261209.json).
[Budowa](../build/reports/core-5d52-credits-keys-build-20261209.json) ·
[Instalacja](../build/reports/core-5d52-credits-keys-install-20261209.json) ·
[Start](../build/reports/core-5d52-credits-keys-start-20261209.json).
