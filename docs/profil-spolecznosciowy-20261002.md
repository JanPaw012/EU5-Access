# Profil społecznościowy — 2 października 2026

**Aktualizacja 3 października:** rzeczywisty zapis profilu i powrót menu
z nazwą w Konto zostały potwierdzone przez użytkownika oraz znacznik
sameAPI/phase7/hiddenform/freshmenu. Pierwsza próba zwróciła60 (zajęta
nazwa), Anuluj/menu zadziałały; druga świadoma próba innej nazwy udała się.
Szczegóły i granice: [próba zapisu](proba-zapisu-profilu-20261003.md).
Opis „nietestowanego zapisu” poniżej dotyczy wcześniejszego etapu.

## Zakres i pochodzenie

Użytkownik sam otworzył formularz i polecił pomiar oraz obsługę. Bieżąca
sesja: PID22360, creation134354267453747423, start14:59:05.3747423UTC.
Nie uruchamiano gry przez asystenta. Dokładny EXE ma SHA256
C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF.
Zainstalowany podczas pomiaru Core:68134000F55628237B90DE82AB25A55542F2BF049685BDD6EBD0D04AC3393066.

Odczytowe, ograniczone sondy nie wywołują funkcji gry, nie zapisują pamięci,
nie generują wejścia i nie skanują heapu. Raporty pomijają wartości nazwy,
e-maila i hasła. Materiały: `social-profile-metadata-22360.txt`,
`social-profile-model-open-22360.txt`, `social-profile-model-closed-22360.txt`
w `build/reports/`.

## Pomiar i próba odwrotna

Znane korzenie zawierają33węzły `create_social_profile_window`.
Outerwindow ma jeden innerwindow; ten sam model1464/tag1/vtable650DEE8
jest własnością outerwindow+28, interface650D5C0. Pole `social_editbox`,
tytuł, opis, podpis nazwy, komunikat błędu i footer z Anuluj/Utwórz profil
mają dokładne ścieżki strukturalne. W polskich plikach lokalizacji
potwierdzono publiczne tytuły; dostępność nadal wymaga ich rzeczywistego
odczytu z GUI. Szablon pola przewiduje255znaków.

Użytkownik potwierdził zamknięcie przez Anuluj. Te same obiekty pozostały
podłączone, lecz flags zmieniły się: outer6000→6018, inner24000→24008,
edit4040→4048, Cancel0→8, Create6→E. Aktywny context+110 przestał
wskazywać formularz. Nie wystarcza samo istnienie obiektu ani tekstu.
W obu stanach brak focus/capture i dodatkowych modalnych list, korzenie
stabilne. To jedna sesja, nie dowód wszystkich układów i języków.

## Ghidra i znaczenie operacji

Celowane dekompilacje istniejącego projektu dokładnego EXE potwierdziły
CreateSocialProfileWindow, jego setters, Hide, script wrappers i wynik SDK.
Raporty `login-social-profile-*-ghidra-20261002.txt` oraz własny kontrakt
`login-social-profile-confirmed-api-20261002.json` w `build/reports/`.

- Model+58: PdxString draftu nazwy; SetName2B984D0, GetName6CDCD0.
- Model+70: osobno alokowane ProfileApi wskazywane przez wskaźnik zapisany
  w backend+F10 (nie obiekt inline); model+78: znacznik
  żądania tego formularza. Model+68 jest subscriptionhandle, nie błędem.
- ProfileApi+38:1GetProfile,2CreateProfile,3RenameProfile to stany zajęte;
  +3C to kod błędu. Authphase backend+F28=4 jest osobnym stanem logowania.
- Submit2B98420/wrapper2BA2BE0 prowadzi do2ED08D0. Przy istniejącej
  nazwie SDK następuje RenameProfile; w przeciwnym razie CreateProfile.
  Nie czytamy tej nazwy SDK. Przycisk opisujemy zgodnie z GUI, a przed
  wysłaniem wyraźnie uprzedzamy o możliwej zmianie istniejącej nazwy.
- Create/Rename success rozpoczyna odświeżenie GetProfile. Dopiero
  ProfileApi.phase7 po gotowym ProfileResult i IsSuccess potwierdza
  sukces usługi. Modelcallback2BC4ED0 przy własnym pending+78 i phase7
  wywołuje Hide; po zakończeniu oczekiwania resetuje+78. Samo Hide lub
  auth4 nie dowodzi zapisu profilu.
- Cancel wrapperE32F00 wywołuje wirtualne Hide975650. Destruktor
  2B980A0 nie jest drogą Anuluj. Nie wywołujemy go.
- Buttondata tag0 nie jest bezpośrednim modelem. Ghidra3142B40 wyjaśnia
  dziedziczenie: record+3C=0 każe szukać typu w rodzicach według data+F8,
  a bez niego widget+F0. Pierwszy finalrecord+3C musi wskazywać ten sam
  model1464/tag1. Nie dopuszczamy dynamicznych getterów/tag2 ani innych
  funkcji w callbackach.

## Stan realizacji

