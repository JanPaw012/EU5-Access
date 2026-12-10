# Tworzenie konta Paradox — 2 października 2026

## Zakres i bieżący stan

Na polecenie użytkownika dodano obsługę formularza otwieranego z menu
przyciskiem „Stwórz konto”. Zainstalowany rdzeń do próby:
`FF8E7CC556DBAC915CD5C95D14C0223E3333E3B1B9C4126A74E30D8958B94E68`.
Ocena NVDA jest jeszcze w toku. Żadnego konta w ramach badań ani autotestów
nie utworzono i nie wysłano formularza. Próba ma używać danych testowych i Anuluj.

Zwykła obsługa pozostaje w procesie EU5. Własny edytor jest standardowym
dialogiem Windows utworzonym przez DLL na wątku HWND gry, bez dodatkowego
procesu. Nie korzysta z natywnego Tab/Enter menu EU5 ani z OCR. Proxy nadal
czeka2s, pierwsze60s rdzenia korzysta z wąskich odczytów.

## Źródła i pomiar

Ponownie sprawdzono instalację Steam, build24187685 oraz EXE:
`C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe`,
SHA256 `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`.
Bez kopiowania plików gry do projektu odczytano bazowy GUI Jomini,
`create_account_window_instanced.gui`, własne typy SDK oraz polską lokalizację.

Po osobnej jednorazowej zgodzie terminalowej wystartował PID22836,
creation134353771591568546, 01:12:39.156UTC. Faktyczne otwarcie ID14/token1
wykonało się na wątku23004, HWND1790426. Użytkownik potwierdził otwarty pusty
formularz, zamknął go i otworzył ponownie na potrzeby odczytu.

Sonda `native/create_account_probe.c` odczytuje ograniczone drzewa GUI i
publiczne dane modelu. Pomija całe poddrzewa pól e-mail/hasło, payloady
editboxów i pola modelu+C0/D0. Nie wstrzykuje klawiszy, nie zapisuje pamięci,
nie wykonuje funkcji gry ani pełnego skanu. Nie robiono zrzutów ekranu konta.
Pomiary: `build/reports/create-account-open-22836.txt`,
`create-account-closed-22836.txt`, `create-account-model-open-22836.txt`,
`create-account-model-closed-22836.txt`.

Próba odwrotna wykazała:

| Obiekt/pole | Otwarte | Zamknięte |
| --- | --- | --- |
| create_container, low20 flag+D8 |6000|6018|
| create_container_inner, low20 flag+D8 |24000|24008|
| kontekst+110 |ten sam create_container|inne okno menu|
| alpha obu okien |1/1|1/1|

Tekst i podłączenie do drzewa zostają po zamknięciu. Nie są dowodem
widoczności. Kontekst ma puste listy blokad oraz fokus/capture0 w zmierzonym
wariancie. Aktywacja sprawdza też przodków, wszystkie znane korzenie, warstwy
tooltipów i natywny picker. Wymiary pochodzą z widgetu i są przekształcane
przez funkcje silnika; brak kliknięć OS ani zgadywanych współrzędnych.

## Ghidra i powiązanie modelu

Celowana dekompilacja Ghidra12.1.4 / Java21.0.12.1, projekt TEMP EU5Static
tego samego EXE, bez pełnej autoanalizy. Raporty w `build/reports`:
`create-account-{register,methods,model,binding,changes,setup,context,property,owner,links,link-targets}-ghidra-20261002.txt`.
Javac zgłaszał AccessDeniedException przy zamykaniu archiwum TraceModeling,
ale kod zakończenia0; klasy i celowana dekompilacja dostępne, complete=true.

Pierwsza hipoteza wspólnego rejestru Achievements była błędna. Właściwe
powiązanie: window+E8 → data context, wektor+90, rekord64B, wskaźnik modelu+0,
tag+30=1, type+38=1460 zgodny z rejestracją EXE+8443BDC. Model
CCreateAccountView ma vtable650B6E0 i interfejs+10/vtable650E7C0,
właściciela+28 tego samego okna i nazwę+40 „create_container”.
Nie używać wcześniejszych błędnych etykiet Country/Year przy2BA1400/1440
w pierwszym raporcie; poprawne bindingi są w późniejszym raporcie binding.

