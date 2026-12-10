# Obciążenie mapy i dostępne oszczędności — 4 października 2026

**Późniejszy etap:** [rzeczywisty pomiar w nocy 4/5 października](pomiar-zasobow-mapy-20261004.md)
potwierdził poprawę przy ustawionych przez użytkownika 50% skali. Poniższy
raport zachowuje zakres wcześniejszych odczytów, wykonanych przed próbą.

## Zgłoszenie i zakres

Użytkownik zgłosił wyraźne spowolnienie nawigacji całego komputera podczas
wczytywania mapy po „Wybierz dowolny kraj” oraz po zakończeniu ładowania.
Doprecyzował: **spowolnienie ustępuje po zamknięciu EU5**. Pyta, czy ładowanie
może obciążać bardziej niż rozgrywka i czy ustawienia mogą jeszcze pomóc.

Ten etap obejmuje odczyt sprzętu, zapisanej konfiguracji, ostatniego logu
wydajności, istniejących raportów i źródeł DLL oraz oficjalnych materiałów.
Nie uruchamiano EU5, nie zmieniano konfiguracji ani DLL, nie kompilowano
i nie uruchamiano testów. Wartości konta nie trafiły do wyników ani raportu.

## Stan sprawdzony ponownie

- Brak procesu EU5 w tym etapie. EXE w Steam ma SHA256
  `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`.
  Wszystkie cztery własne pliki zgodne z manifestem Active; Core164F nadal
  zainstalowana. Kopia do wycofania2D27 opisana w poprzednim etapie.
- Odczyt CIM, po jednorazowej zgodzie terminalowej: Windows11 Home,
  Ryzen7 8845HS,8 rdzeni/16 logicznych procesorów, Radeon780M,
  sterownik32.0.13022.3006. Około32GB fizycznej RAM; w pojedynczym odczycie
  bez gry wolne15536856KiB, około14,8GiB. CPU19% jest pojedynczym odczytem
  **bez gry**, nie pomiarem obciążenia podczas ładowania.
- Aktualny pulpit: **3200×2000,120Hz**. To nie dowód rozdzielczości renderowania
  gry. Graphics.resolution nie ma w zapisanej konfiguracji; ostatni debug.log
  również zgłasza brak tego ustawienia. Tryb oraz faktyczny rozmiar obrazu gry
  wymagają sprawdzenia w otwartym panelu.
