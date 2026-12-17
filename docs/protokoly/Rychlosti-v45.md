# E05 · Vliv počáteční rychlosti vody

[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v45/Rychlosti.html) · [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v45/Rychlosti.mp4) · [Přehled posunů](https://github.com/JendaNDT/FluidJenda/releases/download/v45/Rychlosti.jpg) · [Data v ZIP](https://github.com/JendaNDT/FluidJenda/releases/download/v45/Rychlosti-data.zip) · [Opakování pokusu](../../Lab/Velocity/README.md)

**Samotná rychlost vody při uvolnění bloku nevysvětluje rozdíl mezi příjezdy shora a zdola. Po deseti sekundách se jejich konečné polohy i po zásahu lišily o 3,144 mm při odstupu 4,8 mm a o 3,445 mm při odstupu 3,8 mm.**

## Co jsme změnili

V [pokusu v44](Prijezd-v44.md) jsme zjistili, že se plně ponořený blok po uvolnění pohybuje různě podle předchozí dráhy. Blok o hmotnosti 2,025 kg vytlačuje 2,025 l vody. V klidné vodě o hustotě 1 000 kg/m³ by se síla vztlaku a tíha rovnaly 19,86525 N.

Zopakovali jsme čtyři přípravy bez dalšího vychýlení. Blok přijel shora nebo zdola do výšky 47,5 mm nade dnem, kde jsme ho drželi 10,3 s. U každého příjezdu jsme použili dva odstupy středu částic od bloku, 4,8 a 3,8 mm. Odstup u dna zůstal 4,8 mm.

Těsně před uvolněním jsme vytvořili kopii každého stavu. V původním běhu jsme ponechali rychlosti vody. V kopii jsme jednou vynulovali všechny tři složky rychlosti každé částice. Jejich polohy, pořadí, čas i objem vody zůstaly stejné. Blok jsme v obou případech uvolnili z klidu. Potom se mohl pohybovat svisle a voda začala znovu proudit.

## Poloha bloku po deseti sekundách

Kladný posun znamená pohyb vzhůru. Změnu počítáme jako posun po vynulování minus původní posun. První dva sloupce hodnot jsou v mm, další dva v µm. Jeden mm má 1 000 µm. Maximum hledáme podle absolutní velikosti rozdílu mezi oběma průběhy při vzorkování 60 Hz a zachováváme jeho znaménko. Výpočty probíhají před zaokrouhlením.

| Odstup | Příjezd | Původní (mm) | Po zásahu (mm) | Změna v 10 s (µm) | Největší rozdíl (µm) | Čas maxima (s) |
|---|---|---:|---:|---:|---:|---:|
| 4,8 mm | Shora | +0,7404 | +0,8046 | +64,24 | +72,90 | 9,217 |
| 4,8 mm | Zdola | −2,3655 | −2,3393 | +26,15 | +38,32 | 4,917 |
| 3,8 mm | Shora | +0,3058 | +0,3120 | +6,21 | +60,49 | 7,167 |
| 3,8 mm | Zdola | −3,1251 | −3,1328 | −7,73 | +40,17 | 1,267 |

V přehrávači vyber **Posun** a stiskni **R**. Zelená čára se přesune na nulu a oranžová ukáže rozdíl v mikrometrech. Stiskem **2** zvětšíš první sekundu.

## Zůstal rozdíl mezi příjezdy?

Pro každý odstup odečítáme od polohy po příjezdu zdola polohu po příjezdu shora. Záporné číslo znamená, že po příjezdu zdola skončil blok níž. Poslední sloupec udává změnu tohoto rozdílu po zásahu.

| Odstup | Původní rozdíl (mm) | Po vynulování (mm) | Změna (mm) |
|---|---:|---:|---:|
| 4,8 mm | −3,1059 | −3,1440 | −0,0381 |
| 3,8 mm | −3,4309 | −3,4448 | −0,0139 |

Rozdíl mezi příjezdy se po vynulování mírně zvětšil. Při odstupu 4,8 mm se zvětšil o 38,08 µm a při 3,8 mm o 13,94 µm. V obou nastaveních blok po příjezdu shora skončil výš než při uvolnění a po příjezdu zdola níž. Stejný směr měl v každé dvojici i první výsledný impuls.

Z rozložení částic se při zásahu nic neztratilo. Pokud mají částice pod blokem například jiné rozestupy nebo jinak přiléhají k jeho stěnám, výpočet kontaktů na ně může reagovat i při nulové počáteční rychlosti. To je hypotéza pro další zkoušku.

## Jak rychle se voda opět pohne

V okamžiku zásahu klesla rychlost každé částice v kopii na nulu. Odebrali jsme tím vodě kinetickou energii a změnili její hybnost. První volný snímek končí po 16,67 ms. V tabulce uvádíme kvadratický průměr rychlostí všech částic (RMS) v mm/s a energii v mikrojoulech.

| Odstup | Příjezd | RMS před zásahem | Nejrychlejší částice | Odebraná energie (µJ) | RMS v 1. snímku původně | RMS v 1. snímku po zásahu |
|---|---|---:|---:|---:|---:|---:|
| 4,8 mm | Shora | 0,9279 | 11,622 | 5,649 | 1,5979 | 1,3538 |
| 4,8 mm | Zdola | 0,9966 | 8,915 | 6,517 | 4,2375 | 4,1654 |
| 3,8 mm | Shora | 0,9251 | 9,693 | 5,615 | 1,1155 | 0,7386 |
| 3,8 mm | Zdola | 0,8620 | 8,943 | 4,875 | 4,9639 | 4,9089 |

## První impuls a rychlost bloku

V prvním kroku o délce 1/480 s odečteme od impulsu vody impuls tíhy. Kladné znaménko znamená výsledný impuls vzhůru. Rychlost bloku je měřena až po osmi krocích. V přehrávači lze každý krok prohlédnout samostatně.

| Odstup | Příjezd | Původně (mN·s) | Po zásahu (mN·s) | Změna (mN·s) | Původní rychlost (mm/s) | Po zásahu (mm/s) |
|---|---|---:|---:|---:|---:|---:|
| 4,8 mm | Shora | +1,963805 | +1,963269 | −0,000536 | +3,28288 | +3,27878 |
| 4,8 mm | Zdola | −6,220996 | −6,220316 | +0,000681 | −10,67250 | −10,68254 |
| 3,8 mm | Shora | +0,948671 | +0,947495 | −0,001176 | +1,60565 | +1,60373 |
| 3,8 mm | Zdola | −7,322896 | −7,328691 | −0,005795 | −12,97432 | −12,97804 |

## Ověření a omezení

- Přípravu jsme v každém běhu porovnali s uloženými průběhy. U původního stavu jsme přehráli první volný snímek včetně všech osmi kroků. Pro zbytek původního průběhu používáme kontrolní data z [v43](Navrat-v43.md) a [v44](Prijezd-v44.md).
- Pro čtyři kopie jsme spočítali 2 400 nových volných snímků, tedy 19 200 kroků. Každý snímek kontrolujeme proti objemu 13 122 ml, poloze hladiny, kontaktům a změně hybnosti bloku. Celý výpočet proběhl na CPU mimo Unreal Engine.
- Obě předchozí dráhy se liší také délkou. Zkouška odděluje účinek rychlostí v okamžiku uvolnění při zachovaných polohách částic. Nevylučuje vliv dřívějšího proudění na jejich rozložení ani pozdější vliv proudění. Jednorázové zastavení je diagnostický zásah. Výchozí simulace jej nepoužívá.
- Každá dvojice představuje konkrétní simulovaný stav. Rozdíly v mikrometrech popisují výstupy výpočtu. Skutečná přesnost modelu vzhledem k fyzické nádrži zatím ověřena nebyla.

[Výchozí stavy](rychlosti/initial.csv) · [První impulsy](rychlosti/steps.csv) · [Přehled](rychlosti/overview.csv) · [Rozdíly příjezdů](rychlosti/history.csv) · [Časové intervaly](rychlosti/windows.csv) · [Snímky](rychlosti)

## Další zkouška

Po vynulování rychlostí podržet blok ještě jeden krok pevně a porovnat kopie s gravitací vody a bez ní. Změřit zvlášť impulsy kontaktů a korekcí hustoty na spodní a horní stěně. Uvidíme, jak velkou reakci vyvolá samotné rozložení částic i bez počátečního pohybu a bez nového gravitačního zrychlení. Vypnutí gravitace bude jen diagnostická zkouška.
