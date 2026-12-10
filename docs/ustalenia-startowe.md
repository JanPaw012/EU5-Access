# EU5-access — przekazanie ustaleń

Dokument przygotowany 26 września 2026 na podstawie rozmowy i wcześniejszych odczytów lokalnych. Nie oznacza ponownego sprawdzenia aktualnego stanu instalacji. Kod projektu dostępności nie został jeszcze utworzony.

## Cel i użytkownik

Użytkownik jest niewidomy. Celem jest umożliwienie samodzielnej gry w Europa Universalis V z klawiatury i czytnika NVDA 2026.2 (2026.2.0.57664). Jakość obrazu nie jest priorytetem. Potrzebne są pewne odczyty informacji, przewidywalna nawigacja i potwierdzanie wyniku działań.

Użytkownik korzysta też z Viewpoint. Podejrzewa, że błędne rozpoznanie interfejsu przez OCR spowodowało wybranie wyjścia zamiast ustawień. Log potwierdził uporządkowane zamknięcie z wnętrza gry, ale nie przyczynę kliknięcia.

## Sprzęt i instalacja

- Procesor: AMD Ryzen 7 8845HS; grafika: Radeon 780M; RAM: 32 GB; Windows 11.
- Wersja 1.3.11 dotyczy wcześniejszej instalacji i jej raportu awarii. Wersję aktualnej instalacji Steam trzeba sprawdzić osobno.
- Plik gry: `C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe`.
- Dane użytkownika: `%USERPROFILE%\Documents\Paradox Interactive\Europa Universalis V`.
- Konfiguracja: `pdx_settings.json` w powyższym folderze; dzienniki: podfolder `logs`; raporty awarii: `crashes`.

Przed dalszą pracą sprawdzić bieżącą lokalizację i wersję gry. Nie kopiować plików gry do repozytorium ani ich nie publikować.

## Uruchamianie i wydajność

20 września w sesji Vulkan zapisano `ErrorDeviceLost`, następnie awarię `C0000005`. Potwierdza to błąd obsługi grafiki, ale nie rozstrzyga między sterownikiem, silnikiem i konfiguracją.

Do kolejnych prób użyto parametrów zalecanych przez Paradox. Poniższe polecenie zaktualizowano do obecnej instalacji Steam:

```text
"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe" -dx12 -graphic_preset=very_low
```

Źródło: https://steamcommunity.com/app/3450310/discussions/0/652585529159908400/

Przy aktualizacji dokumentu potwierdzono istnienie pliku wykonywalnego w nowej lokalizacji Steam oraz zachowanie ustawień `quality: very_low`, `setting_framerate_cap: 30` i `vsync: false` w konfiguracji użytkownika. Nie uruchamiano gry. Wybór DirectX 12 należy nadal wymuszać parametrem `-dx12`, ponieważ pole `renderer` nie jest zapisane w tej konfiguracji. Profil `very_low` jest zapisany. Profil wyłącza m.in. teren 3D, cienie, odbicia, cząsteczki i wygładzanie głównego obrazu. Pozostawia próbkowanie portretów x2; nie ustawia rozdzielczości ani limitu FPS.

Następnie zapisano w sekcji `Graphics`:

```json
"setting_framerate_cap": "30",
"vsync": false
```

Wyłączenie vsync jest potrzebne, ponieważ lokalny plik `game/loading_screen/settings_relations.json` wskazuje, że włączenie tej opcji wymusza wyłączenie limitu klatek. Sprawdzono poprawność zapisu konfiguracji. Nie przeprowadzono niezależnego pomiaru potwierdzającego działanie ogranicznika.

W sesji 20 września około 22:49–23:03 dziennik `performance_degradation.log` zawierał:

- Średnie odstępy między klatkami odpowiadające około 28–30 FPS w zarejestrowanych próbkach kampanii.
- Około 11 GB pamięci raportowanej przez grę; około 18 GB wolnego RAM przy starcie.
- Przejście menu–gra około 23 sekund.
- Daty kampanii od 1 kwietnia do 7 maja 1337.
- Pojedyncze przycięcie do około 4,9 sekundy; przyczyna nieustalona.
- Obsłużone polecenie zamknięcia z Windows, bez nowego raportu awarii.

Wniosek: istnieją podstawy do prac nad prototypem na tym komputerze. Nie zmierzono procentowego obciążenia CPU/GPU, maksymalnego tempa symulacji ani wydajności późnej kampanii. Nie znamy czasu pauz. Logi kolejnych sesji mogą nadpisywać wcześniejsze pomiary. Nie interpretować komunikatu o 256–369 MB dedykowanej pamięci jako całej pamięci dostępnej dla zintegrowanej grafiki.

## Punkt odniesienia: CK3-access

Repozytorium: https://github.com/aradix85/CK3-access

