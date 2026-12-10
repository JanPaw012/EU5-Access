# Mody i DLC — podstawowy odczyt i listy, 6 października 2026

## Wynik i zakres

Zainstalowana CoreEB4A dodaje cztery obszary Tab/Shift+Tab: Zestaw, DLC,
Mody oraz Przyciski panelu. Każdy zachowuje osobną pozycję. Góra/Dół oraz
Home/End przeglądają bieżący obszar. Listy mają nagłówek i osobne wpisy
z pełną nazwą oraz rzeczywistym stanem. Rozpoznane znaczniki italic nie
wchodzą do mowy. Nie dodano OCR ani stałego procesu pomocniczego.

Enter nagłówka przełącza rzeczywiste rozwinięcie. Prawa rozwija; kolejna
Prawa wchodzi na pierwszy wpis. Lewa z wpisu wraca do nagłówka, kolejna
Lewa zwija. Tab nie otwiera list i nie zmienia zestawu. Escape i Enter na
ostatnim przycisku wracają istniejącą, potwierdzoną drogą do menu.

**To etap podstawowego odczytu, nie edycji zestawu.** Wpisy DLC/modów
są jawnie odczytowe. Zapisz/Zastosuj mają rzeczywisty stan disabled, lecz
ich aktywacja nie jest przygotowana. Zmiana/utworzenie/nazwa/usunięcie
zestawu, kolejność i automatyczne sortowanie modów, otwieranie katalogów
oraz interfejsu zewnętrznego pozostają nieobsługiwane. Nie wykonano żadnej
zmiany zaznaczeń, konfiguracji, pobrania, zapisu lub zastosowania.

## Źródła i pomiar

Instalację i EXE sprawdzono w tym etapie: Steam, Europa Universalis V,
EXE SHA256 C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF.
Badano zainstalowane mods_gui.gui i lokalizację oraz PID11236,
creation134357220745859885. Gra była uruchomiona za zgodą poprzedniego
etapu; nie uruchamiano jej ponownie do tego pomiaru.

Użytkownik otworzył panel i rozwinął nagłówki bez zmiany zaznaczeń.
Początkowy odczyt pokazał zwinięte listy; później DLC i następnie mody.
Wstępny wniosek o pustym źródle modów był błędny: listy jeszcze nie
zmaterializowano. Źródło LocalMods oraz rozwinięte GUI potwierdziły trzy
lokalne mody. Nie stwierdzono błędu podpisu „0/3”.

W bieżącym zestawie: DLC Monumental Bonus i Sacred Sites włączone,
Fate of the Phoenix wyłączone; trzy mody poza zestawem. Produkcyjny
czytnik potwierdził 14 pozycji w czterech obszarach i obie bramki
pełnego zdarzenia nagłówków. Sonda nie wywołuje kodu gry. Nazwy zestawu
nie wypisuje w końcowym sprawdzeniu dokumentu; prywatnych formularzy
i konta nie obejmuje.

Odczyty: build/reports/dlc-mods-content-open-11236-20261006.txt,
dlc-mods-content-expanded-11236-20261006.txt,
dlc-mods-context-owner-11236-20261006.txt. Ten ostatni zawiera końcowy
DOCUMENT loaded=1, obie binding=1/event_state=1 i poprawny odczyt
wszystkich pozycji. Wcześniejsze sondy zawierają także odrzucone próby
interpretacji pól; nie są kontraktem układu.

## Kontrakty własnego czytnika

- CModsGui: global typu83B52B4=167, +28 własne mods_gui, +FC SelectedId,
  +F0 fallback, +C0 wektor zestawów strideA8. SelectedPlayset jest
  wybierany po ID+68; nie zastępuj go cache ActivePlayset+E8.
- Zestaw: +28 wektor wskaźników modów, +40 wektor wskaźników DLC.
  LocalMods+70 jest wektorem rekordów **stride140**, nie C0. Wcześniejsza
  analiza sąsiedniego adaptera dotyczyła innego typu; potwierdzono właściwy
  adapter2B8C270, deskryptor62628C0→VT6508498 i runtime168.
- LocalMod w GUI: dostarczony finalny tag0/pointer dla168, zgodny z tym
  wektorem. Wybrany element dropdown ma finalny tag1/pointer169, zgodny
  z tym samym selected zestawem. Nazwa/stats pochodzą z jego TEXT.
