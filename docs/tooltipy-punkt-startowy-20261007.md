# Tooltipy — punkt startowy kolejnego czatu, 7 października 2026

Użytkownik zlecił przygotowanie przekazania: następny czat ma pracować nad
dostępnością tooltipów, przed rozpoczęciem kampanii. Ten dokument jest
planem i katalogiem istniejących dowodów, nie implementacją ani nowym pomiarem.
Dawne „tooltipy poza zakresem” opisuje wcześniejsze etapy; nie jest zakazem
nowego zlecenia. Analiza ustawień Faster Universalis pozostaje odłożona.

## Co już ustalono

Aktualizacja8 października: trwa [implementacja panelu i wspólnego silnika](tooltipy-panel-i-silnik-20261008.md).
Aktualny wynik kompilacji/instalacji i zakres próby podaje najwyższy STATUS;
poniższy plan jest historycznym punktem wyjścia.

Po tym przekazaniu rozpoczęto [badanie gettera Ustawień](tooltipy-ustawienia-getter-20261007.md).
Użytkownik uzgodnił Alt+T (jeśli wolne) i panel z dwiema listami oraz
zagnieżdżeniami. Aktualne [uzgodnienia](uzgodnienia-obslugi.md#tooltipy--uzgodniony-panel-i-zagnieżdżenia)
zastępują poniższą otwartą kwestię skrótu. Obsługa jeszcze niewdrożona.

- CoreDBED nie udostępnia treści tooltipów. Rozpoznaje tylko pojedynczą podpowiedź własnego ustawienia, aby nie blokowała całej nawigacji. Jawna aktywacja może usunąć ją mechanizmem gry przed ponowną kontrolą akcji.
- PID50060: zmierzono otwartą podpowiedź, a po odsunięciu myszy stan odwrotny. Źródło to rzeczywisty TEXT `setting_title` pozycji Grafiki, supplied entry1532 w wybranej stronie. Przejściowy widget został usunięty; stary adres traci ważność.
- PID19360: użytkownik potwierdził poprawną nawigację Ustawień. Brak zdarzenia `settings_owned_tooltip_dismissed`: nie jest to dowód wykonania nowej metody usuwania widocznej podpowiedzi. Nie powtarzać już udanej próby samej nawigacji.
- Użytkownik nie widzi wskaźnika i nie może celować nim w konkretny element. Nie uzależniać pomiaru lub obsługi od hoverowania, ręcznego OCR czy zgadywanych współrzędnych.

Źródła: [raport Ustawień](ustawienia-podpowiedz-20261007.md),
[settings_tooltip.inc](../native/settings_tooltip.inc),
[settings_activation.inc](../native/settings_activation.inc),
[menu_activation.inc](../native/menu_activation.inc),
[settings_probe.c](../native/settings_probe.c).

## Istniejący wąski kontrakt Ustawień

RVA/offsety szesnastkowe, tylko dla dokładnego EXE z indeksu API:

- Stos kandydatów context+1C0, stride20, count+1CC. Zmierzony wyjątek wymaga jednego kandydata i direct1, zgodnych dwóch próbek.
- Widget vbox VT6315CE8, właściwy rodzic `_tooltip_root_` i reciprocal context. Źródło `setting_title` lub `setting_desc` musi należeć do tych Ustawień i jednoznacznie do wybranej strony przez typed entry1532.
- Inne podpowiedzi muszą być ukryte; obce źródło, modal, popup lub zmieniony model nie przechodzą wyjątku. To nie jest ogólny kontrakt wszystkich tooltipów EU5.
- Ghidra: ContextPushWindowCandidate31365E0; ContextClearWindowCandidates3136970 to void(context), usuwa natywnie przez30E5D10/30DCEA0 i zeruje count1CC. **3136970 nie otwiera ani nie odczytuje podpowiedzi.**
- Robocza nazwa3136AD0 „remove by source” była błędna; to picker kandydatów. Nie użyto jej jako aktora. Nazwa funkcji z raportu nie wystarcza do wywołania.

Własne instrukcje: `build/reports/settings-tooltip-clear-instructions-20261007.txt`.
Istniejący projekt Ghidry:
`%USERPROFILE%\AppData\Local\Temp\eu5-ghidra-static\EU5Static.gpr`.
Raport celowany w TEMP: `settings-tooltip-pop-20261007.txt`.
Narzędzie: [Invoke-EU5TargetGhidra.ps1](../tools/Invoke-EU5TargetGhidra.ps1).
Najpierw istniejące dowody, potem celowane funkcje zgodnego EXE;
bez pełnej autoanalizy, importowania kopii gry lub dekompilowanych ciał do repo.

## Gdzie treść nadal jest nieudostępniona

- Mapa wyboru kraju: Podsumowanie ma nazwane liczniki odczytowe; ich wyjaśnienia nie są odczytywane. Dyplomacja miała relacje bez publicznych podpisów tekstowych poza nagłówkiem kraju. Zawartość odczytuje podstawowe nazwy/typy, bez body tooltipów.
- [map_country_public_text.inc](../native/map_country_public_text.inc) rozpoznaje określone wrappery i publiczne nazwy; nie jest czytnikiem ukrytej treści tooltipów. Nie rozbudowywać parsera przez wymyślanie etykiet lub zgadywanie kluczy.
- Mody i DLC: ostrzeżenie zestawu ma ROWLIST w rzeczywistym publicznym TEXT. Obecny reader usuwa wrapper nagłówka; nie dekoduje jego tooltipu. Niepuste źródło problemów+80 nie zostało sklasyfikowane. [Ostrzeżenie](mody-dlc-ostrzezenie-20261006.md), [spójność zestawu](mody-dlc-biezaca-zgodnosc-20261007.md).
- CMM/Faster Universalis: panel i jego tooltipy są tylko zanalizowane skryptowo. Nie dodawać kampanii ani edycji modów jako warunku pierwszej próby tooltipów. [Analiza CMM](ustawienia-modow-cmm-20261007.md).

## Proponowany pierwszy etap

Zacząć od jednego elementu w już dostępnych Ustawieniach lub informacji
o kraju na mapie wyboru kraju. Ustalić, czy treść można uzyskać przez
zweryfikowany formatter/model, czy potrzebne jest rzeczywiste otwarcie
tooltipu. Nie przyjmować, że istniejąca metoda usuwania dostarcza otwieranie.

1. Powiązać wybrany element, źródło podpowiedzi i model; ustalić ABI, warunki i wątek getterów/otwarcia w Ghidrze oraz instrukcjach. Nie aktywować zwykłej akcji elementu w celu uzyskania opisu.
2. Przygotować kontrolowane żądanie z klawiatury, z bieżącą walidacją, na HWND jeśli tego wymaga silnik. Bez syntetycznych kliknięć, przesuwania myszy lub surowego ustawiania flag. Samo zlecenie nie jest potwierdzeniem treści/otwarcia.
3. Odczytać pełny, aktualny dokument z zachowaniem linii, nagłówków i kontekstu wartości; bez powtarzanego „Tekst”, obcinania nazw i zastępowania niewiadomych przypadkowymi liczbami. Rozpoznać zagnieżdżone podpowiedzi/odnośniki zanim dopuści się ich aktywację.
4. Zapewnić powrót do tego samego elementu i obszaru. Zmiana kraju/zakładki/modelu/fokusu lub pauza unieważnia żądanie; nie publikować opisu poprzedniego elementu ani czytać usuniętego widgetu.
5. Dobrać klawisz po sprawdzeniu konfliktów z NVDA; nie zapisywać nieuzgodnionego skrótu jako działającej funkcji. Własny widok tekstu może używać Góra/Dół/Home/End; jego zamknięcie ma zwracać poprzednią pozycję i odczyt.

Sprawdzenie pierwszej funkcji: otwarcie/odczyt bez myszy, kilka fragmentów,
zamknięcie i zachowany wybór; osobno odmowa przy zmianie źródła/modalu/fokusu.
Fixture, pomiar stanu i odsłuch NVDA są odrębnymi dowodami. Nie rozszerzać
automatycznie wyjątku Ustawień na wszystkie popupy lub tooltipy mapy.

Zwykła obsługa nadal wewnątrz EU5; ograniczone sondy diagnostyczne dozwolone.
Prywatne dane konta/formularzy nie trafiają do raportów. Każdy start gry
przez asystenta wymaga świeżej jednorazowej zgody terminalowej bez prefix_rule.
Przed wymianą DLL: zamknięta gra, zgodny EXE/manifest czterech plików i rollback.
Nie reaktywować remapu/capture (SI_INPUT_ACTIONS_ENABLED=0) ani OCR/news.

Przekazanie zmienia tylko dokumentację. Nie uruchomiono gry, nie zmieniono
kodu/DLL/konfiguracji i nie wykonywano testów technicznych.
