# E05 · Vychýlení a návrat ponořeného bloku

[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v51/Vychyleni.html) · [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v51/Vychyleni.mp4) · [Graf](https://github.com/JendaNDT/FluidJenda/releases/download/v51/Vychyleni.jpg) · [Data a výchozí stavy](https://github.com/JendaNDT/FluidJenda/releases/download/v51/Vychyleni-data.zip) · [Zopakování](../../Lab/Excursion/README.md)

**Při vychýlení o 2,5 mm záleželo na směru pohybu i pět sekund po návratu.** Ve všech čtyřech výchozích stavech působila větší síla vzhůru na blok, který se nejprve zvedl a vrátil se shora. Rozdíl oproti opačnému pohybu činil průměrně 0,565 N. Z toho 0,523 N připadalo na rozdíl sil na spodní stěně.

## Co jsme oddělili

Ve [v50](Priprava-v50.md) se obě původní dráhy lišily také délkou přípravy. Proto jsme nyní každý ze čtyř stavů při 50 % příspěvku stěn zkopírovali sedmkrát. Ve všech kopiích jednoho stavu začíná všech 13 122 částic se shodnými polohami i rychlostmi. Jedna kopie zůstává bez pohybu bloku. V dalších ho zvedneme nebo spustíme o 0,5, 1 či 2,5 mm a vrátíme. Každé porovnání používá stejný výchozí stav, stejný čas od začátku a stejný kontaktní odstup.

Ponořený blok měří 150 × 150 × 90 mm. Začíná a končí 47,5 mm nade dnem. V klidné vodě je teoretický vztlak 19,86525 N. Při pohybu měříme celkovou svislou sílu vody na pevně vedený blok včetně dynamických účinků. Pro každou polovinu pohybu trvající 0,15 s používáme plynulý průběh 3t² − 2t³, kde t roste od 0 do 1. Na začátku, v krajní poloze i při návratu má blok nulovou rychlost. Pak zůstává na místě pět sekund. Rychlosti vody po celou dobu zachováváme podle výpočtu.

## Jak dlouho rozdíl přetrval

Každá buňka uvádí průměr ze čtyř výchozích stavů v N. V každém okně nejprve zprůměrujeme sílu za 100 ms pro každý běh zvlášť. Poté určíme velikost rozdílu mezi opačnými pohyby nebo velikost změny proti nehybné kontrole. Čas počítáme od návratu.

| Výchylka | Rozdíl 0–0,1 s | Rozdíl 0,9–1 s | Rozdíl 4,9–5 s | Změna proti kontrole 4,9–5 s |
|---|---:|---:|---:|---:|
| 0,5 mm | 0,019 | 0,059 | 0,080 | 0,041 |
| 1 mm | 0,081 | 0,121 | 0,063 | 0,042 |
| 2,5 mm | 0,634 | 0,665 | 0,565 | 0,282 |

U nejmenší výchylky se průměrný rozdíl s časem zvětšil. Po pěti sekundách byl dokonce větší než u 1 mm. Ze tří zvolených velikostí proto nelze určit konkrétní mez, pod kterou vliv pohybu zmizí.

## Co ukázaly jednotlivé kopie při 2,5 mm

Všechny síly jsou průměry za posledních 100 ms v N. Původní příjezd označuje historii vody před pořízením kopií. Názvy pohybů označují první směr až po zkopírování.

| Původní příjezd | Odstup | Bez pohybu | Nejdřív nahoru | Nejdřív dolů | Rozdíl pohybů |
|---|---:|---:|---:|---:|---:|
| Shora | 4,8 mm | 20,625 | 20,754 | 20,109 | 0,645 |
| Zdola | 4,8 mm | 16,901 | 17,282 | 16,863 | 0,419 |
| Shora | 3,8 mm | 20,263 | 20,539 | 19,709 | 0,830 |
| Zdola | 3,8 mm | 16,372 | 16,674 | 16,310 | 0,364 |

Při původním příjezdu shora a odstupu 3,8 mm se síla po pohybu nejdřív nahoru proti kontrole zvýšila o 0,276 N. Při opačném pohybu klesla o 0,554 N. To vysvětluje rozdíl 0,830 N mezi oběma pohyby. Rozdíly počítáme před zaokrouhlením.

V průměru přes čtyři dvojice se síla na spodní stěně zvýšila o 0,523 N a síla tlačící shora zeslábla o 0,042 N. Při jiném rozkladu téže výslednice připadlo 0,552 N na přímý kontakt a 0,013 N na korekci hustoty. Jde o dvě členění stejného rozdílu 0,565 N. Samotné rozdělení sil ještě neurčuje fyzikální příčinu.

## Ověření a omezení

Na CPU mimo Unreal Engine jsme spočítali 28 běhů po 2 544 krocích délky 1/480 s. Kontrolovali jsme zachování 13,122 l vody, kolize s blokem, čas a součty impulsů. Do tabulek jsme uložili 8 904 snímků, každý po osmi krocích. Zkouška používá výchozí laboratorní nastavení a nemění fyziku pluginu.

Výsledek dokládá citlivost simulace na předchozí pohyb i při stejné výchozí vodě. Zkoušeli jsme jen čtyři konkrétní stavy a pět sekund po návratu. Přetrvávající rozdíl nelze automaticky považovat za trvalou chybu ani jím vysvětlit celý rozdíl mezi původními příjezdy ve v50.

## Další pokus

Větší vychýlení při stejné době znamená i vyšší rychlost. Proto zachováme 2,5 mm a prodloužíme jednu cestu z 0,15 s na 0,30 a 0,60 s. Každý pohyb porovnáme s nehybnou kopií ve stejném čase a znovu změříme rozdíl na spodní stěně po pěti sekundách držení.

[Průběhy](vychyleni/traces.csv) · [Změny proti kontrole](vychyleni/cases.csv) · [Dvojice a rozklad sil](vychyleni/pairs.csv) · [Souhrn](vychyleni/summary.csv)
