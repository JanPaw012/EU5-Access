# CUIActionMessagePopup: rozpoznanie i brakujący kontrakt Anuluj

Stan na 20 października 2026. Ten etap dodaje wyłącznie odczytową
diagnostykę. Nie podłącza Anuluj ani nie zmienia produkcyjnego Core.

## Statyczny kontrakt tożsamości

Dla EXE 1.0/C0DB celowana Ghidra w istniejącym TEMP wskazuje:
`lobby-block-key-selector-20261020-955816fd471343daabf56be43affcac4.txt`
oraz `lobby-global-close-and-confirmation-20261020-54b79d.txt`.
CDEA60 konstruuje CUIActionMessagePopup, DA9F20 przechowuje własny adres,
a DAA250 dostarcza DialogConfig rzeczywistemu oknu. RTTI i wskazane
offsety VT dodatkowo sprawdzono odczytem PE; nie kopiowano ciał funkcji.

Odczytowy sampler
[confirmation_popup_metadata_20261020.inc](../tools/confirmation_popup_metadata_20261020.inc)
wymaga łącznie:

- świeżego root/context, wzajemnej zgodności drzewa i bezczynnej klatki;
- okna standardowej rodziny WINDOW o dokładnej publicznej nazwie
  `basic_confirmation_popup`, z poprawnym formatem napisu i terminatorem;
- unikalnego rekordu DialogConfig w danych okna: typ z RVA8416C54,
  stride64, tag1 i final1, z adresem pola **kanoniczny model+70**;
  pole zawiera kanoniczny model. Dawne założenie bezpośredniego wskaźnika
  zostało odrzucone pomiarem sesji52;
- VT modelu630A140, części +10:62FD5D0 i części +20:62F5DA0;
- model+38 równego oknu, model+70 równego modelowi oraz managera z +110
  o VT62FA988. Porównanie z managerem Zasad jest osobnym pomiarem;
  wartość `manager_match=0` oznacza brak tego porównania;
- zgodnych metadanych widoczności, canvas, focus/capture i listy modalnej,
  dwóch pełnych próbek oraz RDS final2 przed uznaniem wyniku.

To kontrakt diagnostycznego rozpoznania. Sesja52 potwierdziła typ modelu,
publiczne okno oraz powiązanie przez+70; pełny poprawiony sampler ścieżki
nie ma jeszcze dodatniego wyniku. Flagi drzewa, kolejność listy modalnej i zgodny model
nie zastępują dowodu najwyższej warstwy ani dostępności akcji. Wynik
odmawia przy zmianie źródła, niepełnym odczycie lub przejściu klatki.
Nie czyta treści, nazw użytkownika ani payloadów callbacków.

Zainstalowany zasób `main_menu/gui/dialogs.gui` deklaruje
`DialogConfig.OnDecline` na pierwszym przycisku, `close_window` i
`use_global_input_instance=yes`. Jest to dowód deklaracji, nie bieżącego
binderu. CE4520 tylko zeruje global83570CC; nie jest kontraktem zamknięcia
i nie wolno zastąpić nim natywnego Anuluj.

## Wąski dostęp przez właściciela i pełna droga Anuluj

Dalsza celowana Ghidra w TEMP
`lobby-stack-action-and-popup-cancel-20261020.txt` potwierdziła
C450D0:BB, C42E40:D0, DA9F00:1F i D90880:3F. C42E40 obejmuje trzy
przyległe fragmenty .pdata do C42F10, zweryfikowane instrukcjami.
C450D0 **rejestruje** kanoniczny model w wektorze właściciela. Niszczy
go jedynie w gałęzi braku właściwego właściciela; nie jest zwykłym release.

Dla rozpoznanej drogi lobby: global83823E0 → idler+10 → dokładny
`CIngameInterfaceIdlerGfx` VT62DEFB8 → gfx+40 → owner+8. Ostatni adres
to wektor modeli z pointer/capacity/count, stride8. Klasa Gfx jest już
potwierdzona w [istniejącym RTTI](../build/reports/new-game-lobby-open-handler-rtti-20261003.txt).
Odrębna gałąź frontendowa C450D0 używa gfx+10 i +2B0; nie jest fallbackiem
odczytu lobby. CDEA60 nie daje dowodu backlinku ActionManager → popup.

