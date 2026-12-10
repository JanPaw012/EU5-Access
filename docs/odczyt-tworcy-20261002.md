# Twórcy: wiersze tekstu i rzeczywiste przyciski — 1/2 października 2026

## Źródło i zakres

Etap zamówiony przez użytkownika: pełny tekst Twórców, jeden niepusty wiersz na
element, Wstecz na liście; dodatkowe rzeczywiste kontrolki według oceny.
**Końcowy zakres po ocenie użytkownika: tylko wiersze i Wstecz.** Początkowo
dodano trzy rzeczywiste przyciski przesuwania napisów, ale użytkownik uznał je
za zbędne dla całego logicznego dokumentu i polecił usunięcie. Z listy i ścieżki
aktywacji zostały wycofane; poniższe badanie metod modelu jest źródłem ustaleń,
nie opisem obecnych dodatkowych akcji.
Nie obejmuje innych nowych okien. Bez OCR, natywnego Tab/Enter, współrzędnych
kliknięcia i stałego procesu pomocniczego. EXE ponownie sprawdzony:
`C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`, 142660216 B,
FileVersion 1.0, Steam build 24187685.

Źródła GUI odczytano w instalacji, bez kopiowania ich do workspace:
`frontend_credits.gui`, `credits_window.gui`, `jomini/credits/credits_base.gui`.
JominiFrontEndCreditsView zawiera rzeczywisty Wstecz, a osobny
JominiCreditsWindow ma `credits_scroll_area`, wielowierszowy textbox
`[CreditsWindow.GetCredits]` oraz Wolniej, Wstrzymaj/Kontynuuj, Szybciej.
Przyciski zamknięcia/tytuł z bazowego szablonu są zakomentowane w wariancie EU5.
Ukryte przyciski pasków przewijania nie są dodatkowymi pozycjami interfejsu.

## Ghidra i instrukcje

Rzeczywista Ghidra 12.1.4 w istniejącym projekcie TEMP ze zgodnym EXE, celowane
funkcje, bez pełnej autoanalizy i zapisu roboczej transakcji. Własne raporty:

- `build/reports/credits-string-and-model-ghidra-20261001.txt`: konstruktor
  0x2BD8470, otwarcie 0x2BD9250, budowa tekstu 0x2BD86A0, PdxStringInitialize
  0x371EA90. Wszystkie cztery dekompilacje zakończone.
- `build/reports/credits-controls-ghidra-20261001.txt`: GetText 0x2BD9510,
  TogglePause 0x2BD9470, Faster 0x2BD94B0, Slower 0x2BD94D0, cztery zakończone.
- `credits-control-api-20261001.json`, `credits-control-bindings-20261001.txt`,
  `credits-control-model-methods-20261001.txt`, `credits-leaf-controls-20261001.txt`
  są własnymi wynikami wyszukania rejestracji i instrukcji Capstone; nie
  przedstawiać ich jako osobnej dekompilacji Ghidry.

Model CreditsWindow: vtable 0x65105E8, GUI +0x28, tekst PdxString +0x58,
scrollarea +0x68, pozycja +0x70, pause +0x74, speed +0x78. Pause przełącza bajt;
szybkość ma trzy wartości 50/100/400, ograniczające widoczność Wolniej/Szybciej.
Kod dostępności nie wywołuje tych metod bezpośrednio ani nie zapisuje pól modelu.
Przekazuje native primary press/release do sprawdzonego rzeczywistego buttonu;
silnik wykonuje jego oryginalną listę OnClick i własne powiązanie modelu.

PdxString ma 16 bajtów. Znak bajtu +15 wybiera format: nieujemny = długość
inline, pojemność 15 łącznie z NUL (najwyżej 14 bajtów tekstu); ujemny = wskaźnik
+0, długość uint32 +8, pojemność uint32 +12 z ustawionym bitem31. NUL i pełna
długość muszą być zgodne. Ghidra i GetText potwierdzają ten format niezależnie.
Stary dekoder mógł odczytać drukowalne bajty adresu jako krótki napis. Nowy
dekoder używa znacznika, dwóch zgodnych odczytów payloadu i nagłówka oraz
ścisłego UTF-8. Syntetyczne fixture uzupełniono o rzeczywistą metadane; nie
zmieniono oczekiwanych napisów. Test ze wskaźnikiem 0x4141414141 celowo odtwarza
dawną pułapkę, wymagając tekstu payloadu zamiast `AAAAA`.

## Pomiar odczytowy PID 11052

