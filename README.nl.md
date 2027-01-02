<picture>
  <source media="(max-width: 600px)" srcset="docs/img/banner-phone.png">
  <img src="docs/img/banner.png" alt="StickDesk, een bureaugadget voor de M5Stack StickS3">
</picture>

# StickDesk

Opensource firmware die van de **M5Stack StickS3** een klein bureaugadget maakt: klok, weerstation, Pomodoro-timer en tv-afstandsbediening op één scherm van 1,14 inch. Het werkt rechtop en liggend, en de magnetische achterkant blijft op alles van staal zitten. In het Nederlands, Engels en Pools.

[English](README.md) · [Polski](README.pl.md)

![De twaalf wijzerplaten, rechtop](docs/img/faces-upright.png)

**Waar het vandaan komt:** StickDesk begon als fork van [StickWatch van Badwordz](https://github.com/Badwordz/StickWatch). Dat project was er eerst, en veel van deze code komt daarvandaan. StickWatch maakt van dezelfde StickS3 een smartwatch. Wil je hem dragen, dan moet je daar zijn.

![Bewegende achtergronden](docs/img/motion.gif)

## Installeren
Open **https://ptyskju.github.io/StickDesk/** in Chrome op Android, of in Chrome of Edge op een computer, en druk op Install. Zo bijwerken bewaart je instellingen, zolang je "erase device" niet aanvinkt.

In het menu zitten twee afstandsbedieningen voor je tv naast Infrarood: **Google TV** via bluetooth, voor Google TV en Android TV, en [Chromecast](#chromecast) via wifi. Ze werken om de beurt: open je Google TV, dan stopt de verbinding met de Chromecast.

De pagina wordt door de GitHub Action gebouwd bij elke merge naar `main`, of met de hand via **Actions, Firmware, Run workflow**. Zie [Builds and releases](BUILDING.md#builds-and-releases).

Dit vervangt de firmware op je StickS3. De fabrieksfirmware zet je terug via de website van M5Stack, [burner.m5stack.com](https://burner.m5stack.com/).

Wordt de StickS3 niet gevonden? Maak hem bij de knoppensets `default` en `launcher` wakker met KEY1, of zet hem aan, terwijl hij aan de USB-kabel zit, en probeer het opnieuw. Die sets zetten de downloadstand via de knop op slot. Volgens M5Stack gaat dat slot pas open als de voedingschip helemaal zonder stroom zit, dus ook niet als je `classic` kiest of andere firmware installeert. Anders: houd de aan/uit-knop aan de zijkant ingedrukt tot de groene led knippert: ongeveer 2 seconden. Dat werkt als StickDesk uit staat of slaapt. Daarna blijft het scherm na het installeren zwart: druk dan één keer kort op de aan/uit-knop. De chip blijft namelijk in de downloadstand tot hij echt herstart, en de herstart die de installatiepagina via USB geeft is daar niet genoeg voor.

### Installeren met Launcher
Met [Launcher](https://github.com/bmorcelli/Launcher) van bmorcelli zet je meerdere firmwares op één StickS3 en kies je bij het opstarten. StickDesk zo installeren en bijwerken werkt op een echte StickS3. Spraakmemo's zijn er nog niet mee geprobeerd.

1. Zet Launcher op de StickS3 via de [installatiepagina van Launcher](https://bmorcelli.github.io/Launcher/). Dat wist StickDesk en je instellingen.
2. Open in Launcher **CFG** en zet **DeepSleep starts Launcher** uit. Anders verschijnt Launcher telkens als StickDesk wakker wordt, en ben je lopende timers kwijt.
3. Open **WUI** (de WebUI) en kies **my Network** of **AP mode**. Ga naar het adres op het scherm en log in; als je niets hebt gewijzigd is dat `admin` met wachtwoord `launcher`. Druk bij **Partitions** op **+ SPIFFS**, vul als label `spiffs` in en als grootte `1536`, en druk op **Apply Changes**. Daar worden spraakmemo's bewaard.
4. Open na de herstart de WebUI opnieuw en kies **OTA**. Kies het bestand dat je met **Download .bin** hebt opgeslagen van de [installatiepagina](https://ptyskju.github.io/StickDesk/). Druk één keer op **Start Update** en wacht.

**Bij elke keer aanzetten** zie je ongeveer 5 seconden Launcher, daarna start StickDesk. Houd in die seconden KEY1 ingedrukt om Launcher te openen.

**Bijwerken:** verwijder de oude StickDesk bij **Partitions** in de WebUI, laat `spiffs` staan en druk op **Apply Changes**. Doe daarna stap 4 met het nieuwe bestand. Er is geen ruimte voor twee exemplaren: verwijder je niets, dan vraagt Launcher wat er weg mag ("Need 2624Kb") en kan het daar vastlopen.

**Terug** naar alleen StickDesk? Gebruik de gewone installatiepagina. Die overschrijft Launcher, dus werk er niet mee bij als je Launcher wilt houden.

Loopt Launcher vast en doet de aan/uit-knop niets? Sluit de StickS3 aan op een computer, open de installatiepagina, druk op **Install on StickS3** en kies **Logs & Console**, **Reset Device**.

## Eerste keer starten
1. Scan de QR-code op StickDesk met je telefoon.
2. Kies je wifi-netwerk op de pagina die opent en vul het wachtwoord in. De pagina kan de verbinding kwijtraken; kijk op StickDesk of het gelukt is.
3. StickDesk zet de tijd goed. Tijdzone, 12- of 24-uursklok, taal en een globale plaats komen van je telefoon. Op het scherm staan 30 seconden het netwerk, het IP-adres en een QR-code die de instellingen opent.

De taal wijzig je later bij Instellingen, Taal.

## Instellen in je browser

![De instellingenpagina: thema's, wijzerplaten en apps, elk met een voorbeeld](docs/img/settings-page.webp)

Open op StickDesk **Instellingen, Wifi koppelen** en scan de QR-code. Tik op de pagina bovenaan op **Instellingen** (of ga naar `http://192.0.2.1/settings`).

- Alles uit het instellingenmenu staat er, plus de wijzerplaat, wektijd en wekdagen, je stappendoel en je plaats voor zonsopkomst en -ondergang. Wijzigingen gelden meteen.
- **Uiterlijk:** de pagina en alle voorbeelden krijgen de kleuren van het gekozen thema.
- **Wijzerplaten:** tik op een wijzerplaat om die op StickDesk te zetten. Wijzerplaten die uit staan, slaat StickDesk over bij het doorbladeren. Je zet ze aan of uit in het bewerkscherm, achter de pen, of meerdere tegelijk bij **Wijzerplaten aan- of uitzetten**. Er blijft er altijd minstens één aan.
- **Stukjes:** elke wijzerplaat behalve Nixie heeft 2 tot 5 genummerde plekken, voor bijvoorbeeld stappen, accu, temperatuur, wind, datum of wekker. Tik op de pen naast een wijzerplaat voor het bewerkscherm, ook als die nu niet op StickDesk staat. Het plaatje daar komt van StickDesk zelf en toont de nummers; kies per nummer een stukje uit de lijst. De stukjes staan bij elkaar per bron: tijd en datum, weer en zon, apps en accu. In meters, ringen en balken passen alleen stukjes met een schaal. Rechtop geldt dezelfde keuze, op eigen plekken; Systemen heeft daar één extra plek in plaats van de datumbalk. Voor de weerstukjes is je plaats nodig.
- **Apps:** zet functies uit die je niet gebruikt. Ze verdwijnen uit het menu op StickDesk; Instellingen blijft altijd staan. Wat bij een app hoort staat er direct onder: tv-merk, stappendoel, de keuzes van Pomodoro en Teller en de controle op trackers, die doorloopt als je de app Trackers uitzet. Die kijkt elk kwartier zolang je loopt of een tag nieuw is, en anders eens per uur.
- **Voorbeelden** laadt je telefoon of computer van de GitHub Pages van dit project, niet StickDesk. Zonder internet, zoals vaak op het wifi van StickDesk zelf, zie je eenvoudige plaatjes in de kleuren van het thema. De rest werkt gewoon. Staat het scherm rechtop, dan staan de voorbeelden en de tekening van de knoppen dat ook.
- De pagina werkt zolang het koppelscherm open staat. Dat sluit 5 minuten na je laatste wijziging.

**Wifi-netwerken:** StickDesk onthoudt er 5. Je ziet en vergeet ze bij **Instellingen, Bewaarde wifi** en op het tabblad **Wifi** in je browser; Wifi-scan markeert ze als *bewaard*. Is alles vol, dan vraagt de pagina welk netwerk weg mag. StickDesk probeert alle bewaarde netwerken die hij vindt, het sterkste eerst en hotspots als laatste. Via je eigen wifi kun je er ook een toevoegen; dat wordt bewaard zonder te testen.

**Wifi zonder internet:** voor tijd en weer probeert StickDesk dan het volgende bewaarde netwerk, en het netwerk zonder internet komt een dag lang als laatste. Voor de instellingenpagina en Chromecast maakt het niet uit. Antwoordt de tijdserver niet na het koppelen, dan staat er *geen internet*; het netwerk is wel bewaard. Inloggen op een wifi-netwerk met een inlogpagina, zoals in een hotel, kan StickDesk niet.

**Hotspot van je telefoon:** laat hem uit, scan de QR-code bij **Wifi koppelen**, vul naam en wachtwoord van de hotspot in, vink **Dit is de hotspot van een telefoon** aan en tik op **Koppelen**. Zet de hotspot aan als StickDesk erom vraagt en laat dat scherm open. Hij zoekt 3 minuten. De hotspot moet 2,4 GHz gebruiken; zet op een iPhone 12 of nieuwer **Maximaliseer compatibiliteit** aan.

**Via je eigen wifi:** sommige dingen gaan makkelijker met een toetsenbord: **Plaats**, **Sneltoets**, **Wektijd** en **Wifi toevoegen** (bij **Bewaarde wifi**). Op StickDesk staat er een pijltje bij. Open er een met KEY1 (`launcher`: lang KEY1), dan verbindt StickDesk met je wifi en toont een QR-code. Scan die met een telefoon op hetzelfde netwerk en de pagina opent bij die instelling. Is het bewaard, dan staat de nieuwe waarde meteen op StickDesk. **Instellingen, Web** doet hetzelfde voor de hele pagina. Het IP-adres staat naast de code, voor een andere browser.

- **Toch niet?** Druk op KEY2, ook als hij nog aan het verbinden is. Je bent terug bij dezelfde instelling, er is niets veranderd en wifi is uit.
- **Klaar:** druk op KEY1, dan gaat de pagina uit. Of druk op KEY2 voor de volgende instelling: de pagina blijft aan, dus de volgende code staat er meteen. Je kunt ook terug naar de klok, daar zie je wijzigingen meteen.
- **Telefoon op een ander netwerk, of geen netwerk dat StickDesk kent?** Druk op KEY1 om te koppelen. Daarna gaat StickDesk verder waar je was.

- Het gaat vanzelf uit 5 minuten nadat je de pagina voor het laatst opende of iets wijzigde (na het koppelen al na 30 seconden, als je hem niet opent), en als je een functie opent die de radio nodig heeft, zoals Wifi-scan. StickDesk blijft zolang wakker en dat kost accu.
- Er is geen wachtwoord: zolang het aan staat kan iedereen op je wifi de instellingen wijzigen. Ook de namen van je netwerken zijn te zien, en netwerken toevoegen en vergeten kan. Bewaarde wachtwoorden zijn nooit te zien. Een wachtwoord dat je zo toevoegt, gaat zonder extra versleuteling over je wifi.

## Knoppen
KEY1 is de grote knop voorop. Houd je de StickS3 rechtop met KEY1 onder het scherm, dan zit KEY2 rechts en de aan/uit-knop links. Er zijn drie knoppensets: `default`, `launcher` en `classic`. Een nieuwe StickDesk begint met `default`; bij het bijwerken houd je de set die je hebt. Kies er een bij **Instellingen, Knoppen** of op de instellingenpagina, waar een tekening laat zien wat elke knop doet. In `classic` gaat **lang KEY2** vanuit elk ander scherm naar de klok. In `launcher` gaat het één scherm terug; in `default` doe je dat met **lang KEY1**.

**Sneltoets:** **lang KEY2 op de klok** opent een app naar keuze, in elke knoppenset. Je kiest hem op de instellingenpagina bij **Knoppen**; **Instellingen, Sneltoets** op StickDesk toont een QR-code die de pagina daar opent. Een app die je in het menu hebt uitgezet kan ook. In `classic` komt hij in de plaats van de volgende cijferstijl, die je ook bij Instellingen kiest.

**Stippen** laten zien dat je ergens doorheen kunt lopen: elke druk verplaatst de actieve stip één plek. Tot en met vijf keuzes hebben elk een stip. Bij meer komt de actieve stip terug naar het midden en schuift de rij mee, zo kun je blijven rondgaan. Je ziet ze in het menu en bij Instellingen, Weer, Leren en lijsten. In `default` en `launcher` ook bij de wifi-details, waar je door de netwerken kunt bladeren.

**De knoppen leggen zichzelf uit**, in elke set:
- **Labels** naast de knoppen laten zien wat ze doen, in de kleuren van je thema. Ze blijven 12 seconden staan, of tot je iets indrukt. Bij `classic` en `launcher` zie je eerst wat een druk doet en daarna wat lang drukken doet.
- **Een stip in een ring** betekent lang drukken. De ring loopt dicht zolang je vasthoudt, en is hij dicht, dan gebeurt het. Zie je geen ring, dan doet lang drukken met die knop daar niets bijzonders.
- **KEY1 en KEY2 samen** toont een tekening van StickDesk, gedraaid zoals je hem vasthoudt, met alles wat de knoppen op dit scherm doen. Probeer ze daar gerust: ze lichten op en doen niets. Sluiten: weer beide knoppen, of lang KEY1 (`launcher`: lang KEY2, `classic`: een van beide).
- **Knoppenuitleg** bij Instellingen (of op de instellingenpagina) zet de labels uit. Zet ze weer aan om elk label opnieuw te zien. Elke knoppenset onthoudt wat je al kent, ook na een update. **Knopgeluid** zet de geluidjes bij een druk uit; hoe ze klinken kies je bij **Geluidsstijl**.

Lang drukken duurt bij `classic` en `launcher` een halve seconde, en een hele om Teller te wissen. Laat je eerder los, dan telt het als een gewone druk.

**Voordat het scherm uitgaat** op de accu, dimt het anderhalve seconde. Druk je dan op een knop, dan blijft StickDesk alleen wakker en gebeurt er verder niets.

**Bij Instellingen** staan de keuzes van een instelling op het scherm, en een druk zet de gekleurde knop op de volgende. Onderaan staat hoe de volgende instelling heet. Na de laatste komt de eerste terug.

![Instellingen: keuzes als knoppen, en Plaats met de QR-code](docs/img/settings.png)

**`default`**: **met KEY1 ga je erin, met lang KEY1 er weer uit. KEY2 gaat naar het volgende.** Dat is op elk scherm zo:
- **KEY1** doet waar het scherm voor is: openen, wijzigen, versturen, starten of stoppen.
- **KEY2** gaat naar de volgende wijzerplaat, menukeuze, instelling of optie. Bij een paar apps is het een extra: ronde, afspelen, −1.
- **Lang KEY1** (0,8 seconde) gaat één scherm terug.
- **Lang KEY2** (1,2 seconde) zet Timer, Stopwatch, Pomodoro en Teller terug naar het begin. Bij Trackers negeert het de tag, en bij Google TV koppelt het opnieuw als verbinden te lang duurt.
- **Aan/uit-knop:** zet het scherm uit, of weer aan. Houd hem 3 seconden vast om StickDesk uit te zetten.
- **Labels:** druk je 3 seconden niets in, dan komen ze terug, één keer per bezoek en nooit over een lopende timer, stopwatch, Pomodoro of opname heen. Een label blijft weg zodra je die knop twee keer op dat scherm hebt gebruikt of het label 8 seconden hebt gezien. **Lang: Terug** blijft tot je twee keer bent teruggegaan; tot dan toont het menu elke keer al zijn labels. Laat je los voordat de ring dicht is, dan gebeurt er niets. Kan iets niet, dan zegt een grijs label waarom.

**`classic`** werkt zoals StickWatch 1.1.0. **Lang KEY2** gaat vanaf elk scherm naar de klok, ook vanuit het menu. De aan/uit-knop herstart dan StickDesk, dubbel drukken zet hem uit en 2 seconden vasthouden start de downloadstand.

| Waar | KEY1 | Lang KEY1 | KEY2 |
|---|---|---|---|
| Klok | menu | volgend kleurenthema | volgende wijzerplaat (lang: volgende cijferstijl, of je sneltoets) |
| Menu | openen | openen | volgende |
| Lijsten | volgende regel | details (wifi), toevoegen of vergeten (Bewaarde wifi) | terug |
| Infrarood | versturen | terug | volgende functie |
| Google TV | versturen | terug (niet verbonden: opnieuw koppelen) | volgende functie |
| Chromecast | versturen, apparaat kiezen | terug | volgende functie, volgend apparaat |
| Knop leren | volgende knop | volgende knop | terug |
| Memo | opnemen / stop | afspelen | terug |
| Weer | nu bijwerken | volgende: hoogste en laagste, gevoel, wind, regen | terug |
| Stopwatch | start / stop | ronde / wissen | terug |
| Timer | start / pauze | andere tijd | terug |
| Pomodoro | start / stop | volgende keuze | terug |
| Teller | +1 | op nul; op nul: volgende keuze | terug |
| Dobbelen | gooien | volgende keuze | terug |
| Trackers | zoeken | tag negeren | terug |
| Instellingen | wijzigen | terug | volgende |

**`launcher`** werkt zoals [Launcher](https://github.com/bmorcelli/Launcher) van bmorcelli op de StickS3:
- **KEY1** gaat naar de volgende wijzerplaat, menukeuze, instelling of optie, **KEY2** naar de vorige.
- **Lang KEY1** kiest, schakelt, start en stopt, en opent op de klok het menu.
- **Lang KEY2** gaat één scherm terug.
- Valt er niets te bladeren, dan doet kort KEY1 hetzelfde als lang, en is KEY2 voor extra's. Memo: afspelen. Stopwatch: ronde of wissen. Trackers: tag negeren.
- Timer en Pomodoro: een andere tijd kiezen kan alleen als hij stilstaat.
- Teller: **KEY1** telt altijd, en **KEY2** haalt er een af.
- **Aan/uit-knop:** een druk doet niets (hij stopt wel de wekker). Houd hem 3 seconden vast en laat los om StickDesk uit te zetten.

Deze set vervangt `desk`, waar de aan/uit-knop een scherm terugging. Gebruikte je `desk`, dan heb je na het bijwerken `launcher`.

**Aan/uit-knop bij `default` en `launcher`:** vasthouden start nooit de downloadstand, ook niet als StickDesk slaapt of uit staat; de webflasher regelt dat zelf via USB. Slaapt StickDesk (scherm uit), dan wekt een druk op deze knop hem bij `default`; bij `classic` en `launcher` herstart StickDesk en gaat een lopende Pomodoro door. Daar gaat wekken sneller met KEY1 of KEY2. Heeft de voedingschip firmware ouder dan 6 (onderaan de instellingenpagina, `PM1 hardware.firmware`), dan zet niet vasthouden maar **dubbel drukken** StickDesk uit.

## Chromecast
![Het scherm Chromecast](docs/img/chromecast.png)

Bedient via wifi wat er gecast wordt, welke telefoon of app het ook startte: start/pauze, 10 seconden terug, 30 seconden verder en stoppen met casten. Met de laatste knop kies je een ander apparaat.

- De Chromecast moet op een van de bewaarde wifi-netwerken zitten. Dat hoeft niet het sterkste te zijn: StickDesk onthoudt op welk netwerk hij zat en gaat daar eerst heen. Is hij er niet, dan zoekt StickDesk op de andere bewaarde netwerken in de buurt, het sterkste eerst en hotspots als laatste.
- Zijn er meer netwerken bewaard, dan kan onderaan de apparatenlijst **Andere wifi** staan. Daarmee zoek je op het volgende netwerk.
- Bij één enkel apparaat verbindt het vanzelf. Zijn er meer, dan kies je er één; de volgende keer gaat StickDesk daar meteen naartoe.
- Een grijze knop kan nu niet: er speelt niets, of de app staat het niet toe. Spoelen werkt bij de meeste live-uitzendingen niet.
- **Stop casten** sluit de app op de Chromecast.
- De eerste keer verbinden duurt een paar seconden. Daarna onthoudt StickDesk je router en de Chromecast, en hoeft hij die niet meer te zoeken.
- Na 45 seconden zonder knopdruk gaat het scherm uit, maar de verbinding blijft tot 1 minuut na je laatste druk staan, ook als je teruggaat naar de klok. Op de instellingenpagina kun je daar 3 of 10 minuten van maken. StickDesk slaapt dan niet, dus dat kost veel batterij. Schermen die de radio nodig hebben, zoals Wifi-scan, verbreken de verbinding.
- Tot een uur nadat je een verbonden Chromecast hebt gebruikt, verbindt StickDesk alvast als je hem wekt. Een mislukte poging start dat uur niet, en lukt alvast verbinden niet, dan stopt het daarmee tot je Chromecast weer gebruikt.
- Zolang StickDesk verbonden is, staat er linksboven in het menu een klein Chromecast-icoon, op de plek van de accu.
- Onder 15% batterij blijft StickDesk niet verbonden en verbindt het ook niet alvast.
- Getest op een echte Chromecast.

## Weer
![De app Weer: zon, regen en sneeuw, en de hond die het weer ververst](docs/img/weather.gif)

![Het weer bij verschillende temperaturen, liggend en staand](docs/img/weather-screens.png)

- **Vul eerst je plaats in**, op de instellingenpagina bij **Systeem**: typ een plaatsnaam, druk op **Zoek** en kies hem uit de lijst, of vul breedtegraad en lengtegraad in. Zoeken heeft internet nodig, dus open de pagina dan via je eigen wifi; je browser zoekt de naam op bij Open-Meteo. StickDesk toont je keuze bij **Instellingen, Plaats**. De schatting uit de tijdzone van je telefoon wordt niet voor het weer gebruikt.
- De achtergrondkleur volgt de temperatuur, in acht stappen van onder −10 °C tot 30 °C en hoger. Elk thema heeft eigen kleuren; Zwart-wit blijft zwart.
- De hond draagt een grijze trui bij 5 °C en lager, en een rode jas onder 0 °C.
- **Meer schermen:** houd **KEY1** ingedrukt (`launcher`: druk op **KEY1** of **KEY2**, `default`: druk op **KEY2**) voor de hoogste en laagste temperatuur van vandaag, de gevoelstemperatuur, de wind, de kans op regen of sneeuw, en terug naar de temperatuur. Elk scherm toont grote getallen, een advies en nog een feit. De stippen in de balk laten zien waar je bent.

  ![Hoogste en laagste, gevoelstemperatuur, wind en regen, liggend en staand](docs/img/weather-more.png)

- De kleur van die schermen zegt hoe erg het is: bij wind van groen naar rood, bij regen van droog naar zeer waarschijnlijk. De gevoelstemperatuur heeft de kleuren van de temperatuur. De kans op regen geldt voor dit uur; "weer droog" betekent minstens twee droge uren achter elkaar.
- Onderaan het hoofdscherm staan de komende uren, elk in de eigen kleur.
- StickDesk ververst het weer elke 30 minuten, ook als het slaapt. Kijk je een tijd niet naar het weer, dan steeds minder vaak, tot elke 3 uur; zodra je kijkt, gaat het weer gewoon verder. Bij **Apps** op de instellingenpagina kies je elke 15 minuten, elk uur, elke 3 uur of alleen bij openen. Vaker kost meer accu.
- Met **Nachtrust** aan ververst het niet van 23 tot 7 uur. **KEY1** in de app (`launcher`: **lang KEY1**) werkt het weer altijd meteen bij: het weer blijft in beeld en de hond toont puntjes zolang het bezig is, daarna een vinkje of een kruisje. Op de andere weerschermen staan die onderaan.
- Zonder wifi gaat het verder met de laatste verwachting, tot ongeveer een dag. Staat er een tijd achter het weer, zoals "Regen · 14:05", dan is het sindsdien niet bijgewerkt. Is je wifi niet te vinden, dan probeert StickDesk het steeds minder vaak, tot elke 2 uur, totdat je de app opent.
- Zet je de app uit in het menu, dan stopt ook het verversen, behalve als het je sneltoets is.
- °C of °F kies je bij **Instellingen, Temperatuur**, en km/u, m/s of mph bij **Instellingen, Windsnelheid**. Het weer beweegt ook op de accu als **Beweging** alleen aan de lader mag. Het stopt onder 20% accu, of met Beweging uit.
- Het weer komt van [Open-Meteo](https://open-meteo.com/) (CC BY 4.0). StickDesk stuurt je plaats, afgerond op ongeveer 1 km, en verder niets over jou. Net als elke website ziet het ook je IP-adres.

## Pomodoro
![De Pomodoro-timer](docs/img/pomodoro-timeline.png)

- **KEY1** (`launcher`: **lang KEY1**) start en stopt. Na een stop gaat hij verder waar hij was.
- **Lang KEY1** (`launcher`: **KEY1** of **KEY2** als hij stilstaat, `default`: **KEY2** als hij stilstaat) kiest de volgende keuze: 25/5, 50/10 of 90/15 minuten werk en pauze. De tijd begint dan opnieuw.
- **KEY2** (`default`: **lang KEY1**, `launcher`: **lang KEY2**) gaat terug naar het menu.
- De pauze begint vanzelf. Na de pauze wacht StickDesk tot je weer start. De ring om de tijd vult zich van bovenaf met de klok mee: eerst het werk, dan de pauze in een eigen kleur.
- De drie keuzes wijzig je op de instellingenpagina bij **Apps**, Pomodoro: 1 tot 99 minuten.

## Teller
![Teller: 7 van 10 herhalingen in set 1 van 3](docs/img/counter.png)

- **KEY1** telt er een bij, in elke knoppenset.
- **Lang KEY1** (een seconde; `default`: **lang KEY2**, 1,2 seconde) zet de teller op nul. Staat hij op nul, dan kiest lang KEY1 (`default`: een druk op **KEY2**) de volgende: gewoon tellen (**+1**) of een van drie voorkeuzes, zoals **10×3**: 10 herhalingen in 3 sets.
- Bij een voorkeuze piept StickDesk een keer als een set vol is en laat het zien welke set nu komt. Druk gewoon op KEY1 voor de eerste herhaling. Na de laatste set piept het drie keer; de volgende druk begint weer bij 1. Met **Geluid** uit blijft het stil.
- De ring heeft een vak per set. Bij gewoon tellen zijn het tien vakken. Elk volgend tiental vult ze opnieuw in een andere tint van dezelfde kleur; er zijn drie tinten, om de beurt.
- **KEY2** gaat terug naar het menu. Bij `default` en `launcher` haalt **KEY2** een druk weg, bij `launcher` ook na het op nul zetten. Terug ga je bij `default` met **lang KEY1** en bij `launcher` met **lang KEY2**.
- De voorkeuzes wijzig je op de instellingenpagina bij **Apps**, Teller: 1 tot 99 herhalingen en 1 tot 10 sets. Doe je dat halverwege, dan maak je eerst de oude reeks af.
- Het scherm blijft na een druk 2 minuten aan. Wordt StickDesk wakker, dan staat Teller er weer met dezelfde stand, ook na een wekker. De druk op KEY1 die StickDesk wekt, telt ook mee. De stand blijft bewaard na een herstart en na uitzetten.

## Dobbelen
![Dobbelen, met twee stenen](docs/img/dice.png)

- **KEY1** (`launcher`: **lang KEY1**) gooit. De uitslag is helder; tijdens het rollen en voor de eerste worp is hij gedimd.
- **Lang KEY1** (`launcher`: **KEY1** of **KEY2**, `default`: **KEY2**) kiest de volgende: één steen, twee stenen, munt (K is kop, M is munt) of een getal van 1 tot 100.
- StickDesk onthoudt je keuze en de laatste uitslag tot het herstart of uitgaat.

## Uiterlijk
- **Thema** en **Cijfers** kies je bij Instellingen, of met lang drukken op de klok. Het thema kleurt ook het menu en alle apps. Nixie en Horizon houden hun eigen kleuren.
- **LCARS:** de wijzerplaten Dubbele console en Systemen lijken op de panelen uit Star Trek. Ze werken met elk thema; het thema LCARS geeft ze de kleuren uit de serie.
- **Oldschool:** zwarte puntjes op een groen scherm, zoals een telefoon van rond 2000. Pictogrammen, letters, labels en knoppenuitleg doen mee, en menu en apps hebben dezelfde statusbalk als in de andere thema's: pictogram, tijd en stippen. De wijzerplaat Stand-by hoort erbij, maar werkt met elk thema.
- **Geluidsstijl** (bij Instellingen) kiest hoe de knoppen klinken: Origineel of Oldschool. Oldschool geeft één toon voor elke knop, nog een keer als vasthouden gelukt is, en een hogere als een knop nu niets kan doen. Dit staat los van het thema. Wissel je, dan hoor je de nieuwe toon meteen, behalve als **Geluid** of **Knopgeluid** uit staat. Timer, wekker en Pomodoro klinken altijd hetzelfde.
- **Achtergrond:** Sterren, Golven, Sneeuw, Coderegen of Noorderlicht, op Toeren, Digitaal, Ringen en Woorden.
- **Beweging** loopt alleen als het scherm aan is en kost iets extra accu. Je kunt het uitzetten of alleen aan de lader toestaan. Onder 20% stopt het vanzelf. De beperking tot de lader geldt niet voor de app Weer, de grens van 20% wel. De korte bewegingen tussen schermen en het licht dat langzaam aan- en uitgaat werken altijd, behalve met Beweging uit: dan wisselt alles in één keer, en zie je ook de lijn bij lang drukken en het gedimde scherm voor het slapen niet.
- **Nachtrood** maakt het scherm van 23 tot 7 uur rood. Kies je 's nachts zelf een thema, dan blijft het uit tot de volgende nacht.

## Rechtop op je bureau
![Zes apps, rechtop](docs/img/upright.png)

Na een nieuwe installatie staat het beeld rechtop, op 90°. Bij een update blijft je eigen stand bewaard. Een andere stand kies je bij **Instellingen, Scherm draaien**, op StickDesk of in je browser. Elke wijzerplaat, het menu en elke app hebben een eigen indeling voor rechtop en liggend. De knoppen doen steeds hetzelfde:

**Autom. draaien** laat het beeld meedraaien als je StickDesk draait. Na een nieuwe installatie staat het aan, bijwerken houdt je keuze; wijzig het bij **Instellingen, Autom. draaien** of in je browser. **Scherm draaien** is dan niet te wijzigen en laat de huidige stand zien. Het beeld draait na een kwart seconde in de nieuwe stand. Het blijft staan zolang StickDesk beweegt, (bijna) plat ligt of meer dan 60° achterover leunt.

| Scherm draaien | KEY1 | KEY2 | Aan/uit |
|---|---|---|---|
| **0°** liggend | rechts van het scherm | boven | onder |
| **90°** rechtop | onder het scherm | rechts | links |
| **180°** liggend | links van het scherm | onder | boven |
| **270°** rechtop | boven het scherm | links | rechts |

- Aan de USB-kabel blijft de klok aan; na een minuut zonder knopdruk wordt hij gedimd. Op de accu gaat het scherm gewoon uit.
- De groene led brandt alleen tijdens het laden en gaat uit als de accu vol is. Leg je een slapende StickDesk aan de lader, dan blijft het scherm uit en gaat alleen de led aan.

## Optillen en stappen
- **Optillen wekt** zet het scherm aan als je StickDesk optilt en draait. Het heeft drie standen: normaal, gevoelig en extra (standaard). Met Nachtrust aan staat het 's nachts uit, net als trackerscans en het verversen van het weer. Kies een lagere stand als StickDesk te vaak aangaat.
- **Stappen** tellen vanaf ongeveer 8 stappen achter elkaar, ook als StickDesk slaapt.

## Infrarood
- Getest met een Samsung UE47ES7200 en een LG-tv. De andere merken gebruiken bekende codes, maar zijn nog niet geprobeerd.
- Tv-merk wijzigen (Instellingen) stuurt meteen aan/uit van dat merk. Gaat je tv aan of uit, dan is dat het goede merk.
- Richt de kant met de IR-led (waar je het licht ziet) op de tv.
- Leren: houd de afstandsbediening op ongeveer 30 cm en druk kort. Bij Samsung, LG en de meeste andere merken is één keer genoeg, bij de rest twee keer.
- Leren: een groen bolletje bij een knop betekent dat je eigen code gebruikt wordt.
- Een Google TV-kastje heeft geen infrarood: gebruik **Google TV** in het menu (bluetooth).

## Licentie
MIT, zie [LICENSE](LICENSE). Het oorspronkelijke StickWatch is van Badwordz. Lettertypen en bibliotheken hebben hun eigen licentie, zie [THIRD_PARTY.md](THIRD_PARTY.md).