[Sampler właściciela](../tools/confirmation_popup_owner_metadata_20261020.inc)
przygotowano do ograniczonego odczytu tej listy, bez skanowania root.
Nieznane wpisy mają tylko metadane VT. Rozpoznany popup wymaga własnego
modelu, managera, DialogConfig, okna i pełnej ścieżki do jego root/context;
odmienny kontekst jest jawnie oznaczany. Nadal potrzebne są dwie próbki
i final2. Samo członkostwo w liście nie dowodzi aktywnej najwyższej warstwy.
Ten wariant nie był jeszcze zmierzony w chwili dopisania kontraktu.

Odczyt zgodnego PE/instrukcji wiąże rejestrator publicznego `OnDecline`
103B20 z wrapperem E28770 i helperem rejestracji E536A0, który używa typu
8416C54. Wrapper prowadzi do DA9F00. Ghidra DA9F00 potwierdza wywołanie
primary virtual58 i dopiero potem ustawienie model+C8=1. Dla dokładnego
CUIActionMessagePopup slot58 prowadzi przez C3ECD0 do listy model+F0.
CDEA60 buduje na niej kolejno:

- callback VT62F6D80 → CE4520, zerujący globalną blokadę;
- callback VT6300838 → D90880, niszczący i zerujący oczekujący callback
  manager+138+buttonCode*40 (pointer+38).

To wspólnie stanowi efekt modelowego Anuluj; samo CE4520 pomija drugą
czynność i znacznik zakończenia. Osobna lista model+D0/slot50 nie jest
zamiennikiem. Nadal nie potwierdzono bieżącego bindera widocznego przycisku,
pełnego zdarzenia ani najwyższej warstwy. Statyka nie uprawnia do wywołania
modelu bez tych warunków i świeżego ACK.

## Ukończony pomiar ujemny

[Raport MRG/CFP](../build/reports/rules-preset-global-resolver-41124-134369316560886153-94AD-20261020-20261020-022758-4187878-4b0bb413802a4f6f9e975b41833a3441.txt),
20 października o02:27:58 UTC, PID41124/creation134369316560886153,
loaded Core94AD. EXE, sesja, manifest i cztery pliki zgodne przed i po.
Dwie próbki i final2 przeszły; cała sonda trwała235ms.

CFP: `state0`, `blocked0`, `candidates0`, `inventory401`, jedna pozycja
modalna, żadna widoczna, focus/capture0. Potwierdzono brak rozpoznanego
popupu w **bieżącym root i jego bezpośrednich warstwach**, w tej próbce.
Nie jest to stan historycznych odmów RulesClose z block1. Nie potwierdza
braku okna w innym kontekście. Nie zbadano jeszcze dodatniej tożsamości
modelu, managera ani przycisku Anuluj w grze. Nie wykonano wejścia,
natywnych wywołań ani zapisów do pamięci gry.

## Następny krok

### Dodatni stan block1 w sesji52/AD9C