| Operacja/dane | RVA lub offset |
| --- | --- |
| SetEmail / SetPassword |2B93D70 /2B93DA0|
| SetYear / SetMonth / SetDay / SetCountry |2B93D00 /2B93D10 /2B93D20 /2B93CF0|
| ToggleMarketing |2B93CD0|
| CanCreate / CreateSubmit / Hide |2B940D0 /2B93850 /2B937D0|
| Kraje: rekord24B, id+0/tekst+8 |model+60, count250|
| Lata: u32 |model+78, count150, 2026..1877 w tej sesji|
| Miesiące / dni: u32 |model+90 /+A8, 12 / dynamiczne1..31|
| e-mail / hasło PdxString16 |model+C0 /+D0|
| Wybrane country/day/month/year |model+E8/EC/F0/F4|
| Marketing / tworzenie w toku |model+F8 /+F9|

SetYear i SetMonth przeliczają listę dni i korygują wybrany dzień, także dla
lat przestępnych. Dostępność korzysta z bieżących list i nie nadpisuje pól
modelu ręcznie. SetEmail/Password kopiują otrzymany PdxString; własny bufor
wejścia jest po wywołaniu zerowany. Callbacki SDK widgetów mają vtable657D1B0,
funkcję+10→329F550 i właściciela+8 ten sam przycisk. Zaloguj ma dwie akcje:
Hide oraz ToggleLogin. Inne cztery przyciski mają jedną.

CreateSubmit bezpośrednio nie jest wywoływany przez dostępność: używany
jest rzeczywisty przycisk i standardowe zdarzenia silnika press/release.
Anuluj także używa rzeczywistego widgetu. Metody pól/list/marketingu są
wywoływane na wątku HWND po nowych bramkach stanu i zasłonięcia.
Odsyłacze Agreement/Privacy prowadzą do funkcji SDK7305A0/7305F0.
Pierwsza próba wykazała wewnętrzny viewer opisany poniżej; nie są to
potwierdzone przejścia do zewnętrznej przeglądarki.

## Obsługa

Lista14 pozycji: e-mail, hasło, rok, miesiąc, dzień, państwo, zgoda marketingowa,
informacja o akceptacji dokumentów, Umowa użytkownika, Polityka prywatności,
stan/błąd formularza, Utwórz konto, Zaloguj się, Anuluj.

- Góra/Dół wybierają element; Home e-mail, End Anuluj.
- Enter na e-mailu/haśle otwiera własne standardowe pole Windows. Enter lub
  Zapisz zatwierdza w modelu gry; Escape/Anuluj zamyka edytor bez zmian.
  Hasło ma ES_PASSWORD i odczyt „puste/wypełnione”, bez treści i liczby znaków.
- Enter na dacie/państwie otwiera standardową listę aktualnych wartości
  modelu. Góra/Dół, Home/End i wyszukiwanie po wpisaniu liter obsługuje kontrolka
  Windows. Enter zapisuje, Escape nie zmienia gry. Nazwy państw są rzeczywistymi
  angielskimi nazwami SDK; nie podstawiono własnego tłumaczenia.
- Spacja (lub Enter) zmienia wyłącznie opcjonalną zgodę marketingową.
  Inne Spacje nie wysyłają formularza. Nie zaznacza się jej automatycznie.
- Enter na Utwórz konto odczytuje skutki i prosi o drugi Enter w15s.
  Zmiana pozycji, danych, modelu, pauza lub utrata fokusu anulują potwierdzenie.
  Drugie żądanie ponownie sprawdza SHA256 wszystkich danych i wybór marketingu,
  stan rzeczywistego przycisku i silnikowe blokady. Nie przechowuje treści
  danych w żądaniu aktywacji. Nie ponawia rejestracji samoczynnie.
- End→Enter lub Escape z formularza uruchamia Anuluj. Potwierdzenie wymaga
  ukrycia tego samego okna i powrotu rozpoznanego menu.

Natywny Tab/Enter gry nie jest drogą obsługi. Tab/Enter we własnym standardowym
dialogu należą do jego kontrolek Windows. Warstwa gry oddaje im wszystkie
klawisze, gdy dialog#32770 ma fokus; NVDA obsługuje standardowe pola.
Ocena tego zachowania przez użytkownika jest oddzielnym testem, jeszcze w toku.

Prywatność: sonda nie czyta wartości pól. Produkcyjny kod czyta je dla edycji,
kontroli zmian i mowy e-maila; hasło nigdy nie jest wypowiadane. Własne bufory
są zerowane. Mowa formularza ma oddzielny kanał `ca_say`: własny log rdzenia
zapisuje stały status, bez e-maila i komunikatów serwera. Log aktywacji zawiera
identyfikatory/powody/czasy, bez danych pól i digestu. NVDA otrzymuje e-mail
do odczytu na życzenie; nie zmieniono konfiguracji jej logów.

## Testy, instalacja i ograniczenia

