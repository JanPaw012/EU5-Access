# Powrót z Zestawów — odmowa i pomiar 20 października 2026

Poniższy opis 6C7C/BFA0 jest zapisem wcześniejszego pomiaru. Aktualna
instalacja 76DA oraz późniejsze pomiary i celowana Ghidra są opisane w
[raporcie stabilizacji](stabilizacja-lobby-tooltipy-20261020.md#dalsze-rozróżnienie-timeoutu-i-geometrii--20-października).
Nie potwierdzono jeszcze przyczyny pominięcia gałęzi MRW przez picker.

Użytkownik potwierdził odczyt okna Zestawów na6C7C i pusty katalog.
Escape nie zamykał okna; zgłaszał zasłonięcie kontrolki albo brak
potwierdzenia bieżącego okna. Odczyt nazw, wybór i zapis nie były testowane.
Nie tworzyć zestawu dla próby. Odrębne pozostają Escape samych Zasad,
zagnieżdżony tooltip oraz Alt+T w Dyplomacji.

## Sesja i własny log

[Odczyt własnego logu](../build/reports/preset-return-evidence-16276-134369197415506678-6C7C-20261020-20261019-222317-5111842-b3edf6bc8c8a45948bc695405378c67e.txt)
wykonano19 października22:23 UTC, czyli20 października lokalnie.
Odkryto NOWĄ sesję PID16276/creation134369197415506678. Historyczny start47
nie jest jej identyfikacją. EXE1.0/C0DB, manifest4, wszystkie4 własne pliki,
archiwum oraz załadowana6C7C przed i po były zgodne. Bazy: EXE140700125233152,
rozmiar144310272; Core140714753589248, rozmiar9732096. Nie uruchamiano gry.

Open token5/id118 miał dispatch7. Wszystkie15 Close token6..20/id118
odmówiły ACT_OCCLUDED=3/native_rejection5: root Pick nie zwrócił exact Close.
WątekHWND17676 był poprawny, wiek15–46ms, expired_reason0. Odmowa poprzedza
Mode i dispatch; wartości UINT_MAX czasów oznaczają etap niewykonany.
Źródło, binder i preflight drzewa przeszły. Log nie zawiera zwróconego
widgetu, punktu lub prostokąta; nie wskazuje konkretnego zasłonięcia.
Drugi komunikat pochodzi z wcześniejszego odczytu kontrolera, nie z Pick.

Reader własnego logu: `tools/Read-EU5PresetReturnEvidence-20261020.ps1`,
SHA256 `5BE04AB22DE8F831AA98391EB9D752004B9C0355407DBF06B41E5AEE6129BDA1`.
Nie czyta pamięci gry, tekstu mowy ani menu-discovery; kopiuje wyłącznie
ograniczony własny log aktywacji do nowego pliku GUID/NoClobber.

## Bounded RPM Return V1

[Raport](../build/reports/rules-preset-return-16276-134369197415506678-6C7C-20261020-20261019-223053-8225312-eee54b87f9924fbeb4fabfe004185d36.txt),
19 października22:30 UTC (20 lokalnie), jeden przebieg po niezależnych
review i AST3 skryptów. C Werror, exit0; pełna closure172 wejścia,
EXE/manifest4/pliki4/archive/moduły i source/helper przed i po PASS.
Sonda trwała360ms:28958 RPM,313802B, trzy cykle; limit15s/3MRPM/96MiB
nie został osiągnięty. Nie czytała installedCore, PDB, nazw, podpisu okna,
draftu ani payloadu edytora; zero nativecalls, wejścia i target writes.

| Cykl | Wynik |
| --- | --- |
| 0 | Bootstrap i pełne źródło gotowe; NAV_BACK odmówił stage4/BUSY/reason5. |
| 1 | Źródło4088µs, rzeczywisty NAV_BACK4080µs, metadata6482µs; pełne sourcepair i final2. |
| 2 | Bootstrap odmówił stage4/BUSY/reason5. |

Stage4 przy jawnie ustawionym `mgr_view_busy` wynika z context+168 bit8
w `mgr_view_sample`, czyli aktualizacji GUI. Nie stanowi utraty tożsamości.
Powrót w tym helperze pomija cały tekst; pusty katalog i indeks modelu
przeszły. Pomiar nie odtwarza historycznej intencji300ms, resident ticketu
ani fokusu gry: ma jawny diagnostyczny foreground stub i helper-local owner1.

W spójnym cyklu Close ma binder/enabled/modal/surface/target-path=1,
brak potomków; liczniki kontekstu i capture są zerowe, focus118/120 puste.
Ścieżka8 węzłów jest wzajemna aż do właściwego root. Close26×26,
raw120=(364,10), mody151/152=12/12; material slot30=32BDEC0.
Okno Zestawów raw120=(-400,0),400×592, pod panelem430 szerokości;
okno Zasad raw120=(1703.33,0),430×1200, mody12/12. To surowe pola,
**nie wynik NativeRect i nie dowód clippingu**. Etykiety sondy `scale_x/y`
oznaczają parę raw118/raw11C, nie skalę osi: w tym transformie są to
skala lokalna i odziedziczony mnożnik wymiarów. Alpha jest osobno110/114.

Istniejąca Ghidra i instrukcje30DE7A0,30DC300,30DC420,30DC670 oraz30EA0C0
wiążą point-test z anchor, skalami, stanem canvas, maską i materiałem.
Flaga D8&20000 pozwala przeglądać dzieci poza trafieniem w sam bounds rodzica;
dotyczy obserwowanych okien i kontenerów. Sam ujemny raw_x nie dowodzi błędu.
Canvas/TNC nie dowodzi trafienia w materiał. Nie zmieniono Pick, Mode,
widoczności, modalności ani warunków aktywacji.

Źródło sondy: [rules_preset_return_probe_20261020.c](../native/rules_preset_return_probe_20261020.c),
SHA256 `2FD412387EE4A9E4296BA5F359047CC60988EDF3BAE2CFA8AEAAA11F24BA52EE`.
Binary `4604DDD5F49340634F9A574807FB65D4A92B87841DB5B5E4E8A98A0955CF2344`;
metadata `build/EU5AccessRulesPresetReturnProbe-20261020.exe.build.json`.
Zapisany raport i helper zachowują dowód tego przebiegu; nie ponawiać
zamrożonego readera po późniejszych zmianach źródeł produkcji.

## Przygotowana BFA0 i następny krok

[BFA0](../build/reports/preset-return-access-artifact-BFA09C0DB5AE-20261020.md)
zbudowano 19 października, 22:41 UTC (20 lokalnie): Core Werror i cztery
testy, 2235 sprawdzeń PASS. Niezależny przegląd źródeł i artefaktów PASS:
408 hashów przed/po/obecnie, closure 182, 399 pozostałych bazowych C/H/INC
bez zmian. Pierwszy build odmówił przed testami na kolejności deklaracji;
czysty forwarder przy aktorze zachowuje dokładną rodzinę MRW. Fixture
aktora jest identyczna z bazą. Nie ponawiać sprawdzeń po dokumentacji.

Kontroler przechowuje nieukończony odczyt tylko po jawnym BUSY, do końca
pierwotnych 300 ms; pełny świeży reader/final2 nadal jest obowiązkowy.
Nowy klawisz zastępuje intencję, utrata źródła/pozycji/właściciela/fokusu,
pauza/generacja i termin ją anulują. Pin jest czyszczony przed jedną próbą
requestu, która wymaga nadal oryginalnego last_input_tick. Request, odmowa
Pick, dispatch i ACK nie są odtwarzane. Worker czeka 10 ms tylko przy
ważnym oczekującym odczycie, bez odnawiania input lease.

Diagnostyka kopiuje target/root oraz screen/point/local przed jednym
istniejącym root Pick, a wynik dopiero po jego powrocie. Nie dereferencjonuje
zwróconego wskaźnika, nie czyta gry i nie dodaje nativecall. Suffix trafia
do tej samej linii menu_validation, bez zwiększenia zużycia limitu linii.
Surowe IEEE32 zachowują geometrię bez zależności od lokalizacji. Maksimum
aktualnych formatów: reason 376 znaków, cały wiersz z CRLF 641, z NUL 642
przy pojemności 768. Limit pełnego prefixu sprawdzono statycznie; fixture
wykonuje rzeczywisty formatter suffixu i jego granice bufora.

BFA0 jest niezainstalowana; 6C7C pozostaje w grze. Natywne trafienie nadal
wymaga nowego dowodu. Użytkownik 20 października potwierdził awaryjny powrót
z zablokowanych Zestawów przez Ctrl+Shift+F12 → Escape → Ctrl+Shift+F12.
Wyjście z samych Zasad nadal było niestabilne. Nie ponawiać udanego powrotu
awaryjnego; to ocena NVDA obecnej6C7C, bez nowego pomiaru procesu lub testów.
Następna jest próba Dyplomacji na obecnej wersji przed restartem.
To nie jest próba poprawki BFA0. Przyszła wymiana wymaga zwykłego zamknięcia,
świeżego guardu i backupu; przyszły start nowej jednorazowej zgody.
