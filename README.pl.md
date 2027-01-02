<picture>
  <source media="(max-width: 600px)" srcset="docs/img/banner-phone.png">
  <img src="docs/img/banner.png" alt="StickDesk, gadżet na biurko dla M5Stack StickS3">
</picture>

# StickDesk

Otwarte oprogramowanie, które zmienia **M5Stack StickS3** w mały gadżet na biurko: zegar, stację pogody, minutnik Pomodoro i pilota do telewizora na jednym ekranie 1,14 cala. Działa w pionie i w poziomie, a magnetyczny tył trzyma się wszystkiego, co stalowe. Po polsku, angielsku i niderlandzku.

[English](README.md) · [Nederlands](README.nl.md)

![Dwanaście tarcz w pionie](docs/img/faces-upright.png)

**Skąd się wziął:** StickDesk zaczął się jako fork projektu [StickWatch autorstwa Badwordz](https://github.com/Badwordz/StickWatch). Tamten projekt był pierwszy i stamtąd pochodzi duża część tego kodu. StickWatch zmienia to samo StickS3 w smartwatch. Jeśli chcesz nosić je na ręce, zajrzyj tam.

![Ruchome tła](docs/img/motion.gif)

## Instalacja
Otwórz **https://ptyskju.github.io/StickDesk/** w Chrome na Androidzie albo w Chrome lub Edge na komputerze i naciśnij Install. Taka aktualizacja zachowuje ustawienia, o ile nie zaznaczysz „erase device”.

Oprócz Podczerwieni w menu są dwa piloty do telewizora: **Google TV** przez Bluetooth, do Google TV i Android TV, oraz [Chromecast](#chromecast) przez Wi-Fi. Działają na zmianę: otwarcie Google TV kończy połączenie z Chromecastem.

GitHub Action buduje stronę przy każdym scaleniu z `main` albo ręcznie przez **Actions, Firmware, Run workflow**. Zobacz [Builds and releases](BUILDING.md#builds-and-releases).

Instalacja zastępuje oprogramowanie na StickS3. Fabryczne przywrócisz na stronie M5Stack, [burner.m5stack.com](https://burner.m5stack.com/).

Komputer nie widzi StickS3? Przy układach `default` i `launcher` podłącz StickDesk kablem USB, wybudź go przyciskiem KEY1 lub włącz i spróbuj ponownie. Te układy blokują tryb pobierania uruchamiany przyciskiem. Według M5Stack blokada znika dopiero, gdy układ zasilania całkiem straci prąd, więc nie pomoże wybranie `classic` ani instalacja innego oprogramowania. W pozostałych przypadkach przytrzymaj boczny przycisk zasilania, aż zacznie migać zielona dioda: około 2 sekund. Działa to, gdy StickDesk jest wyłączony lub uśpiony. Po takiej instalacji ekran pozostaje czarny: naciśnij raz krótko przycisk zasilania. Układ pozostaje w trybie pobierania do pełnego restartu, a restart, który strona instalacyjna wykonuje przez USB, to za mało.

### Instalacja przez Launcher
[Launcher](https://github.com/bmorcelli/Launcher) autorstwa bmorcelli pozwala trzymać na jednym StickS3 kilka programów i wybierać je przy starcie. Instalacja i aktualizacja StickDesk tą drogą działa na prawdziwym StickS3. Notatek głosowych jeszcze z nim nie sprawdzono.

1. Wgraj Launcher na StickS3 z jego [strony instalacyjnej](https://bmorcelli.github.io/Launcher/). To usuwa StickDesk i jego ustawienia.
2. W Launcherze otwórz **CFG** i odznacz **DeepSleep starts Launcher**. Inaczej Launcher pojawi się przy każdym wybudzeniu StickDesk, a działające minutniki przepadną.
3. Otwórz **WUI** (WebUI) i wybierz **my Network** albo **AP mode**. Przejdź pod adres widoczny na ekranie i zaloguj się; jeśli nic nie zmieniano, to `admin` z hasłem `launcher`. W części **Partitions** naciśnij **+ SPIFFS**, wpisz etykietę `spiffs` i rozmiar `1536`, a potem naciśnij **Apply Changes**. Tam zapisują się notatki głosowe.
4. Po restarcie otwórz WebUI ponownie i wybierz **OTA**. Wskaż plik pobrany przyciskiem **Download .bin** ze [strony instalacyjnej](https://ptyskju.github.io/StickDesk/). Naciśnij **Start Update** raz i poczekaj.

**Po każdym włączeniu** przez około 5 sekund widać Launcher, a potem uruchamia się StickDesk. Aby otworzyć Launcher, przytrzymaj w tym czasie KEY1.

**Aktualizacja:** usuń starą wersję StickDesk w części **Partitions** w WebUI, zostaw `spiffs` i naciśnij **Apply Changes**. Potem wykonaj krok 4 z nowym plikiem. Dwie kopie się nie zmieszczą: jeśli nie usuniesz starej, Launcher zapyta, co zastąpić („Need 2624Kb”), i może się na tym zawiesić.

**Powrót** do samego StickDesk: użyj zwykłej strony instalacyjnej. Nadpisuje ona Launcher, więc nie aktualizuj przez nią, jeśli chcesz go zachować.

Launcher się zawiesił, a przycisk zasilania nie działa? Podłącz StickS3 do komputera, otwórz stronę instalacyjną, naciśnij **Install on StickS3** i wybierz **Logs & Console**, **Reset Device**.

## Pierwsze uruchomienie
1. Zeskanuj telefonem kod QR ze StickDesk.
2. Na stronie, która się otworzy, wybierz swoją sieć Wi-Fi i wpisz hasło. Strona może stracić połączenie; wynik zobaczysz na StickDesk.
3. StickDesk ustawi czas. Strefę czasową, zegar 12- lub 24-godzinny, język i przybliżone położenie pobiera z telefonu. Przez 30 sekund ekran pokazuje sieć, adres IP i kod QR, który otwiera ustawienia.

Język zmienisz później w **Ustawienia, Język**. Jeśli StickDesk działa teraz po angielsku, to **Settings, Language**, a po niderlandzku **Instellingen, Taal**.

## Ustawienia w przeglądarce

![Strona ustawień: motywy, tarcze i aplikacje, każda z podglądem](docs/img/settings-page.webp)

Na StickDesk otwórz **Ustawienia, Połącz z Wi-Fi** i zeskanuj kod QR. Na górze strony dotknij **Ustawienia** (albo przejdź do `http://192.0.2.1/settings`).

- Jest tam wszystko z menu ustawień, a do tego tarcza, godzina i dni budzika, cel kroków oraz położenie do wschodu i zachodu słońca i do pogody. Zmiany działają od razu.
- **Wygląd:** strona i wszystkie podglądy przyjmują kolory wybranego motywu.
- **Tarcze:** dotknij tarczy, aby ustawić ją na StickDesk. StickDesk pomija wyłączone tarcze przy przełączaniu. Tarczę włączysz lub wyłączysz na ekranie edycji, pod ołówkiem, a kilka naraz w sekcji **Włącz lub wyłącz tarcze**. Co najmniej jedna zawsze zostaje włączona.
- **Elementy:** każda tarcza oprócz Nixie ma od 2 do 5 ponumerowanych pól, na przykład na kroki, baterię, temperaturę, wiatr, datę lub budzik. Dotknij ołówka obok tarczy, aby otworzyć ekran edycji, także dla tarczy, której teraz nie ma na StickDesk. Obrazek na nim pochodzi z samego StickDesk i pokazuje numery; dla każdego wybierz element z listy pod nim. Elementy są pogrupowane według źródła: czas i data, pogoda i słońce, aplikacje oraz bateria. Do wskaźników, pierścieni i pasków pasują tylko elementy ze skalą. W pionie obowiązuje ten sam wybór, ale w innych miejscach; Systemy mają tam jedno dodatkowe pole zamiast paska z datą. Elementy pogodowe wymagają podania położenia.
- **Aplikacje:** wyłącz funkcje, których nie używasz. Znikną z menu na StickDesk; same Ustawienia zostają zawsze. Ustawienia danej aplikacji są tuż pod nią: marka TV, cel kroków, opcje Pomodoro i Licznika oraz kontrola trackerów w tle, która działa dalej także po wyłączeniu aplikacji Trackery. Sprawdza co 15 minut, gdy chodzisz lub gdy tracker jest nowy, a poza tym raz na godzinę.
- **Podglądy** pobiera z GitHub Pages tego projektu telefon lub komputer, nie StickDesk. Bez internetu, a tak zwykle jest w sieci Wi-Fi samego StickDesk, widzisz proste obrazki w kolorach motywu. Reszta działa normalnie. Gdy ekran jest ustawiony pionowo, podglądy i rysunek przycisków też są pionowe.
- Strona działa, dopóki na StickDesk jest otwarty ekran parowania. Zamyka się on 5 minut po ostatniej zmianie.

**Sieci Wi-Fi:** StickDesk pamięta 5 sieci. Zobaczysz je i usuniesz w **Ustawienia, Zapisane Wi-Fi** oraz na karcie **Wi-Fi** w przeglądarce; Skan Wi-Fi oznacza je jako *zapisana*. Gdy brakuje miejsca, strona pyta, którą sieć zastąpić. StickDesk próbuje wszystkich zapisanych sieci w zasięgu, od najsilniejszej, a hotspoty na końcu. Sieć dodasz też przez własne Wi-Fi; zostanie zapisana bez sprawdzania.

**Wi-Fi bez internetu:** dla czasu i pogody StickDesk próbuje wtedy następnej zapisanej sieci, a sieć bez internetu przez dobę jest na końcu. Dla strony ustawień i Chromecasta nie ma to znaczenia. Jeśli po parowaniu serwer czasu nie odpowiada, na ekranie jest *brak internetu*; sieć i tak zostaje zapisana. StickDesk nie zaloguje się do Wi-Fi ze stroną logowania, np. w hotelu.

**Hotspot z telefonu:** nie włączaj go jeszcze. Zeskanuj kod QR w **Połącz z Wi-Fi**, wpisz nazwę i hasło hotspotu, zaznacz **To jest hotspot z telefonu** i dotknij **Połącz**. Włącz hotspot, gdy StickDesk o to poprosi, i zostaw jego ekran otwarty. StickDesk szuka przez 3 minuty. Hotspot musi działać na 2,4 GHz; na iPhonie 12 lub nowszym włącz **Maksymalizuj zgodność**.

**Przez własne Wi-Fi:** niektóre rzeczy łatwiej wpisać na klawiaturze: **Położenie**, **Skrót**, **Godzina budzika** i **Dodaj Wi-Fi** (w **Zapisane Wi-Fi**). Na StickDesk mają strzałkę. Otwórz jedną z nich przyciskiem KEY1 (`launcher`: przytrzymaj KEY1), a StickDesk połączy się z Wi-Fi i pokaże kod QR. Zeskanuj go telefonem w tej samej sieci, a strona otworzy się przy tym ustawieniu. Po zapisaniu nowa wartość od razu pojawia się na StickDesk. **Ustawienia, Web** robi to samo dla całej strony. Obok kodu jest adres IP, do wpisania w innej przeglądarce.

- **Jednak nie?** Naciśnij KEY2, także w trakcie łączenia. Wracasz do tego samego ustawienia, nic się nie zmienia, a Wi-Fi jest wyłączone.
- **Gotowe:** naciśnij KEY1, a strona się wyłączy. Albo naciśnij KEY2, aby przejść do następnego ustawienia: strona zostaje włączona, więc następny kod pojawia się od razu. Możesz też wrócić do zegara i oglądać zmiany na żywo.
- **Telefon jest w innej sieci albo StickDesk nie zna żadnej?** Naciśnij KEY1, aby połączyć StickDesk z siecią. Potem wróci tam, gdzie był.

- Strona wyłącza się sama 5 minut po ostatnim otwarciu lub zmianie (po parowaniu już po 30 sekundach, jeśli jej nie otworzysz) oraz gdy otworzysz funkcję, która potrzebuje radia, np. Skan Wi-Fi. Przez ten czas StickDesk nie zasypia, co zużywa baterię.
- Nie ma hasła: dopóki strona jest włączona, każdy w Twojej sieci Wi-Fi może zmienić ustawienia. Może też zobaczyć nazwy zapisanych sieci oraz dodawać je i usuwać. Zapisanych haseł nigdy nie widać. Hasło dodane w ten sposób jest przesyłane przez Wi-Fi bez dodatkowego szyfrowania.

## Przyciski
KEY1 to duży przycisk z przodu. Gdy trzymasz StickS3 pionowo, z KEY1 pod ekranem, KEY2 jest po prawej, a przycisk zasilania po lewej. Są trzy układy przycisków: `default`, `launcher` i `classic`. Nowy StickDesk zaczyna z `default`; po aktualizacji zostaje Twój układ. Układ wybierasz w **Ustawienia, Przyciski** albo na stronie ustawień, gdzie rysunek pokazuje, co robi każdy przycisk. W `classic` **przytrzymanie KEY2** wraca z każdego innego ekranu do zegara. W `launcher` cofa o jeden ekran; w `default` robi to **przytrzymanie KEY1**.

**Skrót:** **przytrzymanie KEY2 na zegarze** otwiera wybraną aplikację, w każdym układzie przycisków. Wybierasz ją na stronie ustawień w części **Przyciski**; **Ustawienia, Skrót** na StickDesk pokazuje kod QR, który otwiera stronę w tym miejscu. Może to być także aplikacja wyłączona w menu. W `classic` skrót zastępuje zmianę stylu cyfr, który wybierzesz też w Ustawieniach.

**Kropki** pokazują, że możesz przechodzić dalej: każde naciśnięcie przesuwa aktywną kropkę o jedno miejsce. Do pięciu pozycji każda ma swoją kropkę. Gdy jest ich więcej, aktywna kropka wraca na środek, a rząd przesuwa się razem z nią, więc możesz krążyć bez końca. Zobaczysz je w menu, Ustawieniach, Pogodzie, Nauce i na listach. W `default` i `launcher` także w szczegółach Wi-Fi, gdzie możesz przechodzić między sieciami.

**Przyciski same się objaśniają**, w każdym układzie:
- **Etykiety** przy przyciskach pokazują, co robią, w kolorach Twojego motywu. Zostają przez 12 sekund albo do naciśnięcia przycisku. W `classic` i `launcher` najpierw widzisz, co robi naciśnięcie, a potem przytrzymanie.
- **Kropka w pierścieniu** oznacza przytrzymanie. Pierścień domyka się, gdy trzymasz przycisk, i gdy jest zamknięty, akcja się wykonuje. Brak pierścienia oznacza, że przytrzymanie tego przycisku nie robi na tym ekranie nic szczególnego.
- **KEY1 i KEY2 razem** pokazują rysunek StickDesk, obrócony tak, jak go trzymasz, i wszystko, co przyciski robią na tym ekranie. Możesz je tam wypróbować: podświetlają się i nic nie robią. Aby zamknąć, znów naciśnij oba albo przytrzymaj KEY1 (`launcher`: KEY2, `classic`: dowolny z nich).
- **Podpowiedzi** w Ustawieniach (lub na stronie ustawień) wyłączają etykiety. Włącz je ponownie, aby znów zobaczyć każdą z nich. Każdy układ pamięta, co już znasz, także po aktualizacji. **Dźwięk klawiszy** wyłącza dźwięki przy naciskaniu; jak brzmią, wybierasz w **Styl dźwięku**.

Przytrzymanie trwa w `classic` i `launcher` pół sekundy, a sekundę, aby wyzerować Licznik. Jeśli puścisz wcześniej, liczy się jako zwykłe naciśnięcie.

**Zanim ekran zgaśnie** na baterii, przyciemnia się na półtorej sekundy. Naciśnięcie przycisku w tym momencie tylko podtrzymuje działanie StickDesk i nic więcej nie robi.

**W Ustawieniach** widać opcje każdego ustawienia, a naciśnięcie przesuwa kolorowy przycisk na następną. Na dole jest nazwa następnego ustawienia. Po ostatnim wraca pierwsze.

![Ustawienia: opcje jako przyciski i Położenie z kodem QR](docs/img/settings.png)

**`default`**: **KEY1 wchodzi, przytrzymany wychodzi. KEY2 przechodzi dalej.** Tak jest na każdym ekranie:
- **KEY1** robi to, do czego służy ekran: otwiera, zmienia, wysyła, uruchamia lub zatrzymuje.
- **KEY2** przechodzi do następnej tarczy, pozycji menu, ustawienia lub opcji. W kilku aplikacjach to dodatek: okrążenie, odtwarzanie, −1.
- **Przytrzymanie KEY1** (0,8 sekundy) cofa o jeden ekran.
- **Przytrzymanie KEY2** (1,2 sekundy) zeruje Minutnik, Stoper, Pomodoro i Licznik. W Trackerach pomija znaleziony tracker, a w Google TV paruje ponownie, gdy łączenie trwa zbyt długo.
- **Przycisk zasilania:** wyłącza lub włącza ekran. Przytrzymaj go 3 sekundy, aby wyłączyć StickDesk.
- **Etykiety:** jeśli przez 3 sekundy nic nie naciśniesz, wracają, raz na jedną wizytę i nigdy nad działającym minutnikiem, stoperem, Pomodoro ani nagraniem. Etykieta znika na stałe, gdy użyjesz tego przycisku dwa razy na tym ekranie albo widzisz ją łącznie przez 8 sekund. **Dłużej: Wstecz** zostaje, aż cofniesz się dwa razy; do tego czasu menu za każdym razem pokazuje wszystkie etykiety. Jeśli puścisz, zanim pierścień się zamknie, nic się nie stanie. Gdy czegoś nie da się zrobić, szara etykieta mówi dlaczego.

**`classic`** działa jak StickWatch 1.1.0. **Przytrzymanie KEY2** wraca do zegara z każdego ekranu, także z menu. Przycisk zasilania restartuje wtedy StickDesk, dwa naciśnięcia go wyłączają, a przytrzymanie przez 2 sekundy uruchamia tryb pobierania.

| Gdzie | KEY1 | Przytrzymaj KEY1 | KEY2 |
|---|---|---|---|
| Zegar | menu | następny motyw | następna tarcza (przytrzymaj: inny styl cyfr albo Twój skrót) |
| Menu | otwórz | otwórz | następna pozycja |
| Listy | następny wiersz | szczegóły (Wi-Fi), dodaj lub usuń (Zapisane Wi-Fi) | wstecz |
| Podczerwień | wyślij | wstecz | następna funkcja |
| Google TV | wyślij | wstecz (bez połączenia: sparuj ponownie) | następna funkcja |
| Chromecast | wyślij, wybierz urządzenie | wstecz | następna funkcja, następne urządzenie |
| Nauka przycisku | następny przycisk | następny przycisk | wstecz |
| Memo | nagraj / stop | odtwórz | wstecz |
| Pogoda | odśwież teraz | dalej: najwyższa i najniższa, odczuwalna, wiatr, deszcz | wstecz |
| Stoper | start / stop | okrążenie / wyzeruj | wstecz |
| Minutnik | start / pauza | inny czas | wstecz |
| Pomodoro | start / stop | następna opcja | wstecz |
| Licznik | +1 | wyzeruj; na zerze: następna opcja | wstecz |
| Kości | rzuć | następna opcja | wstecz |
| Trackery | szukaj | ignoruj tracker | wstecz |
| Ustawienia | zmień | wstecz | następne |

**`launcher`** działa jak [Launcher](https://github.com/bmorcelli/Launcher) autorstwa bmorcelli na StickS3:
- **KEY1** przechodzi do następnej tarczy, pozycji menu, ustawienia lub opcji, a **KEY2** do poprzedniej.
- **Przytrzymanie KEY1** wybiera, przełącza, uruchamia i zatrzymuje, a na zegarze otwiera menu.
- **Przytrzymanie KEY2** cofa o jeden ekran.
- Gdy nie ma czego przewijać, krótkie naciśnięcie KEY1 działa tak samo jak przytrzymanie, a KEY2 służy do dodatków. Memo: odtwarzanie. Stoper: okrążenie lub zerowanie. Trackery: ignorowanie trackera.
- Minutnik i Pomodoro: inny czas wybierzesz tylko wtedy, gdy odliczanie stoi.
- Licznik: **KEY1** zawsze liczy, a **KEY2** cofa o jeden.
- **Przycisk zasilania:** krótkie naciśnięcie nic nie robi (wyłącza tylko dzwoniący budzik). Przytrzymaj go 3 sekundy i puść, aby wyłączyć StickDesk.

Ten układ zastępuje `desk`, w którym przycisk zasilania cofał o jeden ekran. Jeśli używasz `desk`, po aktualizacji będziesz mieć `launcher`.

**Przycisk zasilania w `default` i `launcher`:** przytrzymanie nigdy nie uruchamia trybu pobierania, także gdy StickDesk śpi lub jest wyłączony; instalator w przeglądarce robi to sam przez USB. Gdy StickDesk śpi (ekran wyłączony), naciśnięcie tego przycisku w `default` go wybudza; w `classic` i `launcher` restartuje, a trwające Pomodoro działa dalej. Tam szybciej wybudzisz go przyciskiem KEY1 lub KEY2. Jeśli układ zasilania ma oprogramowanie starsze niż 6 (na dole strony ustawień, `PM1 hardware.firmware`), StickDesk wyłącza nie przytrzymanie, lecz **dwukrotne naciśnięcie**.

## Chromecast
![Ekran Chromecast](docs/img/chromecast.png)

Steruje przez Wi-Fi tym, co jest przesyłane, niezależnie od telefonu lub aplikacji, z której to uruchomiono: start/pauza, 10 sekund wstecz, 30 sekund naprzód i zakończenie przesyłania. Ostatni przycisk wybiera inne urządzenie.

- Chromecast musi być w jednej z zapisanych sieci Wi-Fi. Nie musi to być najsilniejsza: StickDesk pamięta, w której sieci był Chromecast, i zaczyna od niej. Jeśli go tam nie ma, przeszukuje pozostałe zapisane sieci w zasięgu, od najsilniejszej, a hotspoty na końcu.
- Gdy zapisanych sieci jest więcej, na końcu listy urządzeń może być **Inna sieć**. Wybierz ją, aby szukać w następnej sieci.
- Z jedynym urządzeniem łączy się sam. Jeśli jest ich więcej, wybierasz jedno; następnym razem StickDesk od razu połączy się z nim.
- Szary przycisk jest chwilowo niedostępny: nic nie jest odtwarzane albo aplikacja na to nie pozwala. Przewijanie nie działa przy większości transmisji na żywo.
- **Zakończ przesył** zamyka aplikację na Chromecaście.
- Pierwsze połączenie trwa kilka sekund. Potem StickDesk pamięta router i Chromecasta i nie musi ich już szukać.
- Po 45 sekundach bez naciśnięcia przycisku ekran gaśnie, ale połączenie trwa do 1 minuty od ostatniego naciśnięcia, także po powrocie do zegara. Na stronie ustawień możesz wybrać 3 lub 10 minut. StickDesk wtedy nie śpi, więc zużywa to dużo baterii. Ekrany, które potrzebują radia, np. Skan Wi-Fi, przerywają połączenie.
- Przez godzinę od użycia połączonego Chromecasta StickDesk łączy się z nim zawczasu, gdy go wybudzisz. Nieudana próba nie uruchamia tej godziny, a jeśli łączenie zawczasu się nie powiedzie, ustaje do następnego użycia Chromecasta.
- Gdy StickDesk jest połączony, w lewym górnym rogu menu zamiast baterii widać małą ikonę Chromecasta.
- Poniżej 15% baterii StickDesk nie utrzymuje połączenia i nie łączy się zawczasu.
- Przetestowano na prawdziwym Chromecaście.

## Pogoda
![Aplikacja Pogoda: słońce, deszcz i śnieg oraz pies odświeżający pogodę](docs/img/weather.gif)

![Pogoda przy różnych temperaturach, w poziomie i w pionie](docs/img/weather-screens.png)

- **Najpierw wpisz położenie** na stronie ustawień w części **System**: wpisz miejscowość, naciśnij **Szukaj** i wybierz ją z listy albo podaj szerokość i długość geograficzną. Wyszukiwanie wymaga internetu, więc otwórz wtedy stronę przez własne Wi-Fi; nazwę sprawdza w Open-Meteo przeglądarka, nie StickDesk. StickDesk pokazuje wybór w **Ustawienia, Położenie**. Przybliżenie na podstawie strefy czasowej telefonu nie jest używane do pogody.
- Kolor tła zależy od temperatury, w ośmiu stopniach od poniżej −10 °C do 30 °C i więcej. Każdy motyw ma własne kolory; motyw czarno-biały pozostaje czarny.
- Pies nosi szary sweter przy 5 °C i mniej, a czerwoną kurtkę poniżej 0 °C.
- **Więcej ekranów:** przytrzymaj **KEY1** (`launcher`: naciśnij **KEY1** lub **KEY2**, `default`: naciśnij **KEY2**), aby zobaczyć najwyższą i najniższą temperaturę dnia, odczuwalną, wiatr, szansę na deszcz lub śnieg i wrócić do temperatury. Każdy ekran pokazuje duże liczby, radę i jeszcze jedną informację. Kropki na pasku pokazują, gdzie jesteś.

  ![Najwyższa i najniższa, odczuwalna, wiatr i deszcz, w poziomie i w pionie](docs/img/weather-more.png)

- Kolor tych ekranów mówi, jak bardzo jest źle: dla wiatru od zielonego do czerwonego, dla deszczu od suchej pogody do bardzo prawdopodobnych opadów. Odczuwalna ma kolory temperatury. Szansa na deszcz dotyczy bieżącej godziny; „znów sucho” oznacza co najmniej dwie suche godziny z rzędu.
- Na dole głównego ekranu widać najbliższe godziny, każdą w jej własnym kolorze.
- StickDesk odświeża pogodę co 30 minut, także gdy śpi. Gdy przez dłuższy czas nikt nie patrzy na pogodę, robi to coraz rzadziej, aż do raz na 3 godziny; gdy znów spojrzysz, wraca do zwykłego rytmu. Na stronie ustawień w części **Aplikacje** możesz wybrać co 15 minut, co godzinę, co 3 godziny albo tylko po otwarciu. Częstsze odświeżanie zużywa więcej baterii.
- Gdy włączony jest **Tryb nocny**, pogoda nie odświeża się od 23 do 7. **KEY1** w aplikacji (`launcher`: **przytrzymaj KEY1**) zawsze odświeża ją od razu: pogoda zostaje na ekranie, a pies pokazuje kropki w trakcie pobierania, potem ptaszek albo krzyżyk. Na pozostałych ekranach pogody pojawiają się one na dole.
- Bez Wi-Fi StickDesk korzysta z ostatniej prognozy, najwyżej przez około dobę. Godzina obok opisu, np. „Deszcz · 14:05”, oznacza, że od tego czasu nie było aktualizacji. Jeśli nie ma w pobliżu Twojego Wi-Fi, StickDesk próbuje coraz rzadziej, w końcu co 2 godziny, dopóki nie otworzysz aplikacji.
- Wyłączenie aplikacji w menu zatrzymuje też odświeżanie, chyba że jest ona Twoim skrótem.
- °C lub °F wybierasz w **Ustawienia, Temperatura**, a km/h, m/s lub mph w **Ustawienia, Wiatr**. Pogoda jest animowana także na baterii, gdy **Animacja** jest ograniczona do ładowania. Zatrzymuje się poniżej 20% baterii lub po wyłączeniu animacji.
- Dane pochodzą z [Open-Meteo](https://open-meteo.com/) (CC BY 4.0). StickDesk wysyła tam Twoje położenie, zaokrąglone do około 1 km, i nic więcej o Tobie. Jak każda strona, serwis widzi też Twój adres IP.

## Pomodoro
![Minutnik Pomodoro](docs/img/pomodoro-timeline.png)

- **KEY1** (`launcher`: **przytrzymaj KEY1**) uruchamia i zatrzymuje. Po zatrzymaniu odliczanie rusza od tego samego miejsca.
- **Przytrzymanie KEY1** (`launcher`: **KEY1** lub **KEY2**, `default`: **KEY2**, gdy odliczanie stoi) wybiera następną opcję: 25/5, 50/10 lub 90/15 minut pracy i przerwy. Czas zaczyna się wtedy od nowa.
- **KEY2** (`default`: **przytrzymaj KEY1**, `launcher`: **przytrzymaj KEY2**) wraca do menu.
- Przerwa zaczyna się sama. Po przerwie StickDesk czeka, aż uruchomisz go ponownie. Ramka wokół czasu wypełnia się od góry zgodnie z ruchem wskazówek zegara: najpierw praca, potem przerwa w osobnym kolorze.
- Trzy opcje zmienisz na stronie ustawień w części **Aplikacje**, Pomodoro: od 1 do 99 minut.

## Licznik
![Licznik: 7 z 10 powtórzeń w serii 1 z 3](docs/img/counter.png)

- **KEY1** dodaje jeden, w każdym układzie przycisków.
- **Przytrzymanie KEY1** przez sekundę (`default`: **KEY2** przez 1,2 sekundy) zeruje licznik. Gdy licznik stoi na zerze, przytrzymanie (`default`: naciśnięcie **KEY2**) wybiera następną opcję: zwykły licznik (**+1**) albo jeden z trzech zestawów, na przykład **10×3**, czyli 10 powtórzeń w 3 seriach.
- W zestawie StickDesk piszczy raz po każdej pełnej serii i pokazuje, która jest następna. Po prostu naciśnij KEY1 przy pierwszym powtórzeniu. Po ostatniej serii piszczy trzy razy, a kolejne naciśnięcie zaczyna od 1. Przy wyłączonym **Dźwięku** jest cicho.
- Ramka ma osobny odcinek na każdą serię. Zwykły licznik ma ich dziesięć. Każda następna dziesiątka wypełnia je od nowa innym odcieniem tego samego koloru; odcienie są trzy i idą po kolei.
- **KEY2** wraca do menu. W `default` i `launcher` **KEY2** cofa jedno naciśnięcie, w `launcher` także po wyzerowaniu. Do menu wracasz w `default`, przytrzymując **KEY1**, a w `launcher`, przytrzymując **KEY2**.
- Zestawy zmienisz na stronie ustawień w części **Aplikacje**, Licznik: od 1 do 99 powtórzeń i od 1 do 10 serii. Jeśli zrobisz to w trakcie, najpierw dokończysz stary zestaw.
- Ekran świeci 2 minuty po naciśnięciu. Po wybudzeniu StickDesk znów pokazuje Licznik z tym samym stanem, także po budziku. Naciśnięcie KEY1, które go budzi, też się liczy. Stan przetrwa restart i wyłączenie.

## Kości
![Kości, dwie sztuki](docs/img/dice.png)

- **KEY1** (`launcher`: **przytrzymaj KEY1**) rzuca. Wynik jest jasny; podczas rzutu i przed pierwszym rzutem jest przygaszony.
- **Przytrzymanie KEY1** (`launcher`: **KEY1** lub **KEY2**, `default`: **KEY2**) wybiera następną opcję: jedna kość, dwie kości, moneta (O to orzeł, R to reszka) lub liczba od 1 do 100.
- StickDesk pamięta opcję i ostatni wynik do restartu lub wyłączenia.

## Wygląd
- **Motyw** i **Cyfry** wybierasz w Ustawieniach albo przytrzymując przycisk na zegarze. Motyw koloruje też menu i wszystkie aplikacje. Nixie i Horyzont zachowują własne kolory.
- **LCARS:** tarcze Podwójna konsola i Systemy przypominają panele ze Star Treka. Działają z każdym motywem; motyw LCARS nadaje im kolory z serialu.
- **Oldschool:** czarne punkty na zielonym ekranie, jak w telefonie z okolic 2000 roku. Obejmuje też ikony, litery, etykiety i opis przycisków, a menu i aplikacje mają taki sam pasek stanu jak w innych motywach: ikona, godzina i kropki. Tarcza Czuwanie powstała razem z nim, ale działa z każdym motywem.
- **Styl dźwięku** (w Ustawieniach) określa, jak brzmią przyciski: Oryginalny albo Oldschool. Oldschool to jeden ton dla każdego przycisku, powtórzony po udanym przytrzymaniu, i wyższy, gdy przycisk nic teraz nie robi. Nie zależy od motywu. Po zmianie od razu słyszysz nowy ton, chyba że **Dźwięk** lub **Dźwięk klawiszy** jest wyłączony. Minutnik, budzik i Pomodoro brzmią zawsze tak samo.
- **Słowa:** podaje czas tak, jak się go mówi, np. „za pięć wpół do piątej”, z dokładnością do pięciu minut. Kropki po prawej liczą minuty pomiędzy.
- **Tło:** Gwiazdy, Fale, Śnieg, Deszcz kodu lub Zorza, na tarczach Obrotomierz, Cyfrowa, Pierścienie i Słowa.
- **Animacja** działa tylko przy włączonym ekranie i zużywa nieco więcej baterii. Możesz ją wyłączyć albo zezwolić na nią tylko przy ładowaniu. Poniżej 20% zatrzymuje się sama. Ograniczenie do ładowania nie dotyczy aplikacji Pogoda, ale próg 20% już tak. Krótkie przejścia między ekranami i płynne zapalanie oraz gaszenie ekranu działają zawsze, chyba że wyłączysz animację: wtedy wszystko przełącza się od razu, a linia przy przytrzymaniu i przyciemnienie przed uśpieniem się nie pojawiają.
- **Czerwień nocą** zmienia ekran na czerwony od 23 do 7. Jeśli w nocy wybierzesz inny motyw, wyłączy się do następnej nocy.

## Pionowo na biurku
![Sześć aplikacji w pionie](docs/img/upright.png)

Po nowej instalacji obraz jest ustawiony pionowo, na 90°. Aktualizacja zachowuje dotychczasowe położenie. Inne wybierzesz w **Ustawienia, Obrót ekranu**, na StickDesk albo w przeglądarce. Każda tarcza, menu i każda aplikacja mają osobny układ pionowy i poziomy. Przyciski zawsze działają tak samo:

**Autoobrót** obraca obraz razem ze StickDesk. Po nowej instalacji jest włączony, aktualizacja zachowuje twój wybór; zmienisz go w **Ustawienia, Autoobrót** albo w przeglądarce. **Obrót ekranu** jest wtedy zablokowany i pokazuje bieżące położenie. Obraz obraca się po ćwierć sekundy w nowym położeniu. Nie zmienia się, gdy StickDesk jest w ruchu, leży (prawie) płasko albo jest odchylony o ponad 60°.

| Obrót ekranu | KEY1 | KEY2 | Zasilanie |
|---|---|---|---|
| **0°** poziomo | na prawo od ekranu | na górze | na dole |
| **90°** pionowo | pod ekranem | po prawej | po lewej |
| **180°** poziomo | na lewo od ekranu | na dole | na górze |
| **270°** pionowo | nad ekranem | po lewej | po prawej |

- Przy zasilaniu z USB zegar pozostaje włączony, a po minucie bez naciśnięcia przycisku przygasa. Na baterii ekran wyłącza się jak zwykle.
- Zielona dioda świeci tylko podczas ładowania i gaśnie, gdy bateria jest pełna. Gdy podłączysz śpiący StickDesk do ładowarki, ekran zostaje wyłączony i zapala się tylko dioda.

## Podnoszenie i kroki
- **Budzenie gestem** włącza ekran, gdy podniesiesz i obrócisz StickDesk. Ma trzy poziomy: normalne, czułe i maks. (domyślny). Gdy włączony jest Tryb nocny, w nocy nie działa, podobnie jak szukanie trackerów i odświeżanie pogody. Wybierz niższy poziom, jeśli StickDesk włącza się zbyt często.
- **Kroki** są liczone od około 8 kroków z rzędu, także gdy StickDesk śpi.

## Podczerwień
- Przetestowano z telewizorem Samsung UE47ES7200 i telewizorem LG. Pozostałe marki używają znanych kodów, ale nie zostały jeszcze sprawdzone.
- Zmiana marki TV (w Ustawieniach) od razu wysyła kod włączania/wyłączania tej marki. Jeśli telewizor zareaguje, to właściwa marka.
- Skieruj na telewizor stronę z diodą podczerwieni (tę, na której widać światło).
- Nauka: trzymaj pilota w odległości około 30 cm i naciśnij krótko. Przy Samsungu, LG i większości innych marek wystarczy raz, przy pozostałych dwa razy.
- Nauka: zielona kropka przy przycisku oznacza, że używany jest Twój własny kod.
- Przystawka Google TV nie ma podczerwieni: użyj **Google TV** w menu (Bluetooth).

## Licencja
MIT, zobacz [LICENSE](LICENSE). Pierwotny StickWatch stworzył Badwordz. Czcionki i biblioteki mają własne licencje, zobacz [THIRD_PARTY.md](THIRD_PARTY.md).
