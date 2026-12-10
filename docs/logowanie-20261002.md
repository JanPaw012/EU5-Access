# Logowanie Paradox — 2 października 2026

Zakres polecenia użytkownika: obsługa logowania oraz przejście do niego także
z formularza tworzenia konta. Użytkownik ma konto i może sam podjąć próbę
logowania. Asystent nie wpisuje danych, nie prosi o nie w czacie i nie ponawia
logowania automatycznie. Poniżej oddzielono badania, kod i ocenę użytkownika.

## Pochodzenie i tożsamość

Ponownie zweryfikowany EXE w instalacji Steam, build 24187685,
SHA256 `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`.
Oryginalne definicje GUI, instrukcje i celowana Ghidra 12.1.4 w istniejącym
projekcie TEMP; bez kopiowania gry i pełnej autoanalizy.
[Synteza statyczna](../build/reports/login-static-summary-20261002.md) zawiera
konkretne raporty i korekty wstępnych etykiet dekompilacji.

Żywa próba wyłącznie pustego formularza: nowa jednorazowa zgoda terminalowa,
PID 49444, creation 134353851502897592, start 03:25:50.2897592 UTC.
Proxy i Core 2065 z poprzedniego etapu; bez zrzutów obrazu/pomocnika.
Użytkownik potwierdził otwarcie z menu, zamknięcie do menu oraz otwarcie
z tworzenia konta. W ostatniej drodze stara DLL wróciła do czytania menu,
gdyż nie obsługiwała jeszcze loginu; nie jest to ocena nowej implementacji.

`login_window` i `login_window_inner`: otwarte 6000/24000, zamknięte
6018/24008 w dolnych 20 bitach. W obu stanach alpha 1/1, tekst/obiekty
pozostają. Rodzic `windows_layer` 4120 i znany `_root_`.
Typed context window+E8 → data+90, rekord 64/tag1/type1461; typ rejestrowany
w EXE+8443E84, model CLoginView/vtable650ED38, interface+10/650DDE0,
owner+28 równe temu samemu oknu, nazwa+40 login_window.

Widok nie zawsze jest wskazywany przez context+110: otwarcie z menu dało 0,
z tworzenia konta własne login_window; po zamknięciu wskazywane jest menu.
Kod odkrywa go wąsko po bezpośrednich dzieciach windows_layer znanych korzeni,
nie przez pełny skan pamięci. Widoczność wymaga niezależnych bramek rodziców,
stanów obu okien, aktywnej gałęzi i native surface; pojedyncza flaga nie wystarcza.

Raporty `login-open-49444.txt`, `login-closed-49444.txt`,
`login-from-create-49444.txt` oraz `login-production-49444.txt` w build/reports.
Sonda pomija payloady edytorów. Produkcyjny odczyt nowego kodu na nadal pustym
loginie: menu/layout/snapshot/surface/other_contexts = 1, ten sam model/backend.
Przejście CA→login: dawny create_container ukryty 6018, login aktywny 6000.

## Operacje i wynik

Model: e-mail PdxString16+68, hasło+78, publiczny błąd+58, backend+98,
stan UI+A8, poprzednia faza SDK+AC. Backend musi odpowiadać globalnej ścieżce
EXE+8382498 → ptr+198 → ptr+50. Settery e-maila 2B94F90 i hasła 2B94FC0
mają ABI `void(model,const PdxString16*)`, potwierdzone w Ghidrze/instrukcjach.

Rzeczywisty widget Zaloguj wywołuje `[LoginView.Login]`, nie bezpośrednio
metodę z workera. Native Submit 2B94B60 kolejkuje dane w SDK i czyści hasło
w modelu; nie jest synchronicznym potwierdzeniem uwierzytelnienia.
StatusIsLoggingIn 2B96AF0 sprawdza SDK phase2; StatusIsLoggedIn 2B96D20
sprawdza phase4 tego samego backendu. UI state1 ani zniknięcie okna nie
dowodzą sukcesu. Update 2B957A0 wykrywa przejście cache2→SDK4, ustawia UI1
i ukrywa widoczny login rzeczywistym virtual Hide. Faza3 odczytuje/mapuje
błąd serwera do publicznego pola+58.

