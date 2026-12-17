# E05 · Návrat do stejné hloubky

[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v43/Navrat.html) · [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v43/Navrat.mp4) · [Přehled posunů](https://github.com/JendaNDT/FluidJenda/releases/download/v43/Navrat.jpg) · [Data v ZIP](https://github.com/JendaNDT/FluidJenda/releases/download/v43/Navrat-data.zip) · [Opakování pokusu](../../Lab/Return/README.md)

**Po vychýlení nahoru a návratu vystoupal blok za deset sekund o 0,535 mm. Po vychýlení dolů a návratu o 0,166 mm klesl. Obojí platí pro odstup částic 3,8 mm.** Blok před uvolněním vždy stál pět sekund na stejném místě. Každá trojice začínala ze společného stavu vody.

## Co měříme

Ve [v42](Hmotnost-v42.md) se kromě směru příjezdu lišila i délka přípravy. Tentokrát pro každý odstup uložíme celý stav po příjezdu shora a pěti sekundách držení. Z něj spustíme tři stejně dlouhé pokusy. V prvním necháme blok dalších 0,30 s na místě. Ve druhém ho během 0,15 s zvedneme o 2,5 mm a za stejnou dobu ho vrátíme. Ve třetím ho nejdřív spustíme o 2,5 mm níž a pak ho vrátíme nahoru. Směr v tabulkách vždy označuje první polovinu cesty.

Po těchto 0,30 s držíme blok dalších pět sekund s mezerou 47,5 mm nad dnem. Vodu necháme po celou dobu proudit. V čase 0 s blok uvolníme z klidu a sledujeme deset sekund jeho svislého pohybu. Kladné hodnoty posunu a rychlosti znamenají pohyb vzhůru.

Blok měří 150 × 150 × 90 mm a při úplném ponoření vytlačí 2,025 l vody. Váží 2,025 kg. V klidné vodě o hustotě 1 000 kg/m³ by se vztlak a tíha rovnaly 19,86525 N. Odstup v prvním sloupci je nejmenší povolená vzdálenost středu částice od povrchu bloku. U dna je vždy 4,8 mm. Částice mají počáteční rozteč 10 mm a dosah odpuzování 9 mm.

## Posun od uvolnění v mm

| Odstup | Pohyb | 0,25 s | 1 s | 2 s | 10 s | Proti kontrole v 10 s | Změna od 9 do 10 s |
|---|---|---:|---:|---:|---:|---:|---:|
| 4,8 mm | Bez vychýlení | +0,726 | +0,677 | +0,691 | +0,740 | 0,000 | −0,008 |
| 4,8 mm | Nahoru a zpět | +0,796 | +0,750 | +0,767 | +0,812 | +0,072 | +0,003 |
| 4,8 mm | Dolů a zpět | +0,227 | +0,236 | +0,237 | +0,231 | −0,509 | +0,002 |
| 3,8 mm | Bez vychýlení | +0,305 | +0,263 | +0,268 | +0,306 | 0,000 | +0,023 |
| 3,8 mm | Nahoru a zpět | +0,607 | +0,545 | +0,540 | +0,535 | +0,229 | 0,000 |
| 3,8 mm | Dolů a zpět | −0,117 | −0,115 | −0,133 | −0,166 | −0,471 | −0,003 |

Při odstupu 4,8 mm všechny tři bloky stoupaly. Rozdíl mezi polohami po obou vychýleních byl po deseti sekundách 0,581 mm. Při odstupu 3,8 mm se směry rozešly a rozdíl dosáhl 0,700 mm. Rozdíly počítáme před zaokrouhlením.

Kontrolní blok se po uvolnění také pohybuje. Rozdíl proti kontrole měří účinek vychýlení nad rámec tohoto pohybu při stejném odstupu. V přehrávači klikni na **Porovnat s kontrolou po uvolnění**. Pro výchozí hodnoty stiskni **R**. Změna za poslední sekundu ukazuje, proč poloha po deseti sekundách sama o sobě nedokládá ustálení.

## Posledních 0,2 s držení

Síly zdola a shora uvádíme jako kladné velikosti v N. Od síly zdola odečteme sílu shora a tíhu. Uchycení tento rozdíl při držení vyrovnává. Proudění je časový průměr kvadratického průměru rychlostí částic pod blokem ve všech třech směrech.

| Odstup | Pohyb | Zdola (N) | Shora (N) | Voda − tíha (N) | Proti kontrole (N) | Proudění (mm/s) |
|---|---|---:|---:|---:|---:|---:|
| 4,8 mm | Bez vychýlení | 26,905 | 6,106 | +0,935 | 0,000 | 1,270 |
| 4,8 mm | Nahoru a zpět | 27,044 | 6,076 | +1,102 | +0,167 | 0,786 |
| 4,8 mm | Dolů a zpět | 26,398 | 6,154 | +0,378 | −0,556 | 0,852 |
| 3,8 mm | Bez vychýlení | 26,492 | 6,167 | +0,460 | 0,000 | 0,525 |
| 3,8 mm | Nahoru a zpět | 26,828 | 6,146 | +0,816 | +0,356 | 1,022 |
| 3,8 mm | Dolů a zpět | 25,905 | 6,208 | −0,169 | −0,628 | 0,802 |

### Kde se síly liší

Při odstupu 3,8 mm po pohybu dolů a zpět přesáhla tíha sílu vody o 0,169 N. Po pohybu nahoru a zpět převážila voda o 0,816 N. Rozdíl mezi oběma drahami se dá rozložit dvěma způsoby. V každém sloupci od hodnoty pro pohyb nahoru a zpět odečítáme hodnotu pro pohyb dolů a zpět.

| Odstup | Spodní stěna (N) | Horní stěna se znaménkem (N) | Kontakt (N) | Korekce hustoty (N) | Celkem (N) |
|---|---:|---:|---:|---:|---:|
| 4,8 mm | +0,646 | +0,078 | +0,860 | −0,136 | +0,724 |
| 3,8 mm | +0,922 | +0,062 | +0,915 | +0,069 | +0,985 |

Součet obou stěn dává celkový rozdíl. Ke stejnému výsledku vede součet příspěvků přímého kontaktu a korekce hustoty částic. Při obou odstupech se nejvíce změnila síla na spodní stěnu. V rozkladu podle typu impulsu převládá kontakt. Hodnoty jsou zaokrouhlené až po výpočtu rozdílů.

## První okamžiky po uvolnění

V prvním kroku o délce 1/480 s odečítáme od impulsu vody impuls tíhy 41,386 mN·s. Výsledný impuls vydělený hmotností dává změnu rychlosti. První snímek zahrnuje osm kroků. Přehrávač umožňuje projít je jednotlivě pod hlavním grafem.

| Odstup | Pohyb | Voda (mN·s) | Po odečtení tíhy (mN·s) | Rychlost po 2,08 ms (mm/s) | Po 16,67 ms (mm/s) |
|---|---|---:|---:|---:|---:|
| 4,8 mm | Bez vychýlení | 43,350 | +1,964 | +0,970 | +3,283 |
| 4,8 mm | Nahoru a zpět | 43,689 | +2,303 | +1,137 | +3,807 |
| 4,8 mm | Dolů a zpět | 42,162 | +0,776 | +0,383 | +1,300 |
| 3,8 mm | Bez vychýlení | 42,335 | +0,949 | +0,468 | +1,606 |
| 3,8 mm | Nahoru a zpět | 43,088 | +1,702 | +0,841 | +2,845 |
| 3,8 mm | Dolů a zpět | 41,026 | −0,360 | −0,178 | −0,604 |

## Kontroly a omezení

- Přípravu až po snímek 453 včetně porovnáváme s [v41](Klesani-v41.md). Na samostatné kopii jsme ověřili i první volný snímek neutrálního bloku z v42 včetně osmi impulsů pro každý odstup.
- Šest nových běhů obsahuje celkem 5 508 snímků a 44 064 kroků. Objem vody zůstal 13 122 ml. Nejmenší překrytí horní stěny podle objemové hladiny bylo 30,00 mm, podle bočního pásu 28,13 mm. Nejmenší naměřená vzdálenost středů částic byla 8,72 mm.
- Každá trojice má vlastní společný start. Mezi odstupy se mění i výchozí stav částic. Výsledky vypovídají o těchto šesti simulacích na CPU. Samy nerozliší vliv zbytkového proudění a numerické chyby kontaktu. Chybí srovnání s fyzickou nádrží a během v Unreal Enginu. Výchozí fyziku jsme nezměnili.

[Přehled šesti běhů](navrat/overview.csv) · [132 časových intervalů](navrat/windows.csv) · [64 kroků včetně kontrol](navrat/steps.csv) · [Jednotlivé snímky](navrat)

## Další zkouška

Zopakovat stejnou trojici po společném příjezdu zdola. Pro každý odstup porovnat rozdíly proti vlastní kontrole s v43. Tak zjistíme, nakolik výsledek závisí na stavu vody ještě před vychýlením.
