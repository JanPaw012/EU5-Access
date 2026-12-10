# Awaria startu29 i poprawny restart użytkownika — 14 października 2026

Po przygotowaniu wspólnych poprawek tooltipów, Zasad i czasu odczytu
[zakładek](zakladki-kraju-szybszy-odczyt-20261014.md)/[liczników](podsumowanie-szybsze-przygotowanie-licznikow-20261014.md)
zainstalowano CoreE64C. Przed wymianą: użytkownik „Zamykam”, świeże zeroEU5,
EXE C0DB i manifest/cztery własne pliki zgodne. Kopia do7FC2:
`build/inprocess-backups/20261014-034708-693/`. Pierwsza próba sandboxowa
odmówiła zapisu przed wymianą; ponowienie poza sandboxem zakończyło się
poprawnie. Nowy Core i manifest zweryfikowane przez updater oraz launcher29.

Start29 po nowej jednorazowej zgodzie, bez prefix_rule: żądanie16:44:46.2138122UTC,
proces od16:44:53.2125330UTC, PID16244/creation134364698932125330.
Launcher i marker są wykorzystane; nie uruchamiać ponownie.
Użytkownik zgłosił zakończenie gry podczas ładowania. Świeży odczyt dałzeroEU5.

## Co ustalono z awarii

Oryginalne pliki pozostały w
`Documents/Paradox Interactive/Europa Universalis V/crashes/Europa Universalis V20261014_164455/`.
Nie kopiowano zrzutu pamięci, ustawień użytkownika ani plików gry do projektu.

[Własny log proxy](../build/reports/failed-start-29-startup-16244.txt):
worker_started16:44:54.804, core_loaded/core_run_begin16:44:57.257–258.
[Własny log Core](../build/reports/failed-start-29-menu-discovery-16244.txt):
core_entry16:44:57.260, core_initialized328ms, root_retry_begin16:44:57.603,
bez rozpoznanego menu, panelu kraju lub testu tooltipu. Użytkownik nie zdążył
sprawdzić nowej funkcji. Przyjęcie LoadLibrary nie zastępuje odczytu modułu.

Raport gry: Abnormal Program Termination, data18:44:57 lokalna,
wersja raportowana1.3.11. Nazwy najbliższych eksportów w stosie nie opisują
rzeczywistych funkcji. Czytnik [PE/exports/pdata](../tools/eu5_crash_bounds_20261014_29.py)
zgodnego EXE wyznaczył między innymi allocation frame290757F:C5, rekurencyjny
reader3763490:81F, wrapper3764040:170, consumer36F6E40:436 i powrót3763BE5.

Celowana Ghidra12.1.4 w istniejącym TEMP: cztery cele complete=true,
raport `startup-abort-20261014-29.txt`. Wskazuje budowanie listy rekordów
plików i alokację podczas rekurencyjnego wyliczania startowego. Fragment
alokacji ma zmienne z niezachowanych rejestrów — nie jest nowym dowodem ABI.
Nie stwierdzono przyczyny odmowy alokacji ani związku z nowymi czytnikami.
Ciała funkcji pozostały wyłącznie w TEMP; metadane PE są odrębnym źródłem.

[Odczyt metadanych dumpa](../tools/Read-EU5CrashMetadata-20261014-29.ps1)
obsługuje brak ExceptionStream w tym zrzucie. Lista modułów nie zawiera
Core; nie interpretujemy tego jako dowodu braku LoadLibrary. Adresy ze
stosów są jedynie kandydatami adresów, a nie odtworzonym call stackiem.
Nie eksportuje payloadów, parametrów formularzy lub surowego zrzutu.
Ostrzeżenie gry o dedykowanym VRAM również nie dowodzi przyczyny awarii.
Późniejszy pomiar Windows miał16 GB wolnego RAM i35 GB wolnego commit;
nie przedstawiamy go jako stanu pamięci w chwili awarii.

## Wycofanie nie nastąpiło; nowa sesja działa

Przygotowano kontrolę powrotu do7FC2: zeroEU5, EXE i cztery pliki zgodne.
Próba sandboxowa nie miała prawa zapisu, a zgoda terminalowa na faktyczną
wymianę została odrzucona. Użytkownik następnie poinformował, że przed
wymianą ponownie sam uruchomił grę i tym razem start nastąpił normalnie.
Pozostawiono E64C. Asystent nie uruchomił drugiej sesji.

14 października17:49:14UTC świeży Read-EU5TooltipEvidence potwierdził
załadowany moduł/pliki CoreE64C i zgodny EXE/manifest, PID30348,
creation134364736034992420. Log tooltipów jeszcze nie istnieje.
Użytkownik potwierdza prawidłowy start; pojedyncza udana sesja nie ustala
przyczyny wcześniejszego przerwania. Nie zmieniano konfiguracji gry.

Nie dodano nowego kodu funkcji po tej awarii ani nie powtarzano ich testów.
Aktualny następny krok: próba Religii podstawowej z Alt+T w tej sesji,
potem zagnieżdżenie/powrót i Zasady. Bieżący stan i oczekiwanie w STATUS.