Dokumentacja architektury: https://github.com/aradix85/CK3-access/blob/main/ARCHITECTURE.md

Test wstępny: https://github.com/aradix85/CK3-access/blob/main/check_rtti.ps1

Według dokumentacji przeczytanej 26 września jest to projekt badawczy, jeszcze nie gotowy do grania. Odczytuje interfejs z pamięci procesu, łączy dane z plikami GUI i lokalizacji, wykorzystuje DLL oraz narzędzia w Pythonie. Przewiduje mowę i brajl przez oficjalnego klienta sterowania NVDA. Warstwa prezentacji informacji użytkownikowi nie była ukończona.

Nie przeprowadzono pełnego przeglądu kodu, kompilacji ani testów CK3-access. Przed ponownym użyciem kodu sprawdzić aktualną licencję oraz licencje zależności; repozytorium deklarowało MIT.

W `eu5.exe` z wcześniejszej instalacji wykonano wyłącznie odczyt pliku i wyszukiwanie nazw zgodne z zasadą testu autora:

- 55 220 dopasowań nazw typów MSVC RTTI.
- 53 539 unikalnych nazw.
- 395 nazw zawierających `Widget` (nie jest to liczba elementów widocznego interfejsu).
- Obecna nazwa klasy `CPdxGuiWidget`, a także nazwy klas pól tekstowych i przycisków.

To dodatni test wstępny. Nie potwierdza odczytu żywego drzewa interfejsu, zgodności układu pamięci ani możliwości bezpośredniego przeniesienia kodu CK3. Nie uruchamiano EU5 ani nie ładowano DLL w ramach tego sprawdzenia.

## Proponowany pierwszy etap

Odczytać rzeczywiste przyciski menu głównego bez OCR, przekazać ich nazwy do NVDA i umożliwić pewne otwarcie ustawień klawiaturą. Jest to propozycja kolejnego etapu, a nie ukończona funkcja.

Kryteria sukcesu:

1. Prototyp rozpoznaje przyciski aktywnego menu, pomijając elementy niewidoczne lub zasłonięte.
2. Użytkownik może przechodzić między nimi klawiaturą i usłyszeć nazwę oraz stan elementu.
3. Aktywacja ustawień otwiera właściwe okno, a prototyp potwierdza zmianę stanu.
4. Brak danych lub błąd powoduje zrozumiały komunikat zamiast ciszy lub przypadkowego kliknięcia.
5. Użytkownik potwierdza działanie z NVDA 2026.2.

Najpierw sprawdzić aktualną instalację, przejrzeć kod referencyjny i wykonać najmniejszy test odczytu interfejsu. Nie projektować całej dostępności kampanii przed potwierdzeniem tej drogi. Nie zakładać, że sam mod skryptowy wystarczy; może być potrzebny dodatkowy program lub DLL.

## Współpraca i organizacja

- Projekt oznacza osobny folder roboczy otwarty w Codex, z kodem i historią zmian; nie wymaga tworzenia własnego GPT.
- Użytkownik opisuje oczekiwane czynności i ocenia wygodę obsługi. Asystent analizuje pliki, przygotowuje kod, wykonuje dostępne testy i czyta logi.
- Pracować nad jedną sprawdzalną funkcją naraz. Po zmianie podać krótką instrukcję klawiaturową i oczekiwany komunikat.
- Zachowywać działające wersje i możliwość wycofania zmian. Zapisane plany oddzielać od potwierdzonych wyników.
- Preferować dane gry zamiast OCR tam, gdzie jest to wykonalne. Nie utożsamiać znalezienia tekstu z poprawnym rozpoznaniem i aktywowaniem kontrolki.
- Uwzględnić fokus, powtarzanie komunikatów, przerywanie mowy, konflikty skrótów NVDA i potwierdzanie działań o dużych skutkach.
- Nie deklarować pełnej dostępności ani zgodności z NVDA na podstawie samych testów technicznych.
- Zgłoszenie błędu może mieć formę: miejsce w grze, naciśnięty klawisz, usłyszany komunikat, oczekiwany wynik i przybliżona godzina. Diagnozowanie przyczyny nie jest obowiązkiem użytkownika.
- Nie uruchamiać nieprzejrzanych skryptów z repozytorium referencyjnego. Zakres testów wymagających uruchomienia gry uzgadniać w kontekście bieżącego zadania, aby nie zakłócać pracy użytkownika.

## Co utrwalać w nowym projekcie

Ten dokument zachować jako `docs/ustalenia-startowe.md`. Następnie utrzymywać krótki `AGENTS.md` z trwałymi zasadami pracy oraz `STATUS.md` z aktualnie działającymi funkcjami, wynikami testów, znanymi problemami i następnym krokiem. Szczegółowe badania techniczne trzymać w `docs/`. Nie polegać wyłącznie na historii rozmowy.