- Pole AdapterRAM i raport369MB dedykowanej pamięci w system.log nie oznaczają
  całkowitego limitu pamięci zintegrowanej grafiki. GPU może współdzielić RAM:
  [wyjaśnienie AMD](https://www.amd.com/en/resources/support-articles/faqs/PA-280.html).

## Rzeczywiste ustawienia i pozostałe możliwości

Odczytano wyłącznie publiczne ustawienia Graphics/Terrain z
`%USERPROFILE%\Documents\Paradox Interactive\Europa Universalis V\pdx_settings.json`.
Ostatni zapis pliku:2026-10-04T21:03:28.7972104Z. Ustawienia zapisane na dysku
nie są pomiarem ich skutku ani świeżym odczytem modelu zamkniętej gry.

- DX12, very_low, limit30FPS, vsyncfalse.
- Wyłączone: główne wygładzanie, filtrowanie anizotropowe, cienie, cząsteczki,
  obiekty mapy, bloom, blur, odbicia/refrakcja, teren3D i triplanarUV.
- Tekstury oraz szczegółowość siatek: low. Animowane portrety, ich SSAO
  i unsharp masking: false. Pozostało próbkowanie portretów x2.

Większość typowych oszczędności graficznych jest już zastosowana.
[Oficjalny poradnik Paradox](https://forum.paradoxplaza.com/forum/threads/tips-for-improving-your-system-performance-in-eu5.1865631/)
wskazuje koszt wygładzania, filtrowania, triplanarUV, siatek i cieni;
nie dowodzi, że ponowne obniżanie już wyłączonych efektów pomoże tutaj.

Najbardziej uzasadniony pozostały kierunek to **Skala renderowania**:
historyczny typed odczyt `settings-expanded-graphics-46388-20261003.txt:48`
potwierdził50–200%, krok10%, wartość100%, enabled1. Była dostępna przy
wyłączonym upscale, więc ten dowód nie wymaga DLSS. Publiczny opis w
`clausewitz/loading_screen/localization/cw_settings_l_polish.yml:39–41`
stwierdza, że skala nie zmienia interfejsu użytkownika. Przy skalowaniu obu
wymiarów wartość50% oznacza75% mniej pikseli obrazu niż100%; nie ustalano
tu osobno implementacji renderera i nie jest to obietnica
75% mniejszego zużycia GPU/RAM. **Próba50%** jest pierwszą propozycją;
bieżące enabled/blocked oraz wartość trzeba sprawdzić przy otwartej grze.
Nie zmieniono jej automatycznie. Konfiguracja Graphics nie zapisuje render_scale.

Drugim kierunkiem jest mniejsza rozdzielczość gry. Lista konkretnych
dostępnych rozdzielczości nie została zapisana w historycznych sondach;
nie przedstawiać1280×800 lub1920×1200 jako już potwierdzonych trybów.
Jeżeli gra rzeczywiście renderuje w3200×2000,1920×1200 ma64% mniej pikseli,
a1280×800 ma84% mniej. To proporcja pikseli, **nie obietnica procentowego
spadku czasu, RAM lub zużycia GPU**.

Nie potwierdzono w GUI wariantów10/15/20FPS ani wyłączenia MSAA portretów:
publiczne etykiety limitu obejmują30/60/90/120/144/165,
historyczny model ma8 wariantów, bez pełnego zapisu ich podpisów.
Portrety mają3 warianty; compound_settings.txt przewiduje x2/x4/x8.
Nie dodawać do konfiguracji zgadywanych wartości.
`game/loading_screen/settings_relations.json:3–17` potwierdza, że vsync=true
wyłącza ręczny limiter i wymusza off; zachować tę zależność w przyszłej próbie.

## Co pokazuje ostatnia sesja

Lokalny `logs/performance_degradation.log`, ostatni zapis
2026-10-04T21:11:34.4425264Z, odpowiada ostatniej sesji31288.
Trzy próbki z datą świata1337_04_01:

| Total Time(s) | Average Delta(ms) | Przybliżone FPS(1/delta) | MaxDelta(s) | Memory Usage(MB) | Memory Usage Virtual(MB) |
| --- | --- | --- | --- | --- | --- |
|230,548|33,468|29,88|0,0367|10765,5|11348,517|
|361,924|36,483|27,41|3,7168|10665,525|11386,146|
|485,618|34,350|29,11|0,5801|10686,874|11462,947|

Średnia bliska30FPS nie wyklucza długich przerw. Memory Usage jest polem
logu gry, nie świeżym pomiarem całego systemu lub pamięci GPU. MaxDelta
nie wskazuje przyczyny ani czasu oczekiwania NVDA. Nie zmierzono w tej
sesji CPU/GPU/dysku/pagefaultów; nie można wyliczyć kosztu samej DLL.
Data świata nie zmienia się między tymi próbkami; to nie próba aktywnej
ani późnej kampanii. Nie sumować pamięci z tej sesji z późniejszym pojedynczym
odczytem wolnej RAM jako równoczesnych danych.

## Koszt DLL — audyt źródła, bez pomiaru CPU

Read-only audyt i celowana kontrola źródła wskazały dodatkowy kandydat:
**powtarzane pełne walidacje GUI nawet bez nowego klawisza na mapie**.
`native/map_controller.inc:202/210` wykonuje mp_snapshot i mp_surface_ready;
worker śpi100ms dopiero po zakończeniu kroku (`eu5access_inprocess.c:1709–1720`).
Zagnieżdżone podwójne próbkowanie ponawia walidację rodzeństwa warstwy.
`new_game_transition_lobby.inc:40–61` odczytuje vtable i parent każdego dziecka
oddzielnymi ReadProcessMemory oraz sprawdza unikalność pętlą kwadratową.
Przy **historycznie** zmierzonych274 dzieciach osiem takich walidacji oznacza
co najmniej4384 małe odczyty na krok, jeszcze bez reszty źródła/drzewa.
Nie znamy czasu tego kroku w ostatniej sesji, jego aktualnej liczby dzieci
ani udziału w obciążeniu Windows; nie przedstawiać statycznego wyliczenia
jako pomiaru CPU.

Drzewo dodatkowo sprawdza źródło/geografię reprezentanta bez nowego klawisza
(`map_country_ui.inc:159–174/353`). Nazwy krajów pozostają lazy po rozwinięciu,
a pending ma fastpath bez pełnego snapshotu. Nie znaleziono tight CPU spin;
normalny worker stosuje100ms, oczekiwanie przejścia250ms, przygotowanie10ms.
Budżet25ms aktora sprawdzany po wpisie nie ogranicza twardo pojedynczej
walidacji/gettera (`map_country_catalogue.inc:124`, `map_overview_activation.inc:91`).

Szeroki fallback nadal istnieje po60s, z maksymalnym budżetem16GiB
**odczytanych danych**, nie alokacją16GiB; bufor ma1MiB.
Rozpoznana sesja mapy, własny forward-wait i destination latch blokują wejście
do niego (`eu5access_inprocess.c:1575`). **Ctrl+Shift+F12 nie jest wyłączeniem DLL**:
polling wyników i diagnostyka loading są przed gałęzią pauzy1659–1662,
a rozpoczęty scan sprawdza stop_requested, nie pauzę. Sama pauza nie daje
pełnego porównania z grą bez pracy dostępności.

Nie zmieniano kodu. Możliwa przyszła optymalizacja to rzadsza kontrola
bezczynnej mapy, przy zachowaniu pełnych świeżych bramek przed odczytem
i aktywacją. Pomiar ma rozdzielić jej koszt od samego silnika.

## Wniosek i kolejny krok

Ładowanie może mieć większy **chwilowy** koszt CPU, dysku i pamięci niż
spokojna/pauzowana gra: zasoby trzeba odczytać i przygotować jednocześnie.
Nie oznacza to, że aktywna szybka lub późna kampania będzie lżejsza.
Utrzymujące się po ładowaniu spowolnienie wymaga dodatkowo sprawdzenia
renderowania mapy, presji RAM/pamięci GPU, dysku i kosztu naszej DLL.
To hipotezy, nie ustalone przyczyny. Nadmierne odczyty pamięci z dysku mogą
powodować opóźnienia całego systemu, ale tutaj ich jeszcze nie zmierzono:
[Microsoft — liczniki pamięci i dysku](https://learn.microsoft.com/en-us/troubleshoot/windows-client/performance/how-to-determine-the-appropriate-page-file-size-for-64-bit-versions-of-windows).

Zgłoszenie nie dowodzi, że projekt trzeba przerwać. Nie ma też jeszcze
dowodu wygodnej wydajności aktywnej kampanii. Następny konkretny krok:
**jeden ograniczony pomiar CPU/RAM/GPU/dysku podczas przejścia menu →
ładowanie → nieruchoma mapa, zanim zostanie przygotowane drzewo**,
z rozróżnieniem pracy gry i warstwy dostępności. Potem dobrać jedną
zmianę Skali renderowania na podstawie rzeczywistego modelu ustawień.
Start tylko po nowej jednorazowej zgodzie terminalowej bez prefix;
zmiana konfiguracji wymaga ustalenia z użytkownikiem. Bez automatycznego
rozpoczynania rozgrywki ani stałego procesu diagnostycznego.
