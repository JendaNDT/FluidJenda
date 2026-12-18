# v64 · Jak zní voda

[Poslech na PC](https://github.com/JendaNDT/FluidJenda/releases/download/v64/Zvuk.html) · [Stereo WAV](https://github.com/JendaNDT/FluidJenda/releases/download/v64/Zvuk.wav) · [Časové osy a zdroje](https://github.com/JendaNDT/FluidJenda/releases/download/v64/Zvuk-data.zip) · [Opakování](../../Lab/Sound/README.md)

Sedm osmivteřinových pokusů po 120 krocích za sekundu. Přepočet při 240 Hz a samostatně na síti se 40 místo 20 buňkami na metr dává celkem 21 běhů. Vstupy pro [laboratoř i hostitelskou hru](../../Source/FluidJendaLab/Public/SoundExperiments.h) jsou společné. Přehrávač ukazuje záznam s nákresy dějů. Výsledek je procedurální syntéza. Shodu s mikrofonní nahrávkou skutečné vody jsme neměřili.

| Začátek | Zdroj | Co se v pokusu děje |
|---|---|---|
| 0 s | Kapky | Jediný dopad v 0,5 s, poté mezi 2 a 5 s hustý déšť. Region potvrzuje dopady částic a předává jejich impulzy. |
| 8 s | Chůze | Předepsaný krok, hloubka z dotazu na vodu. Z 12 kontaktů je 6 v louži hluboké 4,5 cm. Při stání v proudu žádný nový krok. |
| 16 s | Potok | Řízená rychlost, hloubka 12 cm, šířka 48 cm. Dotaz poskytuje rychlost pro odhad průtoku a změnu rychlosti pro odhad turbulence. Ve 3 až 4 s proud stojí. Dva začátky. |
| 24 s | Vodopád | Předepsaných 36 l/s. Při změně spádu z 0,6 na 3 m vzroste příkon ρgQh z 212 na 1 059 W, podíl vzduchu z 28 na 65 %. Jeden trvající zdroj. |
| 32 s | Přelévání | Stejný profil do 280 ml/s a naplnění pro vodu, olej a med. Poměry tónu 1, 0,72 a 0,42 jsou návrh pro poslech. Pokus nepočítá pohyb nádoby ani skutečný průtok různě viskózních kapalin. |
| 40 s | Ponor | Předepsaná dráha ucha, vypočtená místní vlna s amplitudou 9 mm. Jeden vstup a jeden výstup z vody. Pásmo ±1,5 cm a prolnutí s časovou konstantou 65 ms potlačí přepínání u hladiny. |
| 48 s | Var | Tepelná komora v63 na bodu varu, ohřev 10 a 48 W. Změna hmotnosti páry určí výkon varu. Návrat kapek kondenzátu má vlastní test. |

## Zátěž při 1 000 dopadech za sekundu

V tabulce je započten i samostatný dopad před deštěm. Při prostorové blízkosti ve stejné krychli o hraně 25 cm se v jednom kroku sečtou impulzy kapek téhož materiálu, oblasti a vrstvy. Přerušení již spuštěného hlasu se započítává zvlášť.

| Hz | Rozteč | Dopady | Spuštěno | Sloučeno | Vynechané začátky | Přerušená doznívání | Maximum hlasů |
|---|---|---|---|---|---|---|---|
| 120 | 5 cm | 3 001 | 1 180 | 1 821 | 0 | 2 | 32 |
| 240 | 5 cm | 3 001 | 1 297 | 1 704 | 0 | 6 | 32 |
| 120 | 2,5 cm | 3 001 | 1 180 | 1 821 | 0 | 2 | 32 |

Generátor deště připravuje skupiny po dvou až čtyřech kontaktech. Při změně kroku se změní skupiny i polohy. Výsledek nelze zobecnit na rovnoměrný déšť. V samostatném testu 64 současných vzdálených kontaktů se 32 vynechá. Stejná čísla při jemnější síti u řízených vstupů sama o sobě nedokládají konvergenci fyziky.

## Kontroly

- [16 testů zvuku](../../Tests/Core/WaterSoundTests.cpp) ze 252 testů jádra. B4 porovnává v jednom sestavení posloupnosti identifikátorů i všechny vzorky zvuku při seskupení pevných kroků do 30, 60 a 120 FPS. T14 porovnává bajty uložené dešťové oblasti s odběrem a bez odběru. Oba testy prošly. Mezi Windows a Linuxem se porovnávají časové osy, pro špičku a RMS s absolutní tolerancí 0,0001.
- Jeden izolovaný dopad spustil jediný hlas. Duplicitní vstup, neplatný krok ani načtení uloženého kontaktu jej nezopakují. Trvalé zdroje se zapínají při 0,025 a vypínají pod 0,012 se změnou hlasitosti s časovou konstantou 60 ms.
- Stereo 48 kHz, 16 bitů. První nenulový vzorek nastal v prvním aktivním bloku po 0 až 8 vzorcích (nejvýše 0,167 ms od začátku bloku). Nejvyšší absolutní hodnota po měkkém omezení byla 0,663 při rozsahu do 1. Poslední blok všech 21 běhů je tichý a bez hlasů.
- Kontrola přehrávače v Chromiu bez sítě ověřila 35 poloh, počty hlasů, přehrání, opakování a přechod. Video má 840 snímků při 15 FPS a 56 s stereo AAC.

## Zbývá na Windows s UE5

[Postup v editoru a zabalené hře](../Start-UE5-v64.md). Změřit skutečné zpoždění včetně fronty a zařízení. Zkontrolovat pauzu, obnovu, změnu světa, nepravidelné snímky a výkon. Ověřit volitelné grafy a celý poslech. Měření z prvního bloku nepokrývá žádnou z těchto částí.