Zbudowano rdzeń z-Werror. Celowane autotesty:40 formularza (typed context,
właściciel, tag, typ, bounds, callbacki, maskowanie hasła, UTF8, digest danych,
wygaśnięcie/generacja/model, templateES_PASSWORD),563 nawigacji (w tym Spacja
tylko w kontekście konta),160 aktywacji (w tym odrzucenie błędnego formularza,
transport na właściwym wątku i dokładnie jedno wykonanie). PASS, bez EU5,
NVDA i wywołania rejestracji. Pierwszą kompilację testu aktywacji zatrzymał
Werror unused-function; dodano sprawdzenie odrzucenia nieprawidłowego żądania.
Raporty `create-account-{selftest,navigation-selftest,activation-selftest}-20261002.txt`.
Po poprawce prywatnego kanału mowy ponownie zbudowano rdzeń; nie powtarzano
niezmienionych testów nawigacji/transportu.

Przed wymianą gra zamknięta, EXE/manifest/cztery własne pliki ponownie
sprawdzone. Zmieniono wyłącznie Core. Udany poprzedni rdzeń F13 i jego manifest
są w `build/inprocess-backups/20261002-035458-669/`. Krótko zainstalowany EBEB
przed końcową poprawką logowania jest w035633-275; nie uruchomiono go w EU5.
Do wycofania do sprawdzonej wersji preferować kopięF13/035458-669.

Po świeżej jednorazowej zgodzie start próbny PID12520,
creation134353798280094105, 01:57:08.009UTC. Launcher sprawdza końcowy hash
FF8E i komplet4 plików; nie uruchamia capture ani stałego pomocnika.
Użytkownik potwierdził odczyt listy, edycję i późniejszy odczyt testowego
e-maila. Log potwierdza zapis e-maila i roku, anulowanie wyboru kraju oraz
przełączenie marketingu na wątku HWND34324. Nie są to osobne oceny odsłuchowe
każdej kontrolki. Po Umowie pojawiły się odmowy zasłonięcia innych kontrolek;
użytkownik nie zobaczył nowego dokumentu przez OCR. Sonda wykazała otwarty
`legal_docs_viewer` i później ukryty formularz. Bramki zasłonięcia pozostały
poprawne; zabrakło obsługi nowego kontekstu, a komunikat o przejściu na
zewnątrz był błędny. Nie wysłano formularza.

## Poprawka wewnętrznego dokumentu — przygotowana do próby

Odczyt PID12520: viewer ma33 węzły, flags24000, tytuł „Przeczytaj dokument prawny”,
tekst i OK. Nazwy rodzica nie potwierdzono w tym odczycie; późniejsze badanie
PID38828 wykazało `windows_layer` w znanym korzeniu. Tekst GUI+3C8
i modelu+78:20914 bajtów UTF8,147 nowych linii,30 znaczników stylu. Pełnej
treści nie zapisano do raportów. Typed context: rekord64/tag1/type1463,
vtable650D160/650E888, owner+28 wskazuje to samo okno.

Ghidra12.1.4 istniejącego TEMP zgodnego EXE powiązała GetDocumentText6D1CD0,
Agree2B97E10 i wirtualne Hide975650. Agree wywołuje SDK
`SetLegalDocumentAsViewed`, potem Hide. To oznaczenie dokumentu jako
przeczytanego; nie dowód akceptacji umowy ani rejestracji. Hide nie wykonuje
tego wywołania SDK. Show odtwarza okno, więc nie wolno zakładać stałego adresu
między Umową a Polityką. Źródła: `legal-viewer-{bindings,methods,close}-ghidra-20261002.txt`,
`legal-viewer-vtable-20261002.txt` i `create-account-legal-model-12520.txt` w build/reports.
W methods raport2B97960 błędnie nazwano konstruktorem: jest fragmentem kodu;
właściwe ustalenia pochodzą z vtable i close, nie z tej etykiety.

Nowe trzy `native/legal_document_*.inc` przejmują kontekst przed formularzem.
Góra/Dół czyta tytuł i osobne fragmenty tekstu, Home początek. Parser usuwa
wyłącznie zmierzone BOLD;SIZE i reset stylu, zachowuje słowa oraz dzieli długie
akapity przy odstępach. Nieznany styl wstrzymuje tekst i OK. Enter na
rzeczywistym OK jawnie opisuje oznaczenie przeczytania. Pierwszy wariant
miał także własne „Zamknij dokument” i Escape wywołujące Hide po walidacji
modelu/fokusu/korzeni/native pickera. Próba odwrotna poniżej odrzuciła ten
wariant. Nie ma kliknięć ani wejścia OS. Sukces wymaga ukrycia tego samego
viewera i ponownie rozpoznanego formularza lub menu.

