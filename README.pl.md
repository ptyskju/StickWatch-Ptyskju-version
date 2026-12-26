![StickWatch Ptyskju version, oprogramowanie zegarka dla M5Stack StickS3](docs/img/banner.jpg)

# StickWatch Ptyskju version

Smartwatch na **M5Stack StickS3**, noszony poziomo na nadgarstku. Jedenaście tarcz, dziewięć motywów kolorystycznych, ruchome tła, defensywne narzędzia Wi-Fi i Bluetooth, pilot do telewizora i nie tylko. Po polsku, angielsku i niderlandzku.

[English](README.md) · [Nederlands](README.nl.md)

![Jedenaście tarcz](docs/img/faces.gif)

![Ruchome tła](docs/img/motion.gif)

## Różnice względem głównego projektu

W porównaniu ze [StickWatch autorstwa Badwordz](https://github.com/Badwordz/StickWatch) 1.1.0:

| | Główny projekt | Ta wersja |
|---|---|---|
| **Ustawienia** | Na zegarku i kilka na stronie parowania | Także w przeglądarce, przez Wi-Fi zegarka lub Twoje własne |
| **Menu i tarcze** | Zawsze wszystko | Wyłączasz funkcje i tarcze, których nie używasz |
| **Pomodoro** | Brak | Minutnik pracy i przerw z trzema opcjami, które zmieniasz w przeglądarce |
| **Kości** | Brak | Jedna lub dwie kości, moneta albo liczba od 1 do 100 |
| **Przyciski** | Jeden stały układ | Dwa układy: `default`, jak w głównym projekcie, i `ptyskju-variation` |
| **Strona parowania** | Pyta też o budzik, cel kroków, język, zegar i położenie | Pyta tylko o sieć, reszta jest na stronie ustawień |
| **Tarcze i motywy** | Dziewięć tarcz, osiem motywów | Dwie dodatkowe tarcze, Podwójna konsola i Systemy, oraz motyw LCARS dla wszystkich tarcz, które używają motywu |
| **Budowanie oprogramowania** | Ręcznie | Przez GitHub Actions, które publikują też stronę instalacyjną |

## Instalacja
Otwórz **https://ptyskju.github.io/StickWatch-Ptyskju-version/** w Chrome lub Edge na komputerze, wybierz wersję i naciśnij Install. Taka aktualizacja zachowuje ustawienia, o ile nie zaznaczysz „erase device”.

| Wersja | Sterowanie telewizorem w menu |
|---|---|
| **Google TV** | Pełny pilot przez Bluetooth, do Google TV i Android TV |
| **Chromecast** | [Start, pauza, przewijanie i zatrzymanie](#chromecast) przez Wi-Fi, do każdego Chromecasta |

Reszta jest taka sama, łącznie z Podczerwienią. Aby zmienić wersję, zainstaluj drugą bez zaznaczania „erase device”: ustawienia zostaną.

GitHub Action buduje stronę przy każdym scaleniu z `main` albo ręcznie przez **Actions, Firmware, Run workflow**. Zobacz [Builds and releases](README.md#builds-and-releases).

To fork projektu [StickWatch autorstwa Badwordz](https://github.com/Badwordz/StickWatch).

Instalacja zastępuje oprogramowanie na StickS3. Fabryczne przywrócisz na stronie M5Stack, [burner.m5stack.com](https://burner.m5stack.com/).

Komputer nie widzi StickS3? Przy układzie `ptyskju-variation` podłącz zegarek kablem USB, wybudź go przyciskiem KEY1 lub włącz i spróbuj ponownie. Ten układ blokuje tryb pobierania uruchamiany przyciskiem. Według M5Stack blokada znika dopiero, gdy układ zasilania całkiem straci prąd, więc nie pomoże wybranie `default` ani instalacja innego oprogramowania. W pozostałych przypadkach przytrzymaj boczny przycisk zasilania, aż zacznie migać zielona dioda: około 2 sekund. Działa to, gdy zegarek jest wyłączony lub uśpiony. Jeśli po instalacji ekran pozostaje czarny, naciśnij raz krótko przycisk zasilania.

## Pierwsze uruchomienie
1. Zeskanuj telefonem kod QR z zegarka.
2. Na stronie, która się otworzy, wybierz swoją sieć Wi-Fi i wpisz hasło.
3. Zegarek ustawi czas. Strefę czasową, zegar 12- lub 24-godzinny, język i przybliżone położenie pobiera z telefonu.

Język zmienisz później w **Ustawienia, Język**. Jeśli zegarek działa teraz po angielsku, to **Settings, Language**, a po niderlandzku **Instellingen, Taal**.

## Ustawienia w przeglądarce

![Strona ustawień: motywy, tarcze i aplikacje, każda z podglądem](docs/img/settings-page.webp)

Na zegarku otwórz **Ustawienia, Połącz z Wi-Fi** i zeskanuj kod QR. Na górze strony dotknij **Ustawienia** (albo przejdź do `http://192.168.4.1/settings`).

- Jest tam wszystko z menu ustawień, a do tego tarcza, godzina i dni budzika, cel kroków oraz położenie do obliczania wschodu i zachodu słońca. Zmiany działają od razu.
- **Wygląd:** strona i wszystkie podglądy przyjmują kolory wybranego motywu.
- **Tarcze:** dotknij obrazka, aby od razu pokazać tę tarczę. Wyłączoną tarczę zegarek pomija przy przełączaniu. Co najmniej jedna zawsze zostaje włączona.
- **Aplikacje:** wyłącz funkcje, których nie używasz. Znikną z menu na zegarku; same Ustawienia zostają zawsze. Ustawienia danej aplikacji są tuż pod nią: marka TV, cel kroków, trzy opcje Pomodoro i kontrola trackerów w tle, która działa dalej także po wyłączeniu aplikacji Trackery.
- **Podglądy** pobiera z GitHub Pages tego projektu telefon lub komputer, nie zegarek. Bez internetu, a tak zwykle jest w sieci Wi-Fi samego zegarka, widzisz proste obrazki w kolorach motywu. Reszta działa normalnie.
- Strona działa, dopóki na zegarku jest otwarty ekran parowania. Zamyka się on 5 minut po ostatniej zmianie.

**Przez własne Wi-Fi:** gdy zegarek jest już połączony z siecią, przejdź do **Ustawienia, Web** i naciśnij KEY1. W wierszu pojawi się adres IP zegarka; wpisz go w przeglądarce na urządzeniu w tej samej sieci. Możesz wrócić do zegara i oglądać zmiany na żywo. Aby wyłączyć stronę, naciśnij KEY1 na tym wierszu jeszcze raz.

- Strona wyłącza się sama 5 minut po ostatnim otwarciu lub zmianie oraz gdy otworzysz funkcję, która potrzebuje radia, np. Skan Wi-Fi. Przez ten czas zegarek nie zasypia, co zużywa baterię.
- Nie ma hasła: dopóki strona jest włączona, każdy w Twojej sieci Wi-Fi może zmienić ustawienia. Zapisanych sieci i haseł nie da się tam zobaczyć ani zmienić.

## Przyciski
KEY1 to duży przycisk z przodu. Gdy trzymasz StickS3 pionowo, KEY2 jest po prawej, a przycisk zasilania po lewej. Układ wybierasz w **Ustawienia, Przyciski** albo na stronie ustawień, gdzie rysunek pokazuje, co robi każdy przycisk. W obu układach **przytrzymanie KEY2** wraca z każdego innego ekranu do zegara, chyba że wybierzesz skrót.

**Skrót:** w obu układach **przytrzymanie KEY2** może otwierać z dowolnego ekranu wybraną aplikację. Przytrzymaj ponownie w tej aplikacji, aby wrócić do zegara. Możesz też wybrać **Zegar**: wtedy zawsze wracasz prosto do zegara. Skrót ustawiasz na stronie ustawień w części **Przyciski**; zegarek pokazuje tylko bieżący wybór, w **Ustawienia, Skrót**. Może to być także aplikacja wyłączona w menu.

**`ptyskju-variation`**
- **KEY1** wybiera, przełącza, uruchamia i zatrzymuje, a na zegarze otwiera menu. Przytrzymanie nic nie robi.
- **KEY2** przechodzi do następnej tarczy, pozycji menu, ustawienia lub opcji. Memo: odtwarzanie. Stoper: okrążenie lub zerowanie. Minutnik i Pomodoro: inny czas, gdy odliczanie stoi. Kości: następna opcja. Trackery: ignorowanie trackera.
- **Przycisk zasilania** cofa o jeden ekran. Przytrzymaj go 3 sekundy i puść, aby wyłączyć zegarek.

**`default`** działa jak główny projekt. Przycisk zasilania restartuje wtedy zegarek, dwa naciśnięcia go wyłączają, a przytrzymanie przez 2 sekundy uruchamia tryb pobierania.

| Gdzie | KEY1 | Przytrzymaj KEY1 | KEY2 |
|---|---|---|---|
| Zegar | menu | następny motyw | następna tarcza (przytrzymaj: skrót, a bez skrótu inny styl cyfr) |
| Menu | otwórz | otwórz | następna pozycja |
| Listy | następny wiersz | szczegóły (Wi-Fi) | wstecz |
| Podczerwień | wyślij | wstecz | następna funkcja |
| Google TV | wyślij | wstecz (bez połączenia: sparuj ponownie) | następna funkcja |
| Chromecast | wyślij, wybierz urządzenie | wstecz | następna funkcja, następne urządzenie |
| Nauka przycisku | następny przycisk | następny przycisk | wstecz |
| Memo | nagraj / stop | odtwórz | wstecz |
| Stoper | start / stop | okrążenie / wyzeruj | wstecz |
| Minutnik | start / pauza | inny czas | wstecz |
| Pomodoro | start / stop | następna opcja | wstecz |
| Kości | rzuć | następna opcja | wstecz |
| Trackery | szukaj | ignoruj tracker | wstecz |
| Ustawienia | zmień | wstecz | następne |

**Przycisk zasilania w `ptyskju-variation`:** przytrzymanie nigdy nie uruchamia trybu pobierania, także gdy zegarek śpi lub jest wyłączony; instalator w przeglądarce robi to sam przez USB. Gdy zegarek śpi (ekran wyłączony), naciśnięcie tego przycisku w obu układach go restartuje; trwające Pomodoro działa dalej. Szybciej wybudzisz go przyciskiem KEY1 lub KEY2. Jeśli układ zasilania ma oprogramowanie starsze niż 6 (na dole strony ustawień, `PM1 hardware.firmware`), zegarek wyłącza nie przytrzymanie, lecz **dwukrotne naciśnięcie**.

## Chromecast
![Ekran Chromecast](docs/img/chromecast.png)

Tylko w wersji Chromecast. Steruje przez Wi-Fi tym, co jest przesyłane, niezależnie od telefonu lub aplikacji, z której to uruchomiono: start/pauza, 10 sekund wstecz, 30 sekund naprzód i zakończenie castingu. Ostatni przycisk wybiera inne urządzenie.

- Zegarek musi być połączony z tą samą siecią Wi-Fi co Chromecast.
- Z jedynym urządzeniem łączy się sam. Jeśli jest ich więcej, wybierasz jedno; następnym razem zegarek od razu połączy się z nim.
- Szary przycisk jest chwilowo niedostępny: nic nie jest odtwarzane albo aplikacja na to nie pozwala. Przewijanie nie działa przy większości transmisji na żywo.
- **Zakończ casting** zamyka aplikację na Chromecaście.
- Pierwsze połączenie trwa kilka sekund. Potem zegarek pamięta router i Chromecasta i nie musi ich już szukać.
- Po 45 sekundach bez naciśnięcia przycisku ekran gaśnie, ale połączenie trwa do 10 minut od ostatniego naciśnięcia, także po powrocie do zegara. Naciśnij przycisk lub obróć nadgarstek, aby kontynuować. Zużywa to więcej baterii. Ekrany, które potrzebują radia, np. Skan Wi-Fi, przerywają połączenie.
- Przez godzinę od użycia połączonego Chromecasta zegarek łączy się z nim zawczasu, gdy go wybudzisz. Nieudana próba nie uruchamia tej godziny, a jeśli łączenie zawczasu się nie powiedzie, ustaje do następnego użycia Chromecasta.
- Gdy zegarek jest połączony, w lewym górnym rogu menu widać małą ikonę Chromecasta.
- Poniżej 15% baterii zegarek nie utrzymuje połączenia i nie łączy się zawczasu.
- Przetestowano na prawdziwym Chromecaście.

## Pomodoro
![Minutnik Pomodoro](docs/img/pomodoro-timeline.png)

- **KEY1** uruchamia i zatrzymuje. Po zatrzymaniu odliczanie rusza od tego samego miejsca.
- **Przytrzymanie KEY1** (`ptyskju-variation`: **KEY2**, gdy odliczanie stoi) wybiera następną opcję: 25/5, 50/10 lub 90/15 minut pracy i przerwy. Czas zaczyna się wtedy od nowa.
- **KEY2** (`ptyskju-variation`: przycisk zasilania) wraca do menu.
- Przerwa zaczyna się sama. Po przerwie zegarek czeka na KEY1. Pasek pokazuje po lewej pracę, a po prawej przerwę.
- Trzy opcje zmienisz na stronie ustawień w części **Aplikacje**, Pomodoro: od 1 do 99 minut.

## Kości
![Kości, dwie sztuki](docs/img/dice.png)

- **KEY1** rzuca. Wynik jest jasny; podczas rzutu i przed pierwszym rzutem jest przygaszony.
- **Przytrzymanie KEY1** (`ptyskju-variation`: **KEY2**) wybiera następną opcję: jedna kość, dwie kości, moneta (O to orzeł, R to reszka) lub liczba od 1 do 100.
- Zegarek pamięta opcję i ostatni wynik do restartu lub wyłączenia.

## Wygląd
- **Motyw** i **Cyfry** wybierasz w Ustawieniach albo przytrzymując przycisk na zegarze. Motyw koloruje też menu i wszystkie aplikacje. Nixie i Horyzont zachowują własne kolory.
- **LCARS:** tarcze Podwójna konsola i Systemy przypominają panele ze Star Treka. Działają z każdym motywem; motyw LCARS nadaje im kolory z serialu.
- **Słowa:** podaje czas tak, jak się go mówi, np. „za pięć wpół do piątej”, z dokładnością do pięciu minut. Kropki po prawej liczą minuty pomiędzy.
- **Tło:** Gwiazdy, Fale, Śnieg, Deszcz kodu lub Zorza, na tarczach Obrotomierz, Cyfrowa, Pierścienie i Słowa.
- **Animacja** działa tylko przy włączonym ekranie i zużywa nieco więcej baterii. Możesz ją wyłączyć albo zezwolić na nią tylko przy ładowaniu. Poniżej 20% zatrzymuje się sama.
- **Czerwień nocą** zmienia ekran na czerwony od 23 do 7. Jeśli w nocy wybierzesz inny motyw, wyłączy się do następnej nocy.

## Noszenie
- Dioda podczerwieni świeci Ci w rękę? Odwróć StickS3 w uchwycie i przestaw **Obrót ekranu**. Budzenie gestem obraca się razem z nim i działa tylko wtedy, gdy obraz jest ustawiony prosto.
- **Budzenie gestem** ma trzy poziomy: normalne, czułe i maks. (domyślny). Gdy włączony jest Tryb nocny, w nocy nie działa. Wybierz niższy poziom, jeśli zegarek włącza się zbyt często.
- **Kroki** są liczone od około 8 kroków z rzędu, także gdy zegarek śpi.

## Podczerwień
- Przetestowano z telewizorem Samsung UE47ES7200 i telewizorem LG. Pozostałe marki używają znanych kodów, ale nie zostały jeszcze sprawdzone.
- Zmiana marki TV (w Ustawieniach) od razu wysyła kod włączania/wyłączania tej marki. Jeśli telewizor zareaguje, to właściwa marka.
- Skieruj na telewizor stronę z diodą podczerwieni (tę, na której widać światło).
- Nauka: trzymaj pilota w odległości około 30 cm i naciśnij krótko. Przy Samsungu, LG i większości innych marek wystarczy raz, przy pozostałych dwa razy.
- Nauka: zielona kropka przy przycisku oznacza, że używany jest Twój własny kod.
- Przystawka Google TV nie ma podczerwieni: użyj wersji Google TV (Bluetooth).

## Licencja
MIT, zobacz [LICENSE](LICENSE). Czcionki i biblioteki mają własne licencje, zobacz [THIRD_PARTY.md](THIRD_PARTY.md).
