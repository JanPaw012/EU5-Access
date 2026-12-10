# Ostrzeżenie o zestawie modów — 6 października 2026

## Pomiar i próba odwrotna

W próbie Core8775 użytkownik zgłosił nieaktywny Zastosuj, następnie
uruchomił **Zapisz**. Log o19:28:36.774UTC dotyczy zapisu, nie Zastosuj.
Ostrzeżenie zasłoniło panel i wstrzymało nawigację. Nie jest to nieudana
próba menu przejściowego8775; tego przepływu jeszcze nie sprawdzono.

EU5 PID24024/creation134357884398665403, dokładny EXE SHA256
C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF,
instalacja Steam. Ograniczone sondy wyłącznie odczytowe w build/reports:
`dlc-warning-metadata-24024-20261006.txt`, `dlc-warning-public-24024-20261006.txt`,
`dlc-warning-layers-24024-20261006.txt`, a po Escape użytkownika
`dlc-warning-inverse-24024-20261006.txt` i `dlc-warning-panel-return-24024-20261006.txt`.

Otwarty playset_warning_message: flags4080, alpha1/1, aktywny context+110
i jeden element modalny +2C0. Pozostałe listy/capture/fokus puste.
Okno35 węzłów: „Problemy z zestawem modów”, pytanie o kontynuację,
podpis „Pokazuj to ostrzeżenie”, rzeczywiste Anuluj i OK.
Trzeci natywny przycisk akceptacji był ukryty18; nie wystawiamy go.

Użytkownik potwierdził: „Ostrzeżenie zniknęło, nawigacja powróciła”.
Odczyt odwrotny: context+110=0 w obu korzeniach, brak aktywnego pytania,
ModsGui open26020, surface/state/stable1. Nie odczytywano usuniętej
notification/okna. To potwierdza zwykły Escape gry w8775, nie nowy aktor DLL.

## Ghidra, instrukcje i model

Ghidra12.1.4/JDK21 w istniejącym TEMP/eu5-ghidra-static/EU5Static,
bez kopiowania EXE i pełnej autoanalizy. Raport
TEMP/eu5-ghidra-static/dlc-warning-actions-20261006.txt;
instrukcje build/reports/dlc-warning-callback-instructions-20261006.txt.
Wnioski sprawdzono z granicami instrukcji; większe ciała dekompilatora
nie dowodzą sąsiednich ścieżek. Ciała pozostają w TEMP.
GUI main_menu/gui/notifications/jomini_message.gui, definicja
confirm_continue_playset_issues i PL/EN lokalizacja dostarczają podpisy.

Typed notification: type1455/global8443EAC, window+E8, data+90/stride64,
bezpośredni rekord/tag1. Notification+E10 → kontroler VT650E908/wtórna
650F4D0; owner+28 wraca do okna, +58 do notification. Closed+E08=0.

| Operacja | Akceptacja, owner+8=ten ModsGui | Odmowa | Skutek OK |
| --- | --- | --- | --- |
| Zapisz, zmierzony runtime | VT65087B8/+10=2B88F40 | VT6508E30/+10=6AC920 | 2B7B090 kontynuuje zapis; +14A=1 oznacza zlecenie, nie wynik pliku |
| Zastosuj, potwierdzony statycznie | VT6508908/+10=2B88EE0 | VT65081D8/+10=6AC920 | 2B7AD40: zapis, busy, sygnał zasobów/SplashScreen |

Anuluj: wrapper2BA0AF0 → OnDecline2B92730; OK:2BA0AD0 → OnAccept2B92700.
Oba wywołują odpowiedni callback+10, potem ustawiają closedE08=1.
Odmowa tych wariantów jest no-op, bez kontynuowania operacji.
+14C zapamiętuje pokazanie pytania w kontrolerze; nie zerujemy tego pola
ani nie wymuszamy ponownego ostrzeżenia zmianą pamięci.

Zmierzono bezpośrednią listę primary widget+310, callbackVT657D1B0/
function329F550, jeden wrapper/type1455/kind3/index0, jedną zależność,
puste args/nested/literals. Kod sprawdza też brak managera i innych grup
oraz dwukrotnie zgodne wiązanie, ten sam model i właściciela.

## Przygotowana obsługa A21E