Celowane testy po rozszerzeniu:60 formularza/dokumentu,161 aktywacji PASS;
raporty `create-account-legal-{selftest,activation-selftest}-20261002.txt`.
563 nawigacji z wcześniejszego przebiegu pozostaje aktualne (klawiszy nie zmieniano).
Końcowy build-Werror naprawia także niezainicjalizowany nagłówek przy błędzie
tekstu i zachowuje działającą obsługę zamknięcia przy kolejnych błędnych odczytach.
Gra ponownie zamknięta, EXE/manifest4 zweryfikowane; tylko Core wymieniony na
**8F1460F816EFDA7CA0FBC7B94A80AF6949AE8D387AFCEEA64554A1E9C7C0CA1F**.
Kopia poprzedniegoFF8E i manifestu: `build/inprocess-backups/20261002-043009-002/`.

Nowa jednorazowo zatwierdzona próba: PID38828,
creation134353819427438211, start02:32:22.7438211UTC, bez capture/helpera.
Użytkownik zgłosił brak przejścia do dokumentu i ponowne odmowy zasłonięcia.
Krótka sonda wykazała viewer24000 przy nadal aktywnym formularzu6000.
Uzupełniony odczyt rodziców znalazł błąd: kod wymagał `_layer_`, a rzeczywisty
rodzic to **windows_layer**, vt6566B50/flags4120, bezpośredni znany_root.
Nie był to problem w setterze ani brak okna. Pełna produkcyjna ścieżka
po zmianie samej nazwy, wyłącznie odczytem nadal otwartego viewera:
menu=1, found=ten sam viewer, layout=1, load=1, lines=**93**, surface=1,
other_contexts=1. Żadnych wartości konta ani wywołań gry.
Raporty `create-account-legal-{binding,corrected-binding}-38828.txt`;
poprawiona sonda porównuje rzeczywistą treść GUI i modelu, zapisuje tylko
liczby i strukturę. Nowy rdzeń zbudowany-Werror, czeka na zamknięcie gry
przed wymianą i ponowną próbą. Nie powtarzano niezmienionych autotestów
setterów/transportu po tej korekcie nazwy; test dobrany do przyczyny to
produkcyjny odczyt otwartego viewera.

Po odpowiedzi użytkownika „Zamykam” kontrola procesu wykazała zamkniętą grę.
Pierwsza wymiana zatrzymana przez sandbox przy zapisie do Steam; ponowienie
z uprawnieniami i pełnymi bramkami EXE/manifest4 zakończone. Aktualny Core:
**064EFD5FFE4CE6D4BA1B033D12BA0693BB1D74ABE61A7A1E3FFDAB17B6335A61** (ówczesny wariant do próby).
Kopia8F14/manifest: `build/inprocess-backups/20261002-043944-609/`.

CheckOnly launchera pin064E zgodny. Kolejna osobna zgoda terminalowa bez
prefix_rule: PID31356/creation134353825053209308, start02:41:45.3209308UTC.
Użytkownik potwierdził otwarcie i odczyt Umowy. Zamknij/Escape wracały na jej
początek. Końcowy log wykazał6 udanych Hide na HWND24844 przy stale tym samym modelu,
lecz różnym widgetu OK: gra odtwarzała viewer. Nie był to odrzucony klawisz.

## Potwierdzone OK i uzgodniona obsługa końcowa

Dodatkowa celowana Ghidra:2B978B0 odtwarza i pokazuje nieprzeczytany dokument,
gdy view jest ukryty i istnieje oczekiwanie SDK.2B97AD0 odświeża binding danych.
Odczyt publicznego account_test typed context wykazał kontroler **type1462**:
owner+10 ten sam widget, owner+30 ten sam LegalDocsViewer, backend+0 zgodny
z globalnym SDK. To dodatkowa bramka tożsamości w końcowym kodzie. Raport
`create-account-legal-cancel-binding-31356.txt` potwierdza layout/load/surface/
other_contexts=1 i93 fragmenty z tą bramką.