- DlcEntry101: finalny tag3, descriptor75F33A8 i extractor2B816F0.
  Aktywna reprezentacja CPdxPtr dostarcza model; pochodzenie musi zgadzać
  się z pełnym źródłem +40 i ownerem+10 oraz ID zestawu+60.
- IsEnabled2B7D030: global8382498→+198→+68 backend, zestaw backendu
  +C0/stride70/ID+1C, DLC +28/stride10. Klucz z DlcEntry+18, boolean+8.
  Nie interpretuj LocalizedName+28 jako PdxString; to inny typ.
- Nagłówki: pełna primary akcja z jednym630B4B0/E75C20, wrapper3542520,
  kind3, requiredUINT32_MAX, index-1, jedno args32 (typ0/kind1/
  wrapper35423C0), jeden publiczny literal dlcs/local, bez nested/deps
  i innych callbacków. GetVariableSystem.Toggle zmienia widok.
  Sprawdzane są manager/single, właściciel, drzewo, fokus, modalność,
  aktywność i silnikowy picker na wątku HWND. Bez bezpośredniego zapisu Vars.
- Wynik rozwinięcia: ta sama tożsamość panelu/zestawu, zmiana obu ikon
  strzałki i flag listy, świeży kompletny dokument. Nie potwierdzaj samego
  dispatch. Brak potwierdzenia po3s daje odmowę bez automatycznej akcji.

Ghidra12.1.4: celowane funkcje w istniejącym EU5Static w TEMP,
bez pełnej autoanalizy i bez kopii gry. Raporty dekompilacji pozostały
w TEMP/eu5-ghidra-static: dlc-mods-content-wrappers-20261006.txt,
dlc-mods-model-leafs-20261006.txt, dlc-mods-resolver-20261006.txt,
dlc-mods-final-records-20261006.txt. Instrukcje/deskryptory oraz własne
wnioski w build/reports/dlc-mods-*.txt. Źródła odróżnione: Ghidra,
Capstone, GUI/lokalizacja, pomiar odczytowy, fixtures.

## Sprawdzenia i ograniczenia

Pierwszy zakończony przebieg Build-EU5DlcMods: DLC76,
nawigacja583, transport1838 PASS =2497. Fixtures obejmują niezgodny
callback/literal/argument/deskryptor, finalny rekord, rodzica, backend
checkboxu, duplicate/state poza zakresem i modyfikatory klawiatury.
Nie są próbą EU5/NVDA. Wcześniejszy przebieg zatrzymała kolizja nazwy
zmiennej w teście; naprawiono ją przed końcowym przebiegiem.

W otwartym procesie dodatkowo potwierdzono produkcyjny reader, wszystkie
14 pozycji i bramki obu nagłówków; sonda nie wywołała callbacków.
Późniejsza próba DLL została potwierdzona przez użytkownika poniżej.
Nie zmierzono konfiguracji z już wybranymi modami; inny typ/niekompletna
lista odmawia odczytu i zachowuje drogę Escape, bez zgadywania wpisów.
Tooltipy oraz modalne ostrzeżenia zapisu nie są odczytywane.

## Zgłoszenie powrotu po użyciu OCR

Użytkownik zgłosił brak nawigacji po domniemanym zamknięciu panelu.
Ponowiony za zgodą odczyt PID11236 pokazał jednak open1/26020,
fokus+118 na nagłówku modów2b333af4800, puste przechwycenia i listy
modalne. Log nie zawierał nowego callbacku zamknięcia po ostatnim
otwarciu. Użytkownik doprecyzował: Escape prawdopodobnie zamknął
rozwinięcie; później OCR i pauza nawigacji utrudniły zamknięcie panelu.
Nie przedstawiać tego jako potwierdzonego Hide z nieudanym powrotem.

Nowy czytnik akceptuje fizycznie powiązany fokus nagłówków aktywnego
panelu; stara59BF tego nie obejmowała. Escape żąda pełnego zamknięcia
panelu także po rozwinięciu. Menu dopuszcza również zachowany fokus
wyłącznie w potomku tego samego, typowanego i rzeczywiście ukrytego
mods_gui26038, przy sprawdzonej wzajemnej więzi rodziców/root/context.
Nie zmienia fokusu gry ani nie aktywuje ukrytej kontrolki. Pozostają
wszystkie bramki menu, dialogów, capture, pozostałych kontekstów i picker.
Zachowanie takiego fokusu po Hide jest zabezpieczonym przypadkiem;
nie zostało jeszcze zaobserwowane po zamknięciu z rozwiniętymi listami.