Start po osobnej zgodzie terminalowej, creation 134353645296509195.
`credits-content-open-11052-20261001.txt` i `credits-content-details-11052-20261001.txt`:
19 węzłów, unikalny JominiCreditsWindow oraz pojedynczy textbox bezpośrednio
pod credits_scroll_area; wspólny root/kontekst z rzeczywistym Wstecz.
Tekst 46626 bajtów UTF-8, 2597 separatorów LF, najdłuższy wiersz 113 bajtów.
Jedyne dodatkowe znaki sterujące to 0x15, znaczniki stylów: credits_title,
credits_studio, credits_role, credits_discipline oraz reset `!`.
Zachować nagłówki i nazwiska, usuwać wyłącznie te znane znaczniki oraz puste
wiersze. Nie dzielić po dopasowaniu obrazu i nie używać pliku credits.txt jako
zamiennika żywego tekstu.

Trzy buttony mają jedną domyślną akcję +0x310 i pustą custom +0x3D0;
callback vtable 0x657D1B0, slot +0x10 -> 0x329F550, właściciel +8 = ten sam
widget. Świeże captiony i nazwy, unikalne położenie w tym oknie, vtable,
przodkowie i callback muszą być zgodne. Żadne adresy tej sesji nie są stałe.

Użytkownik potwierdził otwarcie, potem zamknięcie Escape i powrót menu.
`credits-content-closed-11052-20261001.txt`: ten sam window zmienił flags
0x6000 -> 0x6018; alpha nadal 1/1 i tekst w pamięci. Sama obecność tekstu
lub alpha nie oznacza aktywnego okna. Ograniczony capture 13444 zakończył się:
33 klatki / 179 próbek / 36270316 B. Ostatnia klatka 061 zawiera menu,
nie jest dowodem obrazu później otwartych Twórców; niezależną ocenę stanu tego
pomiaru przekazał użytkownik.

## Implementacja i sprawdzenie techniczne

`native/credits_content.inc` odkrywa ograniczone poddrzewo znanych korzeni,
zachowuje tożsamość węzłów i czyta pełny źródłowy tekst jednokrotnie po wejściu.
Wąskie odczyty przed nawigacją sprawdzają adresy, vtable, wzajemne podłączenie,
kontekst, stan okna, header tekstu i bieżące podpisy/stan kontrolek. Zmiana
nagłówka/innej tożsamości unieważnia dokument. Limit 512 KiB UTF-8 i 4096
niepustych linii; nieobsługiwany format wywołuje komunikat i ograniczony Escape.
To logiczny pełny dokument, również poza viewportem automatycznych napisów;
nie deklarujemy fizycznej widoczności każdego odczytanego wiersza.

Końcowa kolejność: wiersze źródła; Wstecz zawsze ostatni. Przyciski wzrokowego
przesuwania nie są pozycjami ani akcjami dostępności. Nadal mogą służyć do
sprawdzania tożsamości poddrzewa i ewentualnego rzeczywistego fokusu okna.
Góra/Dół, Home/End bez zawijania; Enter na tekście informuje o
braku akcji. End -> Enter zamyka Wstecz, Escape z dowolnej pozycji robi to samo.
Ctrl+Shift+F12 oddaje klawisze NVDA; powrót odczytu ponownie waliduje okno.
Informacje są pobierane wewnątrz DLL.

Początkowy kod żądań ID17–19 używał tych samych bramek/wątku HWND co menu/Back,
lecz nie testowano tych akcji w grze; ścieżkę usunięto na polecenie użytkownika.
Nie przedstawiać badania ani przygotowanego wcześniej kodu jako działającej
obecnie aktywacji trzech kontrolek. Back nadal wymaga świeżych bramek,
fokusu/capture/drag, blokujących kontekstów i silnikowego pickera. Jego powrót
handlera nie oznacza sukcesu. Wymaga ukrycia Backview i contentwindow oraz
stabilnego rozpoznania menu w 3 s. Dopuszczony wyłącznie świeżo rozpoznany fokus
na własnych rzeczywistych przyciskach Twórców.

Końcowy `build-inprocess.ps1 -SelfTest`: 7 eksportów, proxy 2047 ms,
539 sprawdzeń nawigacji/tekstu/wierszy/kontrolek, 19 korzeni, 152 aktywacji,
SEH caught=1. Brak EU5 i NVDA w testach syntetycznych. Poprzedni przebieg
przed doprecyzowaniem fokusu/zaniku contentwindow też przeszedł; ponowienie
uzasadnione zmianą tych bramek. Domyślne OCR/panele nadal wycofane.

## Instalacja i próba użytkownika