Własne edytory Windows działają na wątku HWND wewnątrz DLL. Enter zapisuje
setterem po nowej walidacji modelu, danych i fokusu, Escape anuluje bez zmian.
Hasło ES_PASSWORD; prezentacja tylko puste/wypełnione. Bufory hasła/digestu
są zerowane. Prywatna mowa ca_say pomija tekst wiadomości w naszych logach.
Zapis, button dispatch i wynik sieciowy są osobnymi potwierdzeniami.

## Obsługa podstawowego formularza

Góra/Dół i Home/End wybierają: e-mail, hasło, stan/błąd, Resetuj hasło,
Utwórz konto, Zaloguj się, Anuluj. Enter na polach otwiera edytor; na Zaloguj
wysyła jeden rzeczywisty native request po świeżych bramkach i digestzie danych.
Nie wysyła ponownie przy oczekiwaniu, busy albo już uwierzytelnionym koncie.
End→Enter i Escape aktywują ten sam rzeczywisty Anuluj. Wynik wymaga ukrycia
tego samego modelu/okna i rozpoznania menu. Utwórz przechodzi do rozpoznanego
formularza tworzenia konta; jego Zaloguj przejście potwierdza ukryciem CA
i świeżym aktywnym loginem. Dokumenty prawne zachowują pierwszeństwo.

Resetuj hasło na tym etapie ogłasza brak obsługi kolejnego widoku i nie zmienia
gry. Badanie ustaliło state2/reset i state3/email_sent, ale to drugie nie
potwierdza wysłania e-maila. Nie wystawiamy niezmierzonego formularza jako
działającej funkcji. Dalsze profile/change_username lub ToolDialog wymagają
rozpoznania; kod nie zgaduje kontrolek i nie zmienia profilu automatycznie.

## Walidacja i stan etapu

Build Core -Werror i transport/aktywacja 163 PASS, bez EU5/NVDA/login request.
Test modelu/prywatności początkowo 72 PASS, po poprawce terminu przy
niedostępnym GUI końcowe 83 PASS. Testy symulują zmianę modelu/backendu/fazy
między odczytami, maskowanie hasła, digest, Submit oraz wygaśnięcie/wrap DWORD.
Raporty `login-selftest-20261002.txt` i `login-activation-selftest-20261002.txt`.
Odczyt produkcyjny na pustym oknie przeszedł. Zwykłe klawisze bez zmian;
nie powtarzano niezwiązanych testów ani poprzednich udanych prób.
Próba użytkownika nowej DLL i odpowiedź serwera pozostają do sprawdzenia.
Po odpowiedzi „zamykam” updater sprawdził brak procesu EU5, dokładny EXE
i manifest czterech własnych plików; zainstalowano tylko Core
`B34D7816BB60E7EF7F4FF7DC7A0ED90C6C6CA224F95A2EA8289F49BE2FFFB923`.
Kopia 2065 i manifestu: `build/inprocess-backups/20261002-054801-014/`.
Pozostałe trzy pliki, proxy 2 s i pierwsze 60 s wąskich odczytów bez zmian.
Brak OCR, paneli, stałego pomocnika i nowego startu przy samej instalacji.
Każdy kolejny start wymaga osobnej terminalowej zgody bez prefix_rule.

Jeden następny krok: przeprowadzić próbę odczytu/edycji nowego Core,
obu wejść i świadomego logowania użytkownika po nowej zgodzie terminalowej.

Nowa próba B34: ponowna kontrola pin/EXE/manifestu i świeża jednorazowa
zgoda terminalowa bez prefix_rule. PID12056, creation134353865934933702,
start03:49:53.4933702 UTC. Bez zrzutów obrazu i pomocnika. Ocena użytkownika
pól oraz Anuluj jest w toku; logowania serwerowego jeszcze nie potwierdzono.

## Próba użytkownika B34 i konto po zalogowaniu