Zintegrowano własną listę5pozycji: pole nazwy, opis, komunikat błędu,
Utwórz profil i Anuluj. Wszystka mowa przez prywatny ca_say; nazwa/błąd
nie trafiają do własnych logów. Góra/Dół/Home/End, Enter na polu otwiera
standardowy edytor Windows w DLL, na wątku HWND. Enter zapisuje draft
właściwym setterem; Escape w edytorze anuluje. End→Enter lub Escape
formularza aktywują rzeczywisty Anuluj. Zapis serwerowy wymaga drugiego
Entera w15s na tej samej nazwie/modelu/układzie i świeżych bramkach.
Zmiana wyboru, danych, zauważona utrata fokusu, pauza albo kontekst
unieważnia potwierdzenie. Nie wysłano Create/Rename ani nie wylogowano.

Produkcja wykryła i zatrzymała błędną początkową bramkę API inline.
Istniejąca Ghidra2B96E70/factory2BA2770 oraz instrukcja2B96D64 dowodzą
dereferencji backend+F10. Poprawka zachowuje powtórzoną kontrolę obu
wskaźników. Końcowa sonda `social-profile-production-final-22360.txt`:
built/active/layout/model/snapshot/statusowner/samebackend=1; oba bindingi=1,
manager0, pięć pozostałych list0, jedna onclick, osiem przodków z F8=0,
tylko window dostarcza finalrecord/tag1. Profilphase6/error-1/requested0,
auth4: brak profilu nie jest udanym zapisem. Bez wysłania żądania.

Celowe testy syntetyczne: content/confirmation/expiry113PASS,
binding74PASS po korekcie wskaźnika, transport169PASS. Raporty w
`build/reports/`; wyniki nie dowodzą NVDA ani rzeczywistego zapisu usługi.
Przegląd wykrył możliwość przerwania lokalnego oczekiwania po przedwczesnym
Hide i przerwania ostrożnego komunikatu przez zapowiedź menu; poprawiono
obydwie ścieżki przed instalacją.

## Instalacja i próba z użytkownikiem

Po potwierdzeniu zamykania i faktycznym braku procesu updater ponownie
sprawdził EXE i manifest4. Tylko Core wymieniony na
10E76106ED519B74F1338BD8545585CEDA71109C47E8053124EC7AE12A71A05E.
Kopia6813 i manifestu: `build/inprocess-backups/20261002-173752-724/`.
Końcowy Core z-Werror, transport169PASS po poprawce. Przypięty launcher
CheckOnly PASS bez startu; pozostałe3pliki bez zmian, proxy2s/60s narrow,
bez OCR/news/stałego pomocnika.

Po osobnej jednorazowej terminalowej zgodzie bez prefix_rule wywołano
start21:59:58.5114306UTC 2października. PID1568,
creation134354520002745593, start22:00:00.2745593UTC =00:00lokalnie
**3października**. Brak capture i pomocnika. Użytkownik został poproszony
o odczyt formularza, fikcyjny draft oraz Anuluj, bez żądania serwerowego.
Końcowa ocena tej próby i własny log są opisane poniżej.

**Końcowy wynik próby3października:** użytkownik odpowiedział „Wszystko
zadziałało” na odczyt kilku pozycji, otwarcie edytora i zapis fikcyjnej
nazwy wyłącznie do formularza oraz End→Enter Anuluj z powrotem do menu.
Potwierdza wygodę tej konkretnej obsługi; nie wymagać powtarzania próby.
Własne logi zachowano po odczycie ograniczonym skryptem
`tools/Read-EU5ActivationEvidence.ps1`; można zapamiętać zgodę na ten
konkretny odczyt, nie obejmuje to uruchamiania gry.

Raport `social-profile-activation-1568-20261002-220350.txt`:
otwarcie menuID16/token1 na HWNDthread42068 o22:01:17.435–436UTC;
profil rozpoznany22:01:17.520. EdytorNAME/token2/ID64 wróciłresult10
22:01:38.629, draft potwierdzony38.686. Wiek5906ms tego wyniku zawiera
czas własnego edytora, nie oznacza ominięcia wstępnego limitu transportu.
Cancel/token3/ID68 wykonany na tym samym42068 22:01:45.758–759,
ten sam formularz ukryty i menu potwierdzone45.844, **85ms później**.
W każdym dispatch expected_thread==thread, expired_reason0; brak odmów
i żądania Create/Rename w tej próbie. Log menu-discovery zachowany
osobno; brak pełnego skanu. Nazwa i dane konta nie trafiły do raportów.

Końcowo EU5 PID1568 pozostaje uruchomiona; nie zamykano jej przez
asystenta. Sondy zakończone, brak stałego pomocnika. Dokumentacja
zaktualizowana bez nowych testów/startów. Jeden następny krok: przy
świadomym wyborze użytkownika sprawdzić drugie potwierdzenie zapisu
profilu i wynik usługi; nie wysyłać próbnego tworzenia/zmiany automatycznie.

Szybki wynik7→7 przy początkowejphase7 bez zaobserwowanego własnego
markera/busy jest ostrożnie niepotwierdzony, mimo możliwego zapisu.
Anuluj/Hide zamykają formularz, nie anulują wysłanego już żądania SDK.
Nie testowano rzeczywistego Create/Rename, servererrors i innych języków.
