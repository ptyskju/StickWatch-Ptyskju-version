![StickWatch Ptyskju version, smartwatch-firmware voor de M5Stack StickS3](docs/img/banner.jpg)

# StickWatch Ptyskju version

Een smartwatch voor de **M5Stack StickS3**, liggend op je pols. Met elf wijzerplaten, negen kleurenthema's, bewegende achtergronden, defensieve wifi- en bluetooth-hulpmiddelen, een tv-afstandsbediening en meer. In het Nederlands, Engels en Pools.

[English](README.md) · [Polski](README.pl.md)

![De elf wijzerplaten](docs/img/faces.gif)

![Bewegende achtergronden](docs/img/motion.gif)

## Wijzigingen ten opzichte van het hoofdproject

Vergeleken met [StickWatch van Badwordz](https://github.com/Badwordz/StickWatch) 1.1.0:

| | Hoofdproject | Deze versie |
|---|---|---|
| **Instellingen** | Op het horloge, plus een paar op de koppelpagina | Ook in je browser, via het wifi van het horloge of je eigen wifi |
| **Menu en wijzerplaten** | Altijd alles | Zet functies en wijzerplaten uit die je niet gebruikt |
| **Pomodoro** | Niet aanwezig | Timer voor werk en pauze met drie keuzes die je in de browser wijzigt |
| **Dobbelen** | Niet aanwezig | Een of twee dobbelstenen, een munt of een getal van 1 tot 100 |
| **Knoppen** | Een vaste indeling | Twee knoppensets: `default`, zoals het hoofdproject, en `ptyskju-variation` |
| **Koppelpagina** | Vraagt ook wekker, stappendoel, taal, klok en plaats | Vraagt alleen het netwerk, de rest staat op de instellingenpagina |
| **Wijzerplaten en thema's** | Negen wijzerplaten, acht thema's | Twee extra wijzerplaten, Dubbele console en Systemen, en een LCARS-thema voor alle wijzerplaten die het thema volgen |
| **Firmware bouwen** | Met de hand | Door GitHub Actions, die ook de installatiepagina publiceert |

## Installeren
Open **https://ptyskju.github.io/StickWatch-Ptyskju-version/** in Chrome of Edge op een computer, kies een versie en druk op Install. Zo bijwerken bewaart je instellingen, zolang je "erase device" niet aanvinkt.

| Versie | Tv-bediening in het menu |
|---|---|
| **Google TV** | Volledige afstandsbediening via bluetooth, voor Google TV en Android TV |
| **Chromecast** | [Start, pauze, spoelen en stoppen](#chromecast) via wifi, voor elke Chromecast |

De rest is gelijk, ook Infrarood. Wisselen doe je door de andere versie te installeren zonder "erase device" aan te vinken: je instellingen blijven.

De pagina wordt door de GitHub Action gebouwd bij elke merge naar `main`, of met de hand via **Actions, Firmware, Run workflow**. Zie [Builds and releases](README.md#builds-and-releases).

Dit is een fork van [StickWatch van Badwordz](https://github.com/Badwordz/StickWatch).

Dit vervangt de firmware op je StickS3. De fabrieksfirmware zet je terug via de website van M5Stack, [burner.m5stack.com](https://burner.m5stack.com/).

Wordt de StickS3 niet gevonden? Maak hem bij de knoppenset `ptyskju-variation` wakker met KEY1, of zet hem aan, terwijl hij aan de USB-kabel zit, en probeer het opnieuw. Die set zet de downloadstand via de knop op slot. Volgens M5Stack gaat dat slot pas open als de voedingschip helemaal zonder stroom zit, dus ook niet als je `default` kiest of andere firmware installeert. Anders: houd de aan/uit-knop aan de zijkant ingedrukt tot de groene led knippert: ongeveer 2 seconden. Dat werkt als het horloge uit staat of slaapt. Blijft het scherm na het installeren zwart, druk dan een keer kort op de aan/uit-knop.

## Eerste keer starten
1. Scan de QR-code op het horloge met je telefoon.
2. Kies je wifi-netwerk op de pagina die opent en vul het wachtwoord in.
3. Het horloge zet de tijd goed. Tijdzone, 12- of 24-uursklok, taal en een globale plaats komen van je telefoon.

De taal wijzig je later bij Instellingen, Taal.

## Instellen in je browser

![De instellingenpagina: thema's, wijzerplaten en apps, elk met een voorbeeld](docs/img/settings-page.webp)

Open op het horloge **Instellingen, Wifi koppelen** en scan de QR-code. Tik op de pagina bovenaan op **Instellingen** (of ga naar `http://192.168.4.1/settings`).

- Alles uit het instellingenmenu staat er, plus de wijzerplaat, wektijd en wekdagen, je stappendoel en je plaats voor zonsopkomst en -ondergang. Wijzigingen gelden meteen.
- **Uiterlijk:** de pagina en alle voorbeelden krijgen de kleuren van het gekozen thema.
- **Wijzerplaten:** tik op een plaatje om die wijzerplaat nu te tonen. Zet er een uit en het horloge slaat hem over bij het wisselen. Er blijft er altijd minstens één aan.
- **Apps:** zet functies uit die je niet gebruikt. Ze verdwijnen uit het menu op het horloge; Instellingen blijft altijd staan. Wat bij een app hoort staat er direct onder: tv-merk, stappendoel, de drie Pomodoro-keuzes en de controle op trackers, die doorloopt als je de app Trackers uitzet.
- **Voorbeelden** laadt je telefoon of computer van de GitHub Pages van dit project, niet het horloge. Zonder internet, zoals vaak op het wifi van het horloge zelf, zie je eenvoudige plaatjes in de kleuren van het thema. De rest werkt gewoon.
- De pagina werkt zolang het koppelscherm open staat. Dat sluit 5 minuten na je laatste wijziging.

**Via je eigen wifi:** is het horloge gekoppeld, ga dan naar **Instellingen, Web** en druk op KEY1. Op de regel verschijnt het IP-adres van het horloge; typ dat in de browser van een apparaat op hetzelfde netwerk. Ga gerust terug naar de klok, daar zie je wijzigingen meteen. Druk op de regel weer op KEY1 om het uit te zetten.

- Het gaat vanzelf uit 5 minuten nadat je de pagina voor het laatst opende of iets wijzigde, en als je een functie opent die de radio nodig heeft, zoals Wifi-scan. Het horloge blijft zolang wakker en dat kost accu.
- Er is geen wachtwoord: zolang het aan staat kan iedereen op je wifi de instellingen wijzigen. Je wifi-netwerken en wachtwoorden zijn daar niet te zien of te wijzigen.

## Knoppen
KEY1 is de grote knop voorop. Houd je de StickS3 rechtop, dan zit KEY2 rechts en de aan/uit-knop links. Kies een knoppenset bij **Instellingen, Knoppen** of op de instellingenpagina, waar een tekening laat zien wat elke knop doet. In beide sets gaat **lang KEY2** vanuit elk ander scherm naar de klok, tenzij je een sneltoets kiest.

**Sneltoets:** **lang KEY2** kan in beide sets vanaf elk scherm een app naar keuze openen. Druk in die app nog eens lang om naar de klok te gaan. Of kies **Klok**: dan ga je altijd meteen naar de klok. Je kiest dit op de instellingenpagina bij **Knoppen**; het horloge toont alleen de huidige keuze, bij **Instellingen, Sneltoets**. Een app die je in het menu hebt uitgezet kan ook.

**`ptyskju-variation`**
- **KEY1** kiest, schakelt, start en stopt, en opent op de klok het menu. Lang indrukken doet niets.
- **KEY2** gaat naar de volgende wijzerplaat, menukeuze, instelling of optie. Bij Memo: afspelen. Stopwatch: ronde of wissen. Timer en Pomodoro: andere tijd, als hij stilstaat. Dobbelen: volgende keuze. Trackers: tag negeren.
- **Aan/uit-knop** gaat een scherm terug. Houd hem 3 seconden vast en laat los om het horloge uit te zetten.

**`default`** werkt zoals het hoofdproject. De aan/uit-knop herstart dan het horloge, dubbel drukken zet het uit en 2 seconden vasthouden start de downloadstand.

| Waar | KEY1 | Lang KEY1 | KEY2 |
|---|---|---|---|
| Klok | menu | volgend kleurenthema | volgende wijzerplaat (lang: sneltoets, of zonder sneltoets een ander lettertype) |
| Menu | openen | openen | volgende |
| Lijsten | volgende regel | details (wifi) | terug |
| Infrarood | versturen | terug | volgende functie |
| Google TV | versturen | terug (niet verbonden: opnieuw koppelen) | volgende functie |
| Chromecast | versturen, apparaat kiezen | terug | volgende functie, volgend apparaat |
| Knop leren | volgende knop | volgende knop | terug |
| Memo | opnemen / stop | afspelen | terug |
| Stopwatch | start / stop | ronde / wissen | terug |
| Timer | start / pauze | andere tijd | terug |
| Pomodoro | start / stop | volgende keuze | terug |
| Dobbelen | gooien | volgende keuze | terug |
| Trackers | zoeken | tag negeren | terug |
| Instellingen | wijzigen | terug | volgende |

**Aan/uit-knop bij `ptyskju-variation`:** vasthouden start nooit de downloadstand, ook niet als het horloge slaapt of uit staat; de webflasher regelt dat zelf via USB. Slaapt het horloge (scherm uit), dan herstart een druk op deze knop in beide sets het horloge; een lopende Pomodoro gaat door. Wekken gaat sneller met KEY1 of KEY2. Heeft de voedingschip firmware ouder dan 6 (onderaan de instellingenpagina, `PM1 hardware.firmware`), dan zet niet vasthouden maar **dubbel drukken** het horloge uit.

## Chromecast
![Het scherm Chromecast](docs/img/chromecast.png)

Alleen in de versie Chromecast. Bedient via wifi wat er gecast wordt, welke telefoon of app het ook startte: start/pauze, 10 seconden terug, 30 seconden verder en stoppen met casten. Met de laatste knop kies je een ander apparaat.

- Het horloge moet gekoppeld zijn met hetzelfde wifi-netwerk als de Chromecast.
- Bij een enkel apparaat verbindt het vanzelf. Zijn er meer, dan kies je er een; de volgende keer gaat het horloge daar meteen naartoe.
- Een grijze knop kan nu niet: er speelt niets, of de app staat het niet toe. Spoelen werkt bij de meeste live-uitzendingen niet.
- **Stop casten** sluit de app op de Chromecast.
- De eerste keer verbinden duurt een paar seconden. Daarna onthoudt het horloge je router en de Chromecast, en hoeft het die niet meer te zoeken.
- Na 45 seconden zonder knopdruk gaat het scherm uit, maar de verbinding blijft tot 10 minuten na je laatste druk staan, ook als je teruggaat naar de klok. Druk op een knop of draai je pols om verder te gaan. Dit kost extra batterij. Schermen die de radio nodig hebben, zoals Wifi-scan, verbreken de verbinding.
- Tot een uur nadat je een verbonden Chromecast hebt gebruikt, verbindt het horloge alvast als je het wekt. Een mislukte poging start dat uur niet, en lukt alvast verbinden niet, dan stopt het daarmee tot je Chromecast weer gebruikt.
- Zolang het horloge verbonden is, staat er linksboven in het menu een klein Chromecast-icoon.
- Onder 15% batterij blijft het horloge niet verbonden en verbindt het ook niet alvast.
- Getest op een echte Chromecast.

## Pomodoro
![De Pomodoro-timer](docs/img/pomodoro-timeline.png)

- **KEY1** start en stopt. Na een stop gaat hij verder waar hij was.
- **Lang KEY1** (`ptyskju-variation`: **KEY2** als hij stilstaat) kiest de volgende keuze: 25/5, 50/10 of 90/15 minuten werk en pauze. De tijd begint dan opnieuw.
- **KEY2** (`ptyskju-variation`: de aan/uit-knop) gaat terug naar het menu.
- De pauze begint vanzelf. Na de pauze wacht het horloge op KEY1. De balk toont links het werk en rechts de pauze.
- De drie keuzes wijzig je op de instellingenpagina bij **Apps**, Pomodoro: 1 tot 99 minuten.

## Dobbelen
![Dobbelen, met twee stenen](docs/img/dice.png)

- **KEY1** gooit. De uitslag is helder; tijdens het rollen en voor de eerste worp is hij gedimd.
- **Lang KEY1** (`ptyskju-variation`: **KEY2**) kiest de volgende: een steen, twee stenen, munt (K is kop, M is munt) of een getal van 1 tot 100.
- Het horloge onthoudt je keuze en de laatste uitslag tot het herstart of uitgaat.

## Uiterlijk
- **Thema** en **Cijfers** kies je bij Instellingen, of met lang drukken op de klok. Het thema kleurt ook het menu en alle apps. Nixie en Horizon houden hun eigen kleuren.
- **LCARS:** de wijzerplaten Dubbele console en Systemen lijken op de panelen uit Star Trek. Ze werken met elk thema; het thema LCARS geeft ze de kleuren uit de serie.
- **Achtergrond:** Sterren, Golven, Sneeuw, Coderegen of Noorderlicht, op Toeren, Digitaal, Ringen en Woorden.
- **Beweging** loopt alleen als het scherm aan is en kost iets extra accu. Je kunt het uitzetten of alleen aan de lader toestaan. Onder 20% stopt het vanzelf.
- **Nachtrood** maakt het scherm van 23 tot 7 uur rood. Kies je 's nachts zelf een thema, dan blijft het uit tot de volgende nacht.

## Dragen
- Schijnt de infrarood-led tegen je arm? Draai de StickS3 om in de houder en zet **Scherm draaien** op de andere stand. Pols optillen draait dan mee en werkt alleen als het scherm rechtop staat.
- **Pols optillen** heeft drie standen: normaal, gevoelig en extra (standaard). Met Nachtrust aan staat het 's nachts uit. Kies een lagere stand als het horloge te vaak aangaat.
- **Stappen** tellen vanaf ongeveer 8 stappen achter elkaar, ook als het horloge slaapt.

## Infrarood
- Getest met een Samsung UE47ES7200 en een LG-tv. De andere merken gebruiken bekende codes, maar zijn nog niet geprobeerd.
- Tv-merk wijzigen (Instellingen) stuurt meteen aan/uit van dat merk. Gaat je tv aan of uit, dan is dat het goede merk.
- Richt de kant met de IR-led (waar je het licht ziet) op de tv.
- Leren: houd de afstandsbediening op ongeveer 30 cm en druk kort. Bij Samsung, LG en de meeste andere merken is één keer genoeg, bij de rest twee keer.
- Leren: een groen bolletje bij een knop betekent dat je eigen code gebruikt wordt.
- Een Google TV-kastje heeft geen infrarood: gebruik de versie Google TV (bluetooth).

## Licentie
MIT, zie [LICENSE](LICENSE). Lettertypen en bibliotheken hebben hun eigen licentie, zie [THIRD_PARTY.md](THIRD_PARTY.md).