Powrót jest rozpoznawany także po zamknięciu poza dostępnością:
ta sama tożsamość otwartego/ukrytego panelu, dwa zgodne odczyty menu,
świeża powierzchnia i ponownie ukryty panel. Usunięto bezterminowe
oczekiwanie, gdy ukrycie nastąpiło, lecz menu nie przeszło sprawdzenia.
Brak wyniku po3s kończy oczekiwanie i nie ponawia akcji.

Sonda dostała brakujący resolve_achievements_window przed read_menu;
wcześniejsze MENU_RETURN reader0 z tej sondy nie diagnozuje stanu
produkcyjnego rdzenia. Prywatny fallback konta pomija przy nieznanym
fokusie. Raport metadanych: dlc-mods-menu-return-11236-20261006.txt.
Celowana Ghidra ModsHideComplete2B7A660 i pełne instrukcje20B potwierdzają
przekazanie do30DCEA0; downstream nie traktujemy jako dowodu resetu
fokusu. Dekompilacja pozostała w TEMP/dlc-mods-hide-complete-20261006.txt.
Java zgłosiła AccessDenied podczas zamykania JAR po kompilacji helpera;
dekompilator zakończył complete=true i zapisał zgodny raport. Wnioski
porównano z pełnymi instrukcjami, bez ponawiania gry.

Po nowych zmianach wykonano spójny końcowy przebieg: DLC86,
nawigacja583, transport1838 PASS =2507. Dodatkowo sprawdzono odrzucenie
obcego kontekstu, cyklu, odłączenia i złego stanu ukrytego panelu.
Pierwszą kompilację po zgłoszeniu ponowiono, ponieważ końcową korektę
fokusu dodano w jej trakcie. Wynik i hash poniżej dotyczą ostatniego,
niezmienianego w czasie kompilacji kodu.

Końcowy odczyt PID11236 nie wykonał się: podczas zgody istniał już
nowy PID17968. Nie uruchamiano gry w tym etapie i nie przypisujemy
pustemu raportowi wyniku produkcyjnego odczytu.

## Wdrożenie

Wcześniejsza przygotowana1B83 (przed poprawką powrotu):
1B83EE0DA2FA3112FA3AA6966A45627C2FFF534A3510E8582943AFE8ACD68CC2.
Końcowa przygotowana **EB4A**:
EB4AD2615CF3239EF571D1E369052293563CF2B4C727BC738BAD36869641384E,
zachowana build/EU5AccessCore.EB4A-dlc-mods-content-return.dll.
EB4A zainstalowano po zwykłym zamknięciu gry i świeżej kontroli braku EU5,
EXE oraz manifestu4. Kopia59BF/manifestu:
build/inprocess-backups/20261006-041750-428/.
Nie powtarzać wykorzystanych launcherów; każdy kolejny start wymaga
świeżej zgody. Nowy jednorazowy launcher03 sprawdza wszystkie cztery hashe.
CheckOnly potwierdził bramki bez startu. Potem za świeżą jednorazową
zgodą terminalową wystartowała próba PID46076,
creation134357272866893770, UTC02:28:06.6893770. Launcher03 wykorzystany;
brak stałego lub pomiarowego procesu pomocniczego w tej próbie.

## Wynik próby użytkownika z NVDA

6 października 2026, po uruchomieniu próby EB4A/PID 46076, użytkownik
potwierdził: „Obszary, informacje o stanie, rozwijanie/zwijanie i wyjście
do menu działają”. Potwierdzenie zamyka próbę czterech obszarów,
odczytu stanów i rzeczywistego rozwijania/zwijania list oraz powrotu
nawigacji menu po ich użyciu. Nie przypisujemy temu osobnej oceny
obu klawiszy zamknięcia ani dosłownej zapowiedzi. Nie jest też próbą
zmiany zestawu, checkboxów, zapisu, zastosowania, innych języków lub
konfiguracji z już wybranymi modami. Zamknięcie poza dostępnością
i zachowanie fokusu ukrytego potomka nie były osobno zmierzone.

Zaktualizowano dokumentację bez zmian DLL, dodatkowych testów lub
nowego startu gry. Nie zakładać zamknięcia EU5 na podstawie tego wyniku.

Następny krok, po zleceniu: kontrolowane przełączenie pojedynczego DLC
z potwierdzeniem rzeczywistego stanu draftu, bez automatycznego zapisu.
