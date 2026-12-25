![StickWatch, smartwatch-firmware voor de M5Stack StickS3](docs/img/banner.jpg)

# StickWatch

Een smartwatch voor de **M5Stack StickS3**, liggend op je pols. Met negen wijzerplaten, acht kleurenthema's, bewegende achtergronden, defensieve wifi- en bluetooth-hulpmiddelen, een tv-afstandsbediening en meer. In het Nederlands en Engels.

[English](README.md)

![De negen wijzerplaten](docs/img/faces.gif)

![Bewegende achtergronden](docs/img/motion.gif)

## Installeren
Open **https://ptyskju.github.io/StickWatch-Ptyskju-version/** in Chrome of Edge op een computer en kies Install. Zo bijwerken bewaart je instellingen, zolang je "erase device" niet aanvinkt.

De pagina wordt door de GitHub Action gebouwd bij elke merge naar `main`, of met de hand via **Actions, Firmware, Run workflow**. Zie [Builds and releases](README.md#builds-and-releases).

Dit is een fork van [StickWatch van Badwordz](https://github.com/Badwordz/StickWatch).

Dit vervangt de firmware op je StickS3. De fabrieksfirmware zet je terug via de website van M5Stack, [burner.m5stack.com](https://burner.m5stack.com/).

Wordt de StickS3 niet gevonden? Houd de resetknop aan de zijkant ongeveer 2 seconden ingedrukt tot de groene led knippert. Blijft het scherm na het installeren zwart, druk dan een keer kort op de aan/uit-knop.

## Eerste keer starten
1. Scan de QR-code op het horloge met je telefoon.
2. Kies je wifi-netwerk op de pagina die opent en vul het wachtwoord in.
3. Het horloge zet de tijd goed. Tijdzone, 12- of 24-uursklok, taal en een globale plaats komen van je telefoon.

De taal wijzig je later bij Instellingen, Taal.

## Instellen in je browser
Open op het horloge **Instellingen, Wifi koppelen** en scan de QR-code. Tik op de pagina bovenaan op **Instellingen** (of ga naar `http://192.168.4.1/settings`).

- Alles uit het instellingenmenu staat er, plus de wijzerplaat, wektijd en wekdagen, je stappendoel en je plaats voor zonsopkomst en -ondergang. Wijzigingen gelden meteen.
- Bij **Menu** zet je functies uit die je niet gebruikt. Ze verdwijnen uit het menu op het horloge; Instellingen blijft altijd staan. Trackers verbergen stopt het zoeken op de achtergrond niet, daarvoor is de schakelaar Trackers bij Systeem.
- De pagina werkt zolang het koppelscherm open staat. Dat sluit 5 minuten na je laatste wijziging.

**Via je eigen wifi:** is het horloge gekoppeld, ga dan naar **Instellingen, Web** en druk op KEY1. Op de regel verschijnt het IP-adres van het horloge; typ dat in de browser van een apparaat op hetzelfde netwerk. Ga gerust terug naar de klok, daar zie je wijzigingen meteen. Druk op de regel weer op KEY1 om het uit te zetten.

- Het gaat vanzelf uit 5 minuten nadat je de pagina voor het laatst opende of iets wijzigde, en als je een functie opent die de radio nodig heeft, zoals Wifi-scan. Het horloge blijft zolang wakker en dat kost accu.
- Er is geen wachtwoord: zolang het aan staat kan iedereen op je wifi de instellingen wijzigen. Je wifi-netwerken en wachtwoorden zijn daar niet te zien of te wijzigen.

## Knoppen
| Waar | KEY1 | Lang KEY1 | KEY2 |
|---|---|---|---|
| Klok | menu | volgend kleurenthema | volgende wijzerplaat (lang: ander lettertype) |
| Menu | openen | openen | volgende |
| Lijsten | volgende regel | details (wifi) | terug |
| Infrarood | versturen | terug | volgende functie |
| Google TV | versturen | terug (niet verbonden: opnieuw koppelen) | volgende functie |
| Knop leren | volgende knop | volgende knop | terug |
| Memo | opnemen / stop | afspelen | terug |
| Stopwatch | start / stop | ronde / wissen | terug |
| Timer | start / pauze | andere tijd | terug |
| Trackers | zoeken | tag negeren | terug |
| Instellingen | wijzigen | terug | volgende |

Lang KEY2 gaat vanuit elk ander scherm naar de klok.

## Uiterlijk
- **Thema** en **Cijfers** kies je bij Instellingen, of met lang drukken op de klok. Nixie en Horizon houden hun eigen kleuren.
- **Achtergrond:** Sterren, Golven, Sneeuw, Coderegen of Noorderlicht, op Toeren, Digitaal, Ringen en Woorden.
- **Beweging** loopt alleen als het scherm aan is en kost iets extra accu. Je kunt het uitzetten of alleen aan de lader toestaan. Onder 20% stopt het vanzelf.
- **Nachtrood** maakt het scherm van 23 tot 7 uur rood. Kies je 's nachts zelf een thema, dan blijft het uit tot de volgende nacht.

## Dragen
- Schijnt de infrarood-led tegen je arm? Draai de StickS3 om in de houder en zet **Scherm draaien** op de andere stand. Pols optillen draait dan mee en werkt alleen als het scherm rechtop staat.
- **Pols optillen** heeft drie standen: normaal, gevoelig en extra (standaard). Met Nachtrust aan staat het 's nachts uit. Kies een lagere stand als het horloge te vaak aangaat.
- **Stappen** tellen vanaf ongeveer 8 stappen achter elkaar, ook als het horloge slaapt.

## Infrarood
- Tv-merk wijzigen (Instellingen) stuurt meteen aan/uit van dat merk. Gaat je tv aan of uit, dan is dat het goede merk.
- Richt de kant met de IR-led (waar je het licht ziet) op de tv.
- Leren: houd de afstandsbediening op ongeveer 30 cm en druk kort. Bij Samsung, LG en de meeste andere merken is één keer genoeg, bij de rest twee keer.
- Leren: een groen bolletje bij een knop betekent dat je eigen code gebruikt wordt.
- Een Google TV-kastje heeft geen infrarood: gebruik het onderdeel Google TV (bluetooth).

## Licentie
MIT, zie [LICENSE](LICENSE). Lettertypen en bibliotheken hebben hun eigen licentie, zie [THIRD_PARTY.md](THIRD_PARTY.md).