PID12056, creation134353865934933702: użytkownik potwierdził odczyt,
edycję e-maila/hasła z maskowaniem oraz Anuluj. Powtórzenie Anuluj bez
Alt+Tab przywróciło listę; 3,5 s blokady prezentacji okazało się zbędne,
więc w przygotowanej poprawce uzbrojenie nawigacji następuje po świeżej
walidacji menu. Pomijanie redundantnej zapowiedzi wiąże się wyłącznie
z udaną mową w tej samej iteracji, bez zachowania flagi po pauzie/zmianie fokusu.
Użytkownik potwierdził także przejście CA→login i rzeczywiste logowanie.
Submit token14/id61 na HWND12504, 03:58:41.438UTC; busy 41.515,
auth+menu rozpoznano44.109. Odczyt stanu potwierdził ten sam backend:
SDKphase4, UI1/cache4, login6018/inner24008. Wartości pól poza pomiarem.

Po logowaniu wystąpił osobny modalny jomini_message, nie awaria fokusu.
Tytuł: Nie znaleziono profilu społecznościowego. Treść informuje, że konto
nie ma profilu społecznościowego Paradox potrzebnego do funkcji sieciowych,
i prosi o utworzenie profilu. Widoczny przycisk: Ponów. Context+2CC=1,
+110 wskazuje dokładnie ten window; odmowa menu była prawidłowa. Użytkownik
nacisnął zwykły Escape i potwierdził powrót nawigacji. Próba odwrotna:
modal usunięty, +2CC=0, menu/read oraz native_surface=1, SDK nadal4.
Nie wykonywano ponowień ani tworzenia/zmiany profilu.

Aktualne account_test zachowuje status login_status i cztery przyciski:
Stwórz konto, Zaloguj się, Profil społeczny, Wyloguj się. W stanie SDK4
pierwsze dwa ukryte1E/captions402A, ostatnie dwa0/captions4020;
widget4020/status4000. Typed StatusWidget1462/tag1: backend+0 odpowiada
globalnemu SDK, owner+10 to ten sam account_test. Nazwa konta z samego
login_status obecnie jest zamaskowanym adresem, nie nazwą profilu.
Użytkownik osobno upoważnił do odczytu profilu i e-maila będącego elementem
menu. Odczytujemy wyłącznie to, co pokazuje GUI; nie pobieramy pełnego
adresu ze schowanego SDK ani nie zapisujemy wartości do własnych raportów.
Pierwszy odczyt sondy wyświetlił zamaskowany podpis w narzędziu; nie zapisano
go do pliku. Dalsze raporty celowo pomijają tę wartość. Hasła bez odczytu.

Raporty: login-auth-state-12056.txt, login-auth-modal-12056.txt,
login-auth-menu-model-12056.txt, login-auth-menu-state-12056.txt.
login-auth-modal-model-12056.txt to przebieg przerwany na pustym dekoracyjnym
tekście, nie pełny pomiar modelu komunikatu. Nowy wariant menu i komunikatu
jest w przygotowaniu, jeszcze niezainstalowany. Dotychczasowe zdania
„brak wysłanego logowania” opisują wcześniejsze badanie pustego formularza.

## Końcowy pomiar menu i instalacja całej poprawki

Przed próbą 2 października stary PID12056 był już zamknięty. Po świeżej
jednorazowej zgodzie terminalowej, bez trwałego prefix_rule, ograniczony
launcher uruchomił PID50580, creation134354250139636557,
14:30:13.9636557UTC/16:30 czasu lokalnego. Bez zrzutów obrazu i stałego
pomocnika. Użytkownik wybrał Dołącz do gry, aby sprawdzić dawny komunikat,
ale otworzyła się zwykła lista gier. Nie pojawiło się logowanie ani brak
profilu. Użytkownik zamknął listę Escape i potwierdził powrót menu.
Nie dołączano do sesji, nie wylogowano, nie ponawiano auth i nie zmieniono
profilu. Nie da się stąd wnioskować o trwałym braku profilu; poprzedni
komunikat pozostaje osobną obserwacją.

W widocznym menu account_test4020/status4000, aktywne Profile/Logout0
i captions4020 oraz typed StatusWidget1462/tag1/owner10/same backend raw4
były zgodne. Hidden Create/Login miały18, ich captions4028. Pierwszy
resolver odrzucił tę inną pełną parę; po jej dodaniu odrzucił także
prawidłowe, ale **puste** hidden captions. Odczyt bez danych konta
potwierdził readable1/empty1 dla obu pól. Podpisy były zachowane w starej
sesji1E/402A, a teraz ich payload jest niepotrzebny do odczytu aktywnych
Profil społeczny/Wyloguj się.

