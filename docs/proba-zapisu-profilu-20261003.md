# Próba zapisu profilu społecznościowego — 3 października 2026

## Zakres i pochodzenie

Na zlecenie użytkownika sprawdzamy rzeczywisty zapis profilu oraz menu po
wyniku usługi. Ta sama sesja EU5 PID1568, creation134354520002745593,
Core10E76106ED519B74F1338BD8545585CEDA71109C47E8053124EC7AE12A71A05E.
Start tej sesji miał osobną jednorazową zgodę terminalową; w tym etapie
nie uruchamiano gry ani nie wymieniano DLL. Użytkownik wybiera nazwę
we własnym edytorze i świadomie potwierdza zapis drugim Enterem.
Asystent nie czyta wartości nazwy, nie wysyła żądań SDK i nie ponawia ich
automatycznie. Utwórz profil może również zmienić istniejącą nazwę.

Własne logi odczytano ograniczonym `tools/Read-EU5ActivationEvidence.ps1`.
Sonda produkcyjna po błędzie odczytała tylko metadane modelu, stan API,
bramki GUI i bindingi. Bez wartości pola nazwy, danych konta, obrazu/OCR
i pomocnika działającego w tle.

## Pierwsza próba — zajęta nazwa

Ocena użytkownika: po Utwórz profil gra podała dokładnie
„PDX SDK Error 60”. Nie potwierdzono sukcesu zapisu.

Własny log `build/reports/social-profile-activation-1568-20261002-221548.txt`:

- Otwarcie ID16/token4: 22:08:54.133UTC 2 października, rozpoznanie
  formularza 54.222. Lokalnie jest już 3 października.
- Edycja ID64/token5, potwierdzony draft 22:09:00.967UTC. To zapis
  do formularza, nie wynik serwerowy.
- Jeden dispatch rzeczywistego Utwórz profil ID67/token6:
  22:09:14.970UTC, thread42068==HWNDthread, wiek15ms,
  expired_reason0/result7. Stan zajętego API zaobserwowany 15.050.
  Brak automatycznego ponowienia i brak znacznika sukcesu.

Sonda `build/reports/social-profile-server-error-1568-20261003.txt`:
ProfileApi.phase5/error60/requested0, authphase4, to samo API wskazywane
przez model+70 i backend+F10. Formularz nadal otwarty, error widoczny,
active/layout/model/snapshot/statusowner/same_model/same_backend oraz oba
bindingi=1. Utwórz i Anuluj ponownie aktywne. To błąd wyniku usługi,
nie odmowa wywołania przez warstwę dostępności. Authphase4 nie jest
potwierdzeniem zapisu profilu.

Celowana Ghidra i instrukcje zgodnego EXE: GetError2B984F0 odczytuje
kod API+3C; 2BA1960 generuje klucz `PDX_SDK_ERROR_%d`, który trafia
do lokalizacji357C660. Nie ma osobnej gałęzi mapującej60 na nazwany błąd.
Lokalny plik angielski
`jomini/main_menu/localization/pdx_account/pdx_account_l_english.yml`,
linia83, wiąże klucz60 z nazwą zajętą przez inne konto. Polski plik
nie zawiera klucza60; wyjaśnia to potrzebę sprawdzenia znaczenia
ogólnego komunikatu, bez zgadywania na podstawie samego numeru.
Pełne pochodzenie: własny raport
`build/reports/social-profile-error60-analysis-20261003.md`.
Nie zmieniano lokalizacji gry ani tekstu odczytywanego przez DLL.

## Powrót po błędzie

Użytkownik: „Formularz zamknięty, menu jest czytane, konto to nadal e-mail”.
End→Enter aktywował rzeczywiste Anuluj. Log token7/ID68:
22:12:16.317UTC, thread42068==HWNDthread, wiek32ms,
expired_reason0/result7; ten sam formularz ukryty i świeże menu
potwierdzone16.399, **82ms później**. Nazwy ani e-maila nie zapisano.
Brak pełnego skanu w zachowanym logu tej sesji.

## Druga próba — zapis i menu potwierdzone

Po ustaleniu znaczenia60 użytkownik sam wybrał inną docelową nazwę
i świadomie potwierdził jedno nowe żądanie drugim Enterem.
Ocena użytkownika: **„Zapis się powiódł, dostępne menu powróciło,
konto czyta wybraną nazwę”**. Potwierdza wynik serwera i rzeczywisty
odczyt zmienionej informacji Konto w tej konkretnej sesji.

Końcowy własny log
`build/reports/social-profile-activation-1568-20261002-221809.txt`:

- Otwarcie ID16/token8 o22:16:02.773UTC, formularz rozpoznany02.862.
- Edytor ID64/token9, draft potwierdzony22:16:10.617UTC.
- Jeden dispatch Utwórz profil ID67/token10 o22:16:17.575UTC,
  thread42068==HWNDthread, wiek16ms/result7/expired_reason0.
- Własne oczekiwanie: `social_profile_api_busy` o17.663.
- `social_profile_server_success_menu_recognized` o18.199:
  **624ms po dispatch**. Znacznik wymaga tego samego modelu/API,
  własnego żądania, ProfileApi.phase7, ukrycia tego samego formularza
  oraz świeżego menu. Wcześniejszy stan5 i zaobserwowane busy
  odróżniają ten wynik od starej phase7. Nie wystarczyłoby samo auth4.

Nazwa nie została odczytana przez sondę ani zapisana we własnych logach.
Jej odczyt w menu użytkownik potwierdził odsłuchowo; nie pobierano pełnego
adresu ani nazwy ze schowanego SDK. Znacznik logu dowodzi wykonania
kontroli kodu, a odpowiedź użytkownika potwierdza działający interfejs.

## Stan końcowy i ograniczenia

Zlecona próba jest zakończona: błąd zajętej nazwy, Anuluj po błędzie,
nowy świadomy zapis, zamknięcie formularza, menu oraz Konto z nazwą
mają dowody tej sesji. Nie wykonano ponowienia przez asystenta,
wylogowania ani kolejnej zmiany profilu. Nie rozstrzygamy samej gałęzi
CreateProfile/RenameProfile na podstawie podpisu przycisku; nie czytamy
SDKName, a obsługa celowo dopuszcza oba rzeczywiste warianty.
Inne kody błędów, konta i języki oraz timeout nie mają nowej próby żywej.

Kod i zainstalowany Core10E nie zostały zmienione. Bez nowych testów
syntetycznych, kompilacji, instalacji ani startu EU5; sondy/Ghidra
zakończone, gra nadal działa. Dokumentacja zaktualizowana bez testów.
Nie powtarzać tej udanej próby dla samego potwierdzenia.
