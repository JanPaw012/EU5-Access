# Źródła i licencje

Pierwsze wersje prototypu były samodzielnymi programami C# opartymi na bibliotekach systemowych .NET Framework i API Windows. Nie dołączają plików gry ani bibliotek CK3-access. Wersja DLL v02 korzysta z oficjalnego NVDA Controller Client opisanego niżej; działanie mowy z EU5 i NVDA 2026.2 wymaga próby użytkownika.

Eksperymentalny pakiet dodatku NVDA 0.1 zawiera tylko własny moduł Python `eu5.py` i manifest. Korzysta z API uruchomionego NVDA, nie zawiera bibliotek Prism, BepInEx ani NVDA Controller Client. Licencja CK3-access pozostaje niżej; kodu CK3 nie kopiowano do dodatku. Prism (MPL 2.0) i BepInEx (LGPL 2.1) są na razie wyłącznie analizowanymi opcjami, bez dołączenia ich kodu lub binariów.

**NVDA Controller Client 2026.2:** oficjalne archiwum [NV Access](https://download.nvaccess.org/releases/2026.2/) zachowano w `build/third_party/nvda_2026.2_controllerClient.zip` wraz z rozpakowaną kopią. Archiwum zawiera `license.txt`, dokumentację, nagłówki i biblioteki dla kilku architektur; EU5 Access ładuje tylko wariant x64 we własnym programie pomocniczym. Zgodnie z [dokumentacją NV Access](https://github.com/nvaccess/nvda/blob/release-2026.2/extras/controllerClient/readme.md) Controller Client podlega LGPL 2.1. Nie modyfikowano tej biblioteki. Prism nie został pobrany.

Algorytm przejścia od RTTI do tablic klas w `src/PeImage.cs` oraz koncepcje rozpoznawania pól ciągów i wzajemnych relacji rodzic–dzieci inspirowane są przejrzanymi fragmentami `tools/ck3/memory.py` i `tools/ck3/derive.py` projektu [CK3-access](https://github.com/aradix85/CK3-access), commit `3c8e6052c88f30d1712c845dd137304c5a48a6a7`. Nie uruchamiano jego skryptów. Dla zachowania atrybucji zamieszczono pełną licencję MIT poniżej.

Lokalny klon w `.reference/CK3-access` służy tylko do przeglądu i jest wyłączony z repozytorium. Licencje ewentualnych dalszych zależności trzeba sprawdzić przed ich wykorzystaniem.

MIT License

Copyright (c) 2026 aradix85

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