Poprawka przenosi wymaganie podpisów Create/Login wyłącznie do signedout.
Signedin nadal wymaga tożsamości TEXT/BUTTON, rodziców, owning_button,
kolejności, count4, obu zgodnych kompletnych par flag, właściwych podpisów
aktywnych przycisków oraz unikalnego typed owner/backend raw4. Nie dopuszcza
mieszanych/nieznanych par i nie czyta payloadów ukrytych podpisów.
Końcowy odczyt **produkcyjnego** kodu na tym samym widocznym menu:
menu1/account1/state2/entries1/status1/profile1/logout1,
typed_identity1/phase_verified1/phase4/surface1/other_contexts1.
Raport `login-account-final-production-50580.txt`; wcześniejsze odrzucenia
zachowane w login-account-{menu,production,caption-state}-50580.txt.
Sonda pomija każdą rzeczywistą wartość login_status, także nazwę profilu.
Prywatna mowa odczytuje rzeczywisty podpis z GUI, bez ukrytego SDKemail.

Nie otrzymano żywego nowego bindingu notification. Wykorzystano celowane
raporty Ghidry zgodnego EXE do przygotowania wąskiej bramki
`am_direct_accept_binding`: callback→expression→wrapperOnAccept2BA0AD0,
direct tag1/type/same notification w danych **przycisku**, bez dodatkowych
funkcji/literałów/argumentów/list. A00NULL wyklucza niezbadanego managera;
kind3/4 dopuszczone wyłącznie dla tego samego nonnull modelu zgodnie z
instrukcjami evaluatora. Pełne metadane czytane dwukrotnie, z ograniczeniami
wektorów. Pozostałe bramki modelu, pustych callbacków CD8/D18, widoczności,
modalności, fokusu, pickera i wątku HWND obowiązują. Inne postacie powodują
odmowę bez wywołań; Escape pozostaje klawiszem gry. Kontrakt i ograniczenia:
`login-script-binding-contract-20261002.md`.
To nie jest twierdzenie, że rzeczywisty przycisk ma tę postać, ani żywy test
zamknięcia. Jeśli komunikat powróci, przed szerszą obsługą trzeba go zmierzyć.

Końcowy celowany MenuAccount:83 PASS, w tym obie pary flag, puste i uszkodzone
hidden payloady z **0 odczytów** ich treści, odmowy signedout oraz zmiana
modelu/SDK. AccountMessage:107 PASS, model/modal/binding i negatywne oraz
zmienne przypadki. Wcześniejsze login83/transport164 nie zostały ponowione
bez nowej potrzeby. Końcowy Core zbudowany z-Werror; fixtures są niezależne
od żywego odczytu i odsłuchu NVDA. Kontroler ma także wygaszenie oczekiwania
auth przy niedostępnym starym modelu pod prawidłowym lub odrzuconym modalem.

Po potwierdzeniu użytkownika „Zamknięte” instalator ponownie sprawdził brak
EU5, dokładny EXE C0DB…3683EF i hash czterech własnych plików. Wymieniono
tylko Core na **68134000F55628237B90DE82AB25A55542F2BF049685BDD6EBD0D04AC3393066**.
Kopia poprzedniego B34 i manifestu:
`build/inprocess-backups/20261002-165329-440/`. Weryfikacja po kopii i zapis
manifestu przeszły, przypięty launcher CheckOnly także. Proxy2s/60s narrow,
Controller i licencja bez zmian. Gra oraz własne sondy są zamknięte; po
instalacji nie uruchamiano gry ani pomocnika. Brak OCR i paneli.

Nowa DLL nie ma jeszcze odsłuchu nowego menu: przy własnym następnym starcie
Góra/Dół powinny czytać Konto oraz Profil społeczny/Wyloguj się, a powrót
Anuluj z logowania nie mieć dodatkowej pauzy prezentacji. Nazwa profilu i
e-mail są czytane wyłącznie w postaci, którą pokazuje menu; maska nie jest
rozwijana. Profile/Logout nie wykonane przez asystenta i niepotwierdzone
osobnym testem skutku. Formularze profilu/resetu nadal odłożone.
Każdy przyszły start asystenta wymaga nowej terminalowej zgody bezprefix.
