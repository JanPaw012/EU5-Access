# Mody i DLC — Zastosuj, 6 października 2026

Późniejsze uzupełnienie: [odczyt ostrzeżenia i jego Anuluj/OK](mody-dlc-ostrzezenie-20261006.md).
W próbie8775 otwarte pytanie poprzedzało Zapisz; nie był to dispatch Zastosuj.
Poniższy pierwotny brak obsługi OK dotyczy85B6/B540/8775. A21E przygotowuje
obsługę tego modalu; instalacja i zakres NVDA wyłącznie w najwyższym STATUS.

Zlecenie: udostępnić rzeczywisty Zastosuj, zachowując osobny Zapisz,
cztery obszary i brak automatycznego potwierdzania ostrzeżeń.

## Źródła i kontrakt

Zainstalowany EXE SHA256
C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF,
instalacja Steam Europa Universalis V. GUI wiąże dolny przycisk
ModsGui.DownloadAndApplyChanges z CanApply i dynamicznym ApplyText.

- Primary event: wrapper2B7FF00 →2B7B340, jedno wyrażenie, type/dependency167,
  kind3/index0, bez argumentów/nested/dodatkowych callbacków,
  confirm/before/pending i innych grup. HWND zachowuje pełne zdarzenie,
  silnikowe predykaty/picker, rodziców, modalność i fokus. Bez bezpośredniej
  metody modelu, natywnego Tab/Enter lub zgadywania współrzędnych.
- CanApply A89A80 →2B7ADE0: busy+148 wyłącza; zmianę wskazuje +149/+14A,
  różne selected/active ID albo Playset+A0. Strict BOOL8, dwa zgodne odczyty.
  +14B nie należy do tego predykatu.
- ApplyText AA5000 →A89910: +148 przełącza podpis z Zastosuj na
  Oczekiwanie na wczytanie zasobów. Odczyt rzeczywistego TEXT potomka
  tego samego przycisku, bez historycznego fallbacku.
- 2B7B340 może otworzyć confirm_continue_playset_issues /
  playset_warning_message, gdy Interface/warning_wrong_playset jest
  włączone, +14C=0 i HasPlaysetIssues2B7ACC0 stwierdzi niepusty Playset+90.
  Akceptacja VT6508908/+10=2B88EE0 prowadzi do2B7AD40; odmowa
  VT65081D8/+10=6AC920 jest pusta. To statyka, bez żywego pomiaru ostrzeżenia.
- 2B7AD40 ustawia +148=1, zleca backend Save2F041F0, sygnał0CE8
  i komendę Game/SplashScreen. Void nie dowodzi końca pobierania/zastosowania.
  2B7A660 zeruje +149 i ukrywa okno; nie jest setterem ukończenia Apply.
  Busy jest zerowany w konstrukcji kontrolera.

Pochodzenie: zainstalowane GUI/notifications/lokalizacja; Ghidra12.1.4
w istniejącym TEMP (dlc-apply-flow oraz dlc-apply-reload); Capstone/pdata
i własne raporty dlc-apply-*.txt w build/reports. Ciała dekompilacji
pozostają w TEMP. Ważne ścieżki i predykaty sprawdzono instrukcjami;
szerokie zakresy dekompilatora nie dowodzą sąsiednich funkcji.

## Obsługa i wynik

Przyciski panelu: Home → Dół wybiera Zastosuj. Pierwszy Enter zapowiada
zapis zestawów, możliwe pobranie modów i przeładowanie zasobów.
Drugi Enter w15s wysyła pełne zdarzenie na HWND.

Potwierdzenie przypina ten sam panel/model, selected ID, stan zmian,
prywatną nazwę zestawu, DLC i ID modów w kolejności wczytywania.
SHA256 wyłącznie w pamięci, bez nazw/hashów draftu w logach.
Zmiana pozycji/obszaru, pauzy, fokusu, modelu/draftu albo timeout
unieważnia pin. HWND ponownie sprawdza pin i czas.

Oczekiwanie najwyżej180s, bez automatycznego ponowienia i bez pochłaniania
całej klawiatury. Podczas oczekiwania odkrywanie korzeni pozostaje wąskie;
inne czytniki frontend nie rezerwują wejścia na starym grafie.

Sukces wymaga zaobserwowanego busy lub wymiany frontend, świeżego
stabilnego menu, zakończonej fazy zasobów, busy0, braku zmian według
CanApply oraz zgodnego aktywnego draftu. ID zestawu może być odbudowany;
pin wyniku używa prywatnej nazwy i zawartości, a nie dawnego ID zestawu.
ID modów pozostają dodatkową ścisłą kontrolą. Przy poprawnym menu,
lecz niezgodnym/niedostępnym pinie, nawigacja wraca z jawną informacją
o niepotwierdzonym zastosowaniu. Timeout nie jest sukcesem ani anulowaniem.