Przy zamkniętej EU5 ponownie zgodne EXE i manifest czterech własnych plików.
Wymieniono tylko Core na
`0F27C8D5DE92144AC7ABE6CF24C06EBC5D431731E32EBDE29E2D013AEF94D227`.
Poprzedni Core 9AEC i manifest: `build/inprocess-backups/20261002-000217-010/`.
Proxy 2 s / pierwsze 60 s wąskich odczytów zachowane.
Nowy `Start-EU5CreditsListTrial.ps1 -CheckOnly` przeszedł bez startu/helpera.
Po świeżej terminalowej zgodzie bez prefix_rule rozpoczęto próbę PID876,
creation 134353657668807905, start 2026-10-01T22:02:46.8807905Z (2 października
00:02 lokalnie). Capture32312 ograniczony do180s.

Próba odczytu i Wstecz z użytkownikiem zakończona, ocena poniżej. Nie
przedstawiać testów syntetycznych jako fizycznego odsłuchu NVDA.

W PID876 rdzeń zapisał `credits_lines_loaded` 22:03:57.808UTC, 1759 wierszy.
Niezależna sonda używająca tego samego parsera/świeżego RPM potwierdziła
1759 wierszy / 1763 pozycje / visible7 / enabled7;
`build/reports/credits-document-live-876-20261002.txt`. Klatka149 z22:05:17.477UTC
pokazuje tekst Twórców, Wstecz i trzy przyciski napisów. Sam obraz nie dowodzi
odczytu poszczególnych pozycji ani ich aktywacji.
Capture32312 zakończony po limicie: 110 klatek, 179 próbek, 103180995 B,
stderr pusty, własne startup/menu/activation skopiowane do katalogu
`build/reports/eu5-frames-876-134353657668807905-20261001-220247-006/`.
Nie ma pełnego skanu w logu tego pomiaru. Przy otwarciu panelu wystąpiła
chwilowa odmowa preflight podczas przejścia, następnie stan i dokument
rozpoznano; nie nazywać tego odmową odczytu całego okna.

## Potwierdzenie użytkownika i końcowa wersja

Użytkownik: odczyt działa, pierwszy nagłówek „Fate of the Phoenix”, End wybiera
Wstecz. Nie ocenił automatycznej pierwszej zapowiedzi, od razu zaczął nawigować.
Polecił usunąć Wolniej/Wstrzymaj/Szybciej: wizualne przesuwanie nie ma znaczenia
przy pełnym dostępnym dokumencie. Końcowa lista ma dla tego tekstu
**1759 wierszy + Wstecz = 1760 pozycji**; źródło tekstu i akcja Back bez zmian.

W tej samej sesji End -> Enter wykonał jedno Wstecz:
22:09:31.185–186UTC, token3/ID16, **29132 = wątek HWND**.
Ukrycie obu paneli i stabilne menu potwierdzono22:09:31.559UTC, **373ms** po
wyniku handlera. Końcowy log zachowano po limicie capture:
`build/reports/credits-final-activation-876.txt` i
`build/reports/credits-final-menu-discovery-876.txt`.
Użytkownik usłyszał „Panel Twórcy zamknięty przyciskiem Wstecz”, potwierdził
powrót menu i działające strzałki, a potem zamknął EU5. Capture nie obejmował
tego późnego zamknięcia; niezależną ocenę wyniku przekazał użytkownik.
Nowego Escape w pełnej liście nie sprawdzano osobno; korzysta z tego samego
Wstecz. Wcześniejszy Escape potwierdzono w PID27352, nie powtarzano tej próby.

Po usunięciu trzech pozycji celowany build **538 nawigacji / 152 aktywacji
PASS**. Nie ponawiano niezmienionych kontroli proxy/korzeni/SEH ani gry.
Przy zamkniętej grze ponownie zgodny EXE i manifest, wymieniono tylko Core na
**617962D4D90AA1876C78689C385B997A9E5C4275620B6DC8C22180982DA81BD4**.
Kopia udanego0F27/manifestu: `build/inprocess-backups/20261002-001213-590/`.
Launcher CheckOnly zgodny, bez startu/helpera. Gry nie uruchamiano ponownie
po tej redukcji listy. Normalna dostępność pozostaje w procesie EU5.

Jedna sesja polskiego wariantu; nie deklarować innych języków, wszystkich
wariantów GUI/rozdzielczości ani pełnej zgodności NVDA. Następny krok to
wybrane przez użytkownika kolejne proste okno, np. Osiągnięcia, po powiązaniu
rzeczywistego GUI. Każdy przyszły start wymaga nowej jednorazowej zgody
terminalowej bez prefix_rule.