Pojedynczy Escape z Zasad po powrocie awaryjnym przeszedł przygotowanie,
request2/token29/id117, a odmówiły dopiero oba natywne Mode. Odczyt po
odmowie dał block1, jednego typed CUIActionMessagePopup, completed0,
zgodny kontekst i inny manager niż przycisk Zasad. [Raport i celowane odczyty](tooltipy-escape-zasady-20261020.md#rzeczywisty-mode-i-dialogconfig).
Nie utożsamiać tej odmowy z dawnym BUSY kontrolera; native dispatch nie zaszedł.

Wąskie odczyty supply potwierdziły DialogConfig372/tag1/final1 wskazujący
**model+70**, z zawartością równą modelowi. To wyjaśnia odmowę dawnego
samplera na etapie7, zgodnie ze statycznym DAA250. Oba diagnostyczne
samplery CFP/CPO poprawiono do tego dokładnego pola; bez ogólnego unwrap.
Ich pełna ścieżka/canvas oraz bieżący binder Anuluj nadal wymagają pomiaru.
Nie dodano aktora Anuluj, nowego Escape, Hide ani zerowania blokady.

Faza pomiarów52 zakończona. Gra nie jest potrzebna do obecnej pracy offline;
można ją zamknąć zwykłym sposobem. Kolejne badanie ma dotyczyć tylko
poprawionego powiązania, ścieżki i bindera po rzeczywistej odmowie Mode,
bez ponownego wywoływania całej diagnostyki lub sztucznych Escape.

### Próba 17D9 po awaryjnym powrocie z Zestawów

Użytkownik nacisnął jeden Escape w samych Zasadach i zgłosił:
„Nie potwierdzono możliwości powrotu z zasad gry. Akcja nie została wykonana”.
[Odczyt15:16:44 UTC](../build/reports/tooltip-read-cost-evidence-49028-134369820776835771-20261020-151644-3720419-f8309da8856e4eba93b0e3713cf516a4.txt)
potwierdził sesję50/PID49028/creation134369820776835771, loaded17D9,
EXE1.0/C0DB, manifest i cztery pliki przed/po. Brak nowych wpisów żądania
lub callbacku po token25 Zestawów z15:12:06.347 UTC. Log jest poniżej limitu
odczytu; nie ma nowego RulesClose ani `rules_popup_diagnostic`.

Dokładny komunikat występuje w `map_rules_controller.inc` w guardzie
`!ui->serial || mgr_current_state(ui->serial)!=2u || !mgr_ui_environment()`.
Guard jest przed `request_mgr_action`, które zapisuje zarówno przyjęcie,
jak i odmowę żądania. Zestawienie unikalnego komunikatu i braku nowego
requestu wskazuje odmowę w kontrolerze przed aktorem HWND. Nie zmierzono
oddzielnie serialu, wyniku current_state i środowiska w chwili odmowy.
Nie rozróżniono BUSY od utraty tożsamości w current_state.

Ta próba nie dotarła do Mode ani do samplera popupu. Brak wpisu samplera
nie jest ujemnym wynikiem listy właściciela, dowodem braku dialogu ani
odtworzeniem historycznego block1. Nie ponawiamy Escape w celu wymuszenia
tej dawnej odmowy. Na polecenie użytkownika wyłącznie zapisano dane;
bez zmian kodu, kompilacji, instalacji, pamięciowej sondy i wywołań gry.

### Wcześniejszy pomiar ujemny i brakujący stan block1

MRI20 o03:02 UTC uzupełnił próbę ujemną bezpośrednim rejestrem właściciela
lobby: zero modeli, block0, dwie zgodne próbki/final2. Nie ogranicza to
poszukiwania do root ani nie wyjaśnia historycznej odmowy block1.
W przygotowanej17D9 `menu_mode_popup_diagnostic.h` wykonuje krótki odczyt
tego rejestru dopiero po rzeczywistej odmowie obu Mode RulesClose i świeżym
after.state/block1. Limit3ms/48 zakresów/384B/dwa modele, prywatne final2;
liczbowy log powstaje po zakończeniu wywołania. To telemetria stanu po
odmowie, bez dowodu aktywacji i bez zmiany jej wyniku. Sampler przeszedł
fixtures actual-Core; dodatnia obserwacja runtime nadal jest potrzebna.

Potrzebny jest rzeczywisty stan odmowy z block1. Przy następnej takiej
odmowie zatrzymać dalsze Escape i zachować okno do jednego odczytowego
pomiaru; nie odtwarzać blokady sztucznie ani nie powtarzać obecnej próby
ujemnej. Najpierw potwierdzić typed visible popup, jego manager i właściwy
kontekst. Jeżeli block1 utrzymuje się bez kandydata w tym root, ustalić
odpowiedni root z istniejącego rejestru GUI; nie traktować wyniku NONE
jako uprawnienia do ominięcia blokady.

Dopiero dla potwierdzonego okna odczytać bieżący przycisk Anuluj, jego
rekord zdarzenia, owner/model oraz binder `OnDecline`. Zastosować już
znaną statykę; celowana Ghidra ma objąć wyłącznie brakujący runtime binder
lub osiągany handler, nie ponownie całą konstrukcję popupu. Przed aktorem
potrzebny jest dowód najwyższej warstwy, pełnego zdarzenia na HWND,
braku uruchomienia Accept oraz świeży ACK zamknięcia popupu i powrotu
do właściwego okna. Sam dispatch, Hide lub block0 nie stanowi ACK.

Nie ma nowej funkcji do próby. Nie wykonywano dodatkowych testów po
zapisaniu tego raportu; nie powtarzano sondy ani Ghidry.