## Granice i sprawdzenia

Ostrzeżenie issues nie jest zatwierdzane automatycznie. Rozpoznanie
powierzchni playset_warning_message informuje o blokadzie i zwalnia
wejście dla zwykłego Escape gry. Rzeczywiste OK wymaga oddzielnego
pomiaru żywego modelu/wiązań. Nie dodano przełączania ustawienia ostrzeżeń.

PID48796/creation134357812826392540: binding1, busy0, changed_selected1,
saved1, dirty0, selected/active17, issues puste. Produkcyjny odczyt
potwierdził dokument, CanApply, pin i event_state, bez akcji gry.
Raporty dlc-apply-state oraz dlc-apply-production-48796-20261006.txt
bez prywatnych nazw. Odczyt powtórzony tylko po zmianie pinu tożsamości.

Końcowy przebieg: DLC162/nawigacja583/transport2006 PASS=2751,
bez EU5/NVDA w fixtures. Wcześniejsze160/583/2006 dotyczyły wersji
przed doprecyzowaniem tożsamości i powrotu menu. Kompilacja Werror.

Core85B6:85B6FA77C65A10575EA01CBF2C8BFB07A3785A6181345F2F278907F514695F22,
zachowana build/EU5AccessCore.85B6-dlc-mods-apply.dll. Instalacja i próba
użytkownika: najwyższy STATUS. Sam odczyt bramek nie potwierdza aktywacji
Zastosuj, pobrania modów, przeładowania lub odsłuchu tej wersji.

Nie zmieniono proxy2s, wąskich60s, renderowania/FPS, wyłączonego remapu,
OCR/news ani architektury w procesie gry.

## Pierwsza próba i korekta tablicy korzeni

Core85B6 zainstalowano z kopią4C42 w20261006-202627-558, po stwierdzeniu
braku procesu oraz ponownej kontroli EXE/manifestu przez instalator.
Jednorazowy launcher08 po nowej zgodzie uruchomił PID41480,
creation134357853249707254. Tester OK i menu rozpoznane281ms później.
Zastosuj18:38:06.135UTC: callback/thread46248=expected46248, pełna walidacja
i dispatch7; busy18:38:06.181, wymiana korzeni18:38:06.584.
Użytkownik usłyszał zapowiedź przeładowania, potem menu wróciło wzrokowo,
lecz bez nawigacji. To nie jest potwierdzenie poprawnego końca dostępności.

RootProbe18:41:39–40UTC, bez akcji: MainMenu/phase2/preloadingComplete,
korzenie0/2 stabilne i wzajemnie podłączone, jedna ścieżka mainmenu_panel,
loadingABSENT. Slot1 ma flagę0, ale zachowany niepoprawny dawny pointer.
Reader85B6 wymagał flagi1 dla każdego niezerowego pointera, więc odrzucał
całe odkrywanie; pierwotny DlcModsProbe zakończył się5 przed modelem.
Raporty eu5-gui-contexts/paths/loading/static-root-41480-*-316190906.tsv.

Celowana Ghidra12.1.4 w TEMP i niezależne instrukcje wykazały:
85CC40 ustawia tylko byte+8=0, nie zeruje pointera;31D0CD0 sprawdza ten
bajt przed użyciem poprzedniego pointera i zapisuje nowy pointer/flagę1;
31A09C0 zwraca pointer tylko przy obsadzonym slocie.31A0A80 jest getterem
obsadzenia, mimo wczesnej roboczej nazwy Release. Destruktor31A07F0 także
omija nieobsadzony slot; wnioski ograniczono do instrukcji przed jego
skokiem do alokatora, bez przypisywania szerokiego ciała Ghidry tej funkcji.
Źródła: TEMP/gui-context-slot-lifetime i gui-context-slot-occupancy;
własne instrukcje gui-context-factory/release/reset oraz registry-references
w build/reports. Bez pełnej autoanalizy, startu gry lub kopiowania EXE.

Korekta native/gui_root_discovery.inc dotyczy odkrywania i taniej walidacji:
byte0 pomija dawny pointer bez odczytu spod niego; byte1 wymaga poprawnej
tożsamości korzenia. Obce wartości/padding, duplikaty i niestabilność nadal
odrzucane. Porównywana jest cała tablica, łącznie z pustymi slotami.
Fixtures sprawdzają dwa żywe sloty rozdzielone nieczytelnym pustym slotem,
obce flagi/padding i powielony żywy kontekst. Wynik kompilacji i pomiaru
poprawionego czytnika oraz następnej próby: najwyższy STATUS.