Kod: native/dlc_warning_content.inc, dlc_warning_activation.inc,
dlc_warning_controller.inc oraz wspólny pełny primary dispatcher HWND.
Wyjątek modalny dotyczy wyłącznie tego modelu, okna i jego kontrolek;
zasłonięty panel nie otrzymuje wejścia. Enabled/picker gry, rodzice,
fokus i świeżość nadal obowiązują. Bez natywnego Tab/Enter, zgadywanych
kliknięć lub bezpośredniego callbacku modelu.

Lista: tytuł, pytanie, odczytowy podpis opcji, Anuluj, OK.
Góra/Dół/Home/End czytają ją; End wybiera OK, End → Góra Anuluj.
Enter na Anuluj lub Escape aktywuje rzeczywiste Anuluj.
OK wymaga drugiego Entera w15s po zapowiedzi właściwego skutku.
Pozycja, pauza/fokus, model, stan i draft unieważniają potwierdzenie.
Prywatny pin nazwy/składu/kolejności modów tylko w pamięci, bez logów.
CanApply może być0 przy pytaniu zapisu; nie zastępuje predykatu jego OK.

„Pokazuj to ostrzeżenie” jest odczytowe: stan checkboxa i zmiana
konfiguracji nie zostały zmierzone. Pytanie zawiera ROWLIST z parametrami
tooltipu. Parser pomija rozpoznany nagłówek, zachowuje widoczne „problemy”
i sprawdza domknięcie stylu. Nie dekoduje tooltipu/parametrów. Bez Tekst.

Anuluj: wynik wymaga usunięcia tego okna z potwierdzonego windows_layer
i świeżego tego samego ModsGui ze sprawdzoną powierzchnią. Nie odczytywać
usuniętej notification. OK zapisu dodatkowo wymaga świeżego +14A=1:
„Zapis zlecony grze” nie obiecuje sukcesu I/O.
OK Zastosuj przekazuje oczekiwanie do dap_wait z pinem draftu;
zanik pytania/dispatch nie oznacza ukończenia przeładowania.
Oczekiwanie na decyzję nie zużywa limitu180s przeładowania; zachowany
adres pytania nie blokuje timeoutu przy wymianie korzeni.
Automatyczna zapowiedź panelu nie przerywa potwierdzenia.
Nieczytelny wariant zwalnia wejście dla zwykłego Escape gry.

## Sprawdzenia i ograniczenia

tools/Build-EU5DlcWarning.ps1: Werror; ostrzeżenie88, konto107,
nawigacja592, transport2006 PASS=2793. Po poprawce timeoutu i komunikatu
wariantu niepotwierdzonego końcowy celowany przebieg Werror/88+592=680 PASS.
Konto/transport nie zmienione przez tę poprawkę; nie powtarzano ich.
Fixtures bez EU5/NVDA, callbacków gry i zmian konfiguracji.
Test wykrył i pozwolił poprawić separator stylu w parserze pytania.

CoreA21E: A21E05C2A1C26A151B5FF9D8B95F2B73E553F6C9D86C59204DB6C3C20A924C9E,
build/EU5AccessCore.A21E-dlc-playset-warning.dll. Instalacja w STATUS.
Nowa obsługa nie ma jeszcze oceny NVDA. Żywy model Save i próba odwrotna
są potwierdzone; pełny produkcyjny reader/aktor A21E oraz wariant Apply
wymagają kolejnej próby. Nie potwierdzono tooltipów, checkboxa lub EN.

Instalacja po potwierdzeniu zamknięcia: brak EU5, zgodny EXE i cztery
własne pliki; kopia8775/manifest build/inprocess-backups/20261006-221323-538.
Proxy/Controller/licencja bez zmian, bez startu gry/procesu pomocniczego.
7 października: po nowej jednorazowej zgodzie terminalowej launcher11
uruchomił PID29264/creation134358090267104784, startUTC01:10:26.7104784.
Marker11 wykorzystany. Wynik próby i poprawka poniżej.

## Odmowa A21E i poprawka — 7 października

Użytkownik: bez zmiany zestawu Zapisz wykonał się bez pytania; po wybraniu
zestawu z modami pytanie się otworzyło, ale odczyt został odrzucony.
PID29264/creation134358090267104784, zgodny EXE potwierdzany przez sondę.
`dlc-warning-production-29264-20261007.txt`: model1/origin Save,
public0. `dlc-warning-public-29264-20261007.txt` wykazał rzeczywiste
przyciski z własnym record1455/tag0/value0/final0, zamiast directtag1.
Pierwotne założenie bezpośredniego rekordu przycisku było błędne;
bezpośredni tag1 jest w oknie. Callback/wrapper i jego typ pozostały zgodne.