**Nie używać2B97560 jako zamknięcia dokumentu.** Raporty Ghidry nazwane
`legal-viewer-dismiss*` i `legal-viewer-cancel-binding*` zawierają własne
etykiety badawcze. Dokładny odczyt stałej RVA6509E20/6B wykazał nazwę
**Logout**, nie Cancel. Funkcja ukrywa viewer i zmienia stan SDK; nie jest
semantycznym zamknięciem samego dokumentu. Robocze wywołanie usunięto przed
instalacją; nie wykonano go w EU5. Także99DA80 nazwane w raporcie IsVisible
jest operacją pokazywania istniejącego view, a nie biernym getterem.
Źródła: `legal-viewer-{update,owner,dismiss,dismiss-state,cancel-binding}-ghidra-20261002.txt`
i celowane refs w build/reports. Własne etykiety nie dowodzą semantyki.

Użytkownik wybrał **zamknięcie wyłącznie po wybraniu OK**. Końcowa lista ma
tytuł, osobne fragmenty i rzeczywisty OK jako ostatnią pozycję: End→Enter.
Escape tylko odczytuje instrukcję wyboru OK, nie wywołuje gry. Usunięto
własne „Zamknij”. OK oznacza dokument jako przeczytany i zamyka go, lecz nie
akceptuje umowy ani nie wysyła rejestracji. Native press/release na HWND,
nowa walidacja tuż przed akcją, bez bezpośredniego wywołania SDK Agree.

Użytkownik potwierdził rzeczywiste OK i powrót reagującego formularza.
Log token9/ID50:03:03:33.927UTC, HWND24844, wiek31ms, result7;
ukrycie tego samego viewera i rozpoznanie formularza03:03:34.013,
**86ms później**. Polityka token11/ID41 otwarta03:05:38.847;
jej rzeczywiste OK token12/ID50:03:05:51.259, powrót03:05:51.339,
**80ms później**. Użytkownik potwierdził również odczyt Polityki i powrót,
edycję/zapis/odczyt hasła, miesiąca, dnia i państwa: „Tak, wszystko działa”.
Hasło odczytywane wyłącznie jako wypełnione, bez treści. Zapisane wybory
mają potwierdzenia modelu w logu; marketing także przełączono w tej sesji.
Logi: `create-account-trial-{activation,discovery}-31356.txt`.

Na nowe polecenie użytkownika zwykłe linie nie mają już prefiksu „Tekst”.
Nagłówki zachowują oznaczenie struktury. Ogólna zasada jest w AGENTS.md.
Testy końcowego widoku/modelu/prefiksu69 oraz aktywacji161 PASS; rdzeń
zbudowany-Werror, bez wysyłania. Po Anuluj token22/ID45 na HWND24844,
03:10:45.803UTC (wiek31ms/result7), ukryto ten sam formularz i rozpoznano menu
03:10:45.880, **77ms później**. Użytkownik potwierdził działanie Anuluj,
powrót i zamknięcie gry. Nie ma wywołania Submit w logu.

Przy ponownie sprawdzonej zamkniętej grze, zgodnym EXE i manifest4 wymieniono
wyłącznie Core na **2065E04436C7C6DA24848B742CB7044F5BDE5C51660C9BBA7206E59CD059DE7E**.
Kopia064E/manifest: `build/inprocess-backups/20261002-051150-650/`.
FF8E i udany przed tym etapem F13 także zachowane. Proxy2s i60s wąskich
odczytów bez zmian. Launcher pin2065 CheckOnly zgodny; nie uruchomiono gry
ponownie do powtarzania udanych prób. Końcowe zmiany widoku (jedno OK,
Escape tylko instrukcja, brak „Tekst”) mają test widoku/klawisze bez zmian;
dodatkowa tożsamość kontrolera ma produkcyjny odczyt w żywej poprzedniej próbie.
Nie przypisywać tym trzem końcowym zmianom osobnego odsłuchu po instalacji.
Końcowe logi zachowane, EU5 i własne sondy/testy nie działają.

Nie potwierdzono rzeczywistej odpowiedzi serwera ani utworzenia konta.
Odczyt obejmuje model.creating i świeży komunikat błędu. Samo zamknięcie
formularza nie jest ogłaszane jako sukces rejestracji. Okno logowania pozostaje
bez odczytu. Oba dokumenty, OK i pola mają ocenę użytkownika w tej sesji. Inne języki, konta,
rozdzielczości i echo hasła NVDA wymagają odpowiednich prób, bez deklaracji
pełnej zgodności.

Etap zakończony w potwierdzonym zakresie formularza. Jeden następny krok
przy kolejnym zleceniu obsługi konta: powiązać login_window i jego pierwsze
pole z rzeczywistym modelem, Ghidrą oraz próbą odwrotną; nie uruchamiać
tego etapu samoczynnie. Test rzeczywistej rejestracji wymaga świadomej decyzji
użytkownika i nie jest automatycznym testem tej funkcji.