Poprawiona sonda w tej samej sesji przeszła exit0: roots2, czytnik menu2,
surface1, ModsGui zamknięty26038/bound1, nowe MainView/ModsGui, busy0,
changed0/saved0/dirty0, selected=active5, CanApply0, loadingABSENT,
menu_ready1. Raport dlc-apply-return-fixed-41480-20261006.txt.
Odczyt nie wywołał żadnej metody gry ani nie zmienił działającej85B6.
Nie dowodzi odsłuchu poprawionej nawigacji lub porównania dawnego pinu DLL.

Werror;2751 PASS po korekcie, następnie jeden test korzeni32 PASS,
razem2783. Test korzeni jest odtąd w Build-EU5DlcMods.ps1, żeby obejmował
zmiany wspólnej walidacji. CoreB540:
B540BED4F2542FE13247005E3F9D666F470A3ED709B83AB7DF61FFA27B742FF5,
build/EU5AccessCore.B540-dlc-mods-apply-return.dll. Instalacja i ocena NVDA
pozostają w STATUS. Nie powtórzono akcji Zastosuj w PID41480.

## Druga próba B540

Po sprawdzeniu zamkniętej EU5, EXE i manifestu instalacja B540 zachowała
85B6/manifest w build/inprocess-backups/20261006-205619-652.
Jednorazowy launcher09 po nowej zgodzie terminalowej: PID39896,
creation134357866550877827, startUTC2026-10-06T18:57:35.0877827Z.
Tester OK wykonał się na HWND/thread49388; rozpoznane menu265ms później.

Zastosuj18:59:18.060UTC: jedno wywołanie, pełny primary event/dispatch7
na thread49388=expected49388. Busy18:59:18.097, zmiana korzeni18:59:18.500.
Pierwsze nowe menu19:00:29.078, kolejne wąskie odkrycia scanned_bytes0.
Sonda --state potwierdziła nowe modele, panel zamknięty26038,
busy0/changed0/saved0/dirty0, selected=active5, CanApply0,
loadingABSENT i menu_ready1; exit0. Bez metod gry i prywatnych payloadów.
Raport: build/reports/dlc-apply-second-return-39896-20261006.txt.

Rdzeń19:01:36.467UTC zapisał dlc_mods_apply_fresh_menu_recognized,
czyli zgodny aktywny draft i gotowe menu,138,407s po akcji.
Log własny: social-profile-activation-39896-20261006-190215.txt;
odkrywanie: social-profile-menu-discovery-39896-20261006-190215.txt.
Historyczny prefiks nazw tych raportów nie oznacza pomiaru profilu.
Samo wywołanie kanału mowy nie dowodzi odsłuchu ani działania strzałek.
Użytkownik przed późniejszym potwierdzeniem zgłosił brak powrotu menu;
po ponownym sprawdzeniu samych strzałek odpowiedział „Menu jest odczytywane”.
Potwierdzono powrót nawigacji B540 w tej sesji. Nie uzyskano osobnej oceny
odsłuchu komunikatu końcowego. Ostrzeżenie i pobieranie nie były sprawdzane.
Nie ustalono jeszcze, jaka część138s była ładowaniem, oczekiwaniem na
warunki modelu lub brakiem fokusu EU5; nie przedstawiać tego jako samego
czasu ładowania gry. Ponowienia Zastosuj nie wykonywano.

## Menu przejściowe podczas Zastosuj

Użytkownik doprecyzował pytanie o wcześniejsze udostępnienie menu
z komunikatem ładowania jak przy pierwszym starcie. Core8775 rozdziela
gotowość publicznego menu od silniejszych warunków zakończenia Zastosuj.
To zmiana własnej prezentacji/pętli, bez nowych wywołań gry i bez
rozszerzania rozpoznanych stanów. Wykorzystano istniejące kontrakty GUI,
Ghidry oraz pomiarów faz: [informacje menu i ładowanie](informacje-menu-i-ladowanie.md)
i [niezależne klatki](pomiar-ladowania-klatki-20260930.md).

Odczyt przejściowy wymaga świeżego snapshotu ModsGui jako zamkniętego,
zaobserwowanego busy lub wymiany frontend, dwukrotnego lg_menu_return,
sprawdzonej gałęzi LoadingProbe i znanej fazy ACTIVE/READY/ABSENT.
Niegotowy katalog/backend nie blokuje samego odczytu potwierdzonego GUI.
Nie zastępuje to kompletnych danych potrzebnych do potwierdzenia zestawu.
UNKNOWN, zasłonięcie/modalność lub niepotwierdzone menu nadal blokują widok.

