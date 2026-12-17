# E05 · Vliv směru příjezdu

[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v44/Prijezd.html) · [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v44/Prijezd.mp4) · [Přehled posunů](https://github.com/JendaNDT/FluidJenda/releases/download/v44/Prijezd.jpg) · [Měření v ZIP](https://github.com/JendaNDT/FluidJenda/releases/download/v44/Prijezd-data.zip) · [Návod k opakování](../../Lab/Arrival/README.md)

**Při odstupu částic 3,8 mm se blok bez dalšího vychýlení po příjezdu shora za deset sekund zvedl o 0,306 mm. Po příjezdu zdola o 3,125 mm klesl. Konečné polohy se lišily o 3,431 mm.** Blok byl v obou případech před uvolněním stejně hluboko a začínal s nulovou rychlostí.

## Proč měníme příjezd

Plně ponořený blok o rozměrech 150 × 150 × 90 mm vytlačí 2,025 l vody a váží 2,025 kg. V klidné vodě o hustotě 1 000 kg/m³ by při tíhovém zrychlení 9,81 m/s² byla tíha i vztlak 19,86525 N. Simulace má ukázat, jak blízko této rovnováze bude blok po předchozím pohybu.

V [pokusu v43](Navrat-v43.md) končil příjezd pohybem shora z 50 mm do výšky 47,5 mm nade dnem. V nových šesti bězích se blok vracel do stejného místa zdola ze 45 mm. Jeho dřívější dráha byla delší o 216 snímků, tedy 3,6 s. Porovnáváme proto dvě celé přípravy. Rozdíl nelze připsat jen směru posledního pohybu.

Po příjezdu držíme blok pět sekund a pro každý odstup rozdělíme stav vody do tří kopií. Kontrola zůstane na místě. Druhý blok zvedneme o 2,5 mm a vrátíme. Třetí spustíme o 2,5 mm a vrátíme. Všechny tři možnosti trvají 0,30 s. Bloky pak držíme dalších pět sekund, uvolníme je v čase 0 s a sledujeme deset sekund svislého pohybu.

## Kde blok skončil

Hodnoty v mm měříme od polohy při uvolnění. Kladné znaménko označuje pohyb vzhůru. Odstup je nejmenší povolená vzdálenost středu částice od bloku. U dna zůstává 4,8 mm. Počáteční rozteč částic je 10 mm a dosah odpuzování 9 mm.

| Odstup | Vychýlení | Shora | Zdola | Zdola − shora | Proti kontrole shora | Proti kontrole zdola | Rozdíl po odečtení kontrol |
|---|---|---:|---:|---:|---:|---:|---:|
| 4,8 mm | Bez vychýlení | +0,740 | −2,365 | −3,106 | 0,000 | 0,000 | 0,000 |
| 4,8 mm | Nahoru a zpět | +0,812 | −2,060 | −2,872 | +0,072 | +0,306 | +0,234 |
| 4,8 mm | Dolů a zpět | +0,231 | −2,266 | −2,498 | −0,509 | +0,099 | +0,608 |
| 3,8 mm | Bez vychýlení | +0,306 | −3,125 | −3,431 | 0,000 | 0,000 | 0,000 |
| 3,8 mm | Nahoru a zpět | +0,535 | −2,650 | −3,185 | +0,229 | +0,475 | +0,246 |
| 3,8 mm | Dolů a zpět | −0,166 | −2,997 | −2,831 | −0,471 | +0,128 | +0,600 |

Pro výpočet posledního sloupce nejprve od každé polohy odečteme polohu při stejném příjezdu a odstupu bez vychýlení. Potom od výsledku zdola odečteme výsledek shora. U kontrol vyjde nula z definice. Všechny rozdíly počítáme před zaokrouhlením.

Největší změnu proti kontrole způsobilo při porovnání obou příjezdů vychýlení dolů a zpět. Při odstupu 3,8 mm byl blok po příjezdu shora o 0,471 mm níž než jeho kontrola. Po příjezdu zdola byl o 0,128 mm výš než jeho kontrola. Stejná změna znaménka se objevila i při odstupu 4,8 mm.

## Kdy se pořadí obrátilo

Po příjezdu zdola se blok po vychýlení dolů a návratu dostal nejprve níž než jeho vlastní kontrola. Během první sekundy ji ale v obou případech předstihl. I poté byl pod výchozí polohou. Následující hodnoty měří rozdíl proti kontrole, nikoli výšku nad dnem.

| Odstup | Poslední záporný rozdíl | První kladný rozdíl | Rozdíl po 1 s |
|---|---:|---:|---:|
| 4,8 mm | −0,0026 mm v 0,583 s | +0,0093 mm v 0,600 s | +0,051 mm |
| 3,8 mm | −0,0177 mm v 0,217 s | +0,0143 mm v 0,233 s | +0,169 mm |

Přesný čas průsečíku leží mezi oběma snímky. V záznamu po příjezdu shora zůstala tato dráha pod kontrolou ve všech 600 volných snímcích. V přehrávači vyber **Dolů a zpět**, klávesou **R** odečti kontroly a stiskni **5**. Šipkami můžeš projít první sekundu po snímcích. Oranžová křivka při přechodu přes nulu ukazuje změnu pořadí po příjezdu zdola.

## Co se dělo při uvolnění

V posledních 0,2 s držení odečteme od průměrné síly vody tíhu. Uchycení tento rozdíl až do uvolnění vyrovnává. V prvním volném kroku o délce 1/480 s od impulsu vody odečteme impuls tíhy 41,386 mN·s. Znaménko výsledku určuje směr první změny rychlosti.

| Odstup | Vychýlení | Síla shora (N)¹ | Síla zdola (N)¹ | Impuls shora (mN·s)¹ | Impuls zdola (mN·s)¹ |
|---|---|---:|---:|---:|---:|
| 4,8 mm | Bez vychýlení | +0,935 | −2,982 | +1,964 | −6,221 |
| 4,8 mm | Nahoru a zpět | +1,102 | −2,530 | +2,303 | −5,243 |
| 4,8 mm | Dolů a zpět | +0,378 | −3,110 | +0,776 | −6,481 |
| 3,8 mm | Bez vychýlení | +0,460 | −3,520 | +0,949 | −7,323 |
| 3,8 mm | Nahoru a zpět | +0,816 | −3,163 | +1,702 | −6,582 |
| 3,8 mm | Dolů a zpět | −0,169 | −3,599 | −0,360 | −7,494 |

¹ Shora a zdola v této tabulce označují směr příjezdu. Všechny čtyři měřené veličiny už zohledňují tíhu.

### Rozklad rozdílu sil během držení

Každá hodnota je rozdíl mezi příjezdem zdola a shora v N. První dvojice rozlišuje spodní a horní stěnu. Horní stěna tlačí směrem dolů, proto její příspěvek obrací znaménko. Druhá dvojice dělí stejný výsledek na přímý kontakt a korekce hustoty. Každá dvojice dává po sečtení celkový rozdíl.

| Odstup | Vychýlení | Spodní stěna | Horní stěna | Kontakt | Korekce hustoty | Celkem |
|---|---|---:|---:|---:|---:|---:|
| 4,8 mm | Bez vychýlení | −3,072 | −0,845 | −4,011 | +0,094 | −3,917 |
| 4,8 mm | Nahoru a zpět | −2,798 | −0,834 | −3,649 | +0,017 | −3,632 |
| 4,8 mm | Dolů a zpět | −2,664 | −0,824 | −3,293 | −0,195 | −3,488 |
| 3,8 mm | Bez vychýlení | −3,318 | −0,661 | −3,476 | −0,503 | −3,979 |
| 3,8 mm | Nahoru a zpět | −3,325 | −0,654 | −3,610 | −0,370 | −3,979 |
| 3,8 mm | Dolů a zpět | −2,812 | −0,619 | −3,136 | −0,295 | −3,431 |

U obou kontrol vychází největší příspěvek z dolní stěny. Například při odstupu 3,8 mm činí rozdíl na spodní stěně −3,318 N a příspěvek horní stěny −0,661 N. Z rozdílu −3,979 N připadá na kontaktní část −3,476 N. Tento rozklad ukazuje, kde se liší impulsy v modelu. Sám neurčuje, jak velkou část výsledku způsobila numerická chyba.

## Ověření a omezení

- Přípravu až po snímek 669 včetně jsme porovnali s [v41](Klesani-v41.md). Na samostatných kopiích vody jsme přehráli první volný snímek neutrálního bloku z [v42](Hmotnost-v42.md) a zkontrolovali všech osm kroků pro oba odstupy.
- V nových šesti bězích jsme ověřili 5 508 snímků a 44 064 výpočetních kroků. Objem vody zůstal 13 122 ml. Nejmenší překrytí horní stěny podle objemové hladiny bylo 30,00 mm, podle bočního pásu 26,97 mm. Nejmenší vzdálenost středů částic byla 8,68 mm.
- Každá dvojice v43 a v44 má shodné předepsané polohy a rychlosti bloku od rozdělení do okamžiku uvolnění. Částice mezitím mohou mít jiné polohy a rychlosti. Měření na CPU mimo Unreal Engine neověřuje shodu se skutečnou vodou. Výchozí fyzika pluginu se nezměnila.

[Párová měření](prijezd/paired.csv) · [Šest nových běhů](prijezd/overview.csv) · [Časové intervaly](prijezd/windows.csv) · [První impulsy](prijezd/steps.csv) · [Jednotlivé snímky](prijezd)

## Další zkouška

Při uvolnění rozdělit každý kontrolní stav na dvě kopie. V jedné ponechat pohyb částic, ve druhé jednorázově vynulovat jejich rychlosti a zachovat polohy. Porovnat první impulsy a posuny. Tak ověříme, jak moc výsledek závisí na rychlostech, které si voda nese do okamžiku uvolnění. Vynulování rychlostí bude pouze diagnostický zásah do simulace.