Nowy `dw_binding_sample` korzysta ze wspólnego kontraktu fizycznego
inherited lookup3142B40/konwersji3140190, ustalonego wcześniej w Ghidrze
i instrukcjach: `settings-static-contract-20261003.md` oraz
`login-script-binding-contract-20261002.md` w build/reports.
Nie wywołuje getterów. Najbliższy supplied model musi być tą notification,
końcowe okno musi zawierać jej direct tag1/final1. Final null, shadowing,
obce przekierowanie, cykl lub brak członkostwa w parent children odrzucane.
Nieaktywne union+28 nie jest odczytywane. Dwie całe próbki muszą być zgodne.
Wspólny walidator eventu wydzielono z istniejącego account-message readera;
jego historyczny wariant direct zachowuje osobną, nieposzerzoną bramkę.

Po tej zmianie public/modal1, lecz snapshot0. Dalsza diagnostyka
`dlc-warning-production-stage-29264-20261007.txt`: parent name
**confirmation**, vtable6566B50, root `_root_`, oba powiązania i activechain1.
Wcześniejszy warunek windows_layer był błędny także dla tego ostrzeżenia.
Definicja main_menu/gui/notifications/jomini_message.gui:79 niezależnie
wskazuje layer=confirmation. Snapshot i inverse/detach wymagają teraz
dokładnie confirmation, tego samego kontekstu/korzenia i reciprocal links.

Końcowy reader: `dlc-warning-production-final-29264-20261007.txt`.
Publiczne pięć pozycji bez tooltipu; source/model/public/modal/snapshot/
surface/guard/cancel_state/ok_state/stable=1, calls=0, payloads=0.
To odczytowe bramki przygotowania akcji, nie wywołanie callbacku/pickera
lub wynik NVDA. Aktor w uruchomionej A21E pozostaje poprzedni.

Werror;110 testów ostrzeżenia (w tym unresolved dependency, shadowing,
final-null, redirect i confirmation) oraz107 konta PASS. Diagnostykę etapu
przeniesiono do lokalnej zmiennej, bez wspólnego stanu workera/HWND;
końcowy Werror/110 PASS. Niezmienionego konta nie powtarzano.
Core97A9, SHA25697A9E95E9FC6292EAF5C9C019E835BC7D71CDFF3DFC4EA3596205BA204F2C99F,
build/EU5AccessCore.97A9-dlc-warning-inherited-context.dll; instalacja w STATUS.
Apply-wariant ostrzeżenia nadal bez pomiaru runtime;
checkbox i tooltip pozostają poza obsługą. Nie resetowano flagi ostrzeżeń,
nie zmieniano draftu i nie uruchamiano akcji sondą.

97A9 zainstalowana po potwierdzonym zamknięciu gry i kontroli EXE/manifestu;
kopia A21E: build/inprocess-backups/20261007-032551-201. Launcher12 po
CheckOnly i nowej jednorazowej terminalowej zgodzie uruchomił PID50060,
creation134358099909470186,7 października startUTC01:26:30.9470186.
Marker12 wykorzystany; wynik próby poniżej.

## Potwierdzenie OK po Zapisz — PID50060

7 października użytkownik: „Odczyt, komunikat i powrót do panelu działają”.
Dotyczy pytania po Zapisz i świadomego OK z dwoma Enterami, zgodnie
z instrukcją próby. Log social-profile-activation-50060-20261007-013034.txt:
Save token4 o01:29:04.195UTC → rozpoznane pytanie o01:29:04.279.
OK token5 o01:29:28.247 na HWND/thread37564=expected37564,
pełny primary event/result7. Dispatch o01:29:28.253, zanik pytania i ten sam
świeży panel o01:29:28.258. Nie uruchamiano Zastosuj w tym pomiarze.
Własny log potwierdza wykonanie/bramki; odsłuch i wygodę osobno potwierdził
użytkownik. Nie powtarzać tej udanej próby tylko dla potwierdzenia.
Anuluj nowego aktora i wariant Apply pytania nadal bez osobnej próby NVDA;
nie weryfikowano trwałości zapisu pliku ani opcji checkboxa/tooltipu.