Menu przejściowe ma tę samą kolejność rzeczywistych elementów oraz
Góra/Dół/Home/End. Zapowiedź „Menu przejściowe. Oczekuję na zakończenie
Zastosuj”. Aktualny podpis loading_ingame_resources jest osobnym wpisem
tylko w ACTIVE. Przy READY/ABSENT, gdy czekamy na pozostałe warunki,
nie przedstawiamy nieaktualnej etykiety jako trwającego ładowania.
Enter objaśnia oczekiwanie; nie aktywuje przycisku i nie kopiuje wartości.
Przeładowanie ani potwierdzenie nie są uruchamiane ponownie.

dap_wait nie kasuje kolejki strzałek w zaakceptowanym widoku przejściowym.
dm_step nie może zakończyć/wyzerować śledzenia Apply jako zwykłego
zamknięcia panelu. Zakończenie nadal sprawdza busy/CanApply/active,
fazy zasobów oraz prywatny pin; zwalnia ograniczenie Entera.
Całe śledzenie ma180s i nie używa szerokich skanów. Modalne ostrzeżenie
zachowuje wcześniejszą drogę i nie jest automatycznie akceptowane.
Własny log dopisuje wyłącznie zmianę fazy menu przejściowego i utratę/
powrót fokusu podczas oczekiwania, bez danych konta/zestawu.

Sprawdzenia: pierwszy przebieg prezentacji2800 PASS (170/592/2006/32).
Po korekcie oddzielającej gotowość katalogu końcowy Build-EU5DlcApplyTransition:
Werror, DLC178 + nawigacja592 PASS=770. Testy obejmują niegotowy katalog,
ACTIVE niebędące zakończeniem, brak któregokolwiek dowodu, poprawne
zakończenie oraz mowę menu przejściowego bez instrukcji aktywacji/kopiowania.
Fixtures bez EU5/NVDA. Niezmienionych transportu i korzeni nie testowano
ponownie po tej korekcie. Kod: dlc_mods_apply.inc, dlc_mods_controller.inc,
eu5access_inprocess.c, menu_entries.inc. Core8775 SHA256:
8775C64B55934A8BD93C472731C2F8AB9BA1AC655960D867A521CD74815B4E36,
build/EU5AccessCore.8775-dlc-apply-transition-menu.dll.
Instalacja i zakres próby użytkownika wyłącznie w najwyższym STATUS.

## Menu przejściowe: próba97A9 — 7 października

PID50060/creation134358099909470186, Core97A9. Po potwierdzeniu odczytu
ostrzeżenia Save, rzeczywistego OK i powrotu panelu użytkownik uruchomił
Zastosuj. Log social-profile-activation-50060-20261007-013440.txt:
jedno wywołanie token8 o01:32:10.774UTC, pełny primary event/result7
na właściwym HWND/thread37564. Loading observed o01:32:10.833,
frontend roots changed o01:32:11.236. Wąskie odkrywanie scanned_bytes0;
nowe menu o01:33:21.758, menu przejściowe fazy ACTIVE o01:33:21.794.
To71,020s od akcji do rozpoznania przejściowego; nie czas samego loadera.
Odnotowano także przerwy i powroty fokusu.

Użytkownik: „Menu przejściowe również zadziałało”. Potwierdzenie dotyczy
wcześniejszego odczytu w tej sesji. Nie wymaga ponownej próby.
O01:34:38.643,147,869s po akcji, dap_wait dopuścił gotowe menu,
ale zapisał **dlc_mods_apply_menu_content_unconfirmed**. Warunki stanu
menu/zasobów zakończyły oczekiwanie; dap_digest(FALSE) lub porównanie
z prywatnym pinem zawartości nie potwierdziło zgodności zestawu.
Nie logowano pinu ani nazwy zestawu. Przyczyna nieustalona;
nie jest to dowód błędnego składu ani pełnego sukcesu zastosowania.
Zachowano uczciwą odmowę, bez retry akcji i bez obchodzenia porównania.
Użytkownik później potwierdził dokładnie zapowiedź o niepotwierdzonej
zgodności oraz aktywację Twórców, Osiągnięć i Nowej gry. Odmowa Ustawień
wynikała z podpowiedzi: [pomiar i poprawka](ustawienia-podpowiedz-20261007.md).
Post-Apply źródło/draft/digest są obecnie odczytywane; dawny pin już
usunięto. Nie ustalono powodu rozbieżności i nie ponawiano Zastosuj.
Przygotowana DBED loguje osobno pin_read_refused i pin_mismatch, bez
hashów lub prywatnych wartości; nie zmienia warunku zgodności.
Bez nowej kompilacji/testów technicznych dla zmian samej dokumentacji.

Późniejszy [pomiar bieżącego zestawu w PID19360](mody-dlc-biezaca-zgodnosc-20261007.md)
potwierdził trzy mody i kolejność oraz aktualne stany modeli. Nie odtworzył
utraconego pinu PID50060; nie rozstrzyga tamtej odmowy po Zastosuj.
