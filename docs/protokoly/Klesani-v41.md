# E05 · Deset sekund pod hladinou

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v41/Klesani.mp4) · [Přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v41/Klesani.html) · [Přehled posunů](https://github.com/JendaNDT/FluidJenda/releases/download/v41/Klesani.jpg) · [Opakování pokusu](../../Lab/Sinking/README.md)

**Ve všech čtyřech bězích blok po druhé sekundě ještě klesl.** Za osm sekund přidal k poklesu 0,23 až 1,90 mm. V samotné poslední sekundě už tři běhy vykázaly pokles jen o 0,019 až 0,044 mm. Po příjezdu zdola při odstupu 3,8 mm se blok dokonce o 0,012 mm zvedl. Na konci zůstával 39,55 až 41,88 mm nade dnem.

## O kolik blok ještě klesl

V [předchozím měření](Hloubka-v40.md) jsme blok sledovali dvě sekundy po uvolnění. Ve stejné hlubší nádrži jsme tentokrát nechali výpočet pokračovat dalších osm sekund. Příjezd označuje směr posledního přesunu před pětisekundovým držením. Při uvolnění byly ve všech čtyřech případech pod blokem 47,5 mm vody a nad blokem podle klidové hladiny 32,5 mm.

Všechny hodnoty v tabulce jsou v mm. Záporná změna znamená pokles. Poslední sekunda je už zahrnuta v intervalu 2–10 s. Odkazy vedou na jednotlivé průběhy.

| Příjezd a odstup | Posun 0–2 s | Změna 2–10 s | Posun 0–10 s | Jen 9–10 s | Mezera v 10 s |
|---|---:|---:|---:|---:|---:|
| [Shora, 4,8 mm](klesani/down-48.csv) | −3,717 | −1,902 | −5,618 | −0,044 | 41,882 |
| [Zdola, 4,8 mm](klesani/up-48.csv) | −5,859 | −0,296 | −6,154 | −0,037 | 41,346 |
| [Shora, 3,8 mm](klesani/down-38.csv) | −6,187 | −1,764 | −7,951 | −0,019 | 39,549 |
| [Zdola, 3,8 mm](klesani/up-38.csv) | −6,946 | −0,232 | −7,178 | +0,012 | 40,322 |

Při odstupu 4,8 mm se rozdíl poloh mezi oběma příjezdy změnil z 2,142 mm ve druhé sekundě na 0,536 mm v desáté. Při odstupu 3,8 mm se změnil z 0,759 na 0,773 mm. V této druhé dvojici se navíc obrátilo pořadí. Ve 2 s byl blok po příjezdu shora výš, kolem 4,8 s se křivky protnuly a v 10 s už byl níž.

## Pohyb bloku a proudění pod ním

Všechny rychlosti jsou v mm/s. První dva sloupce s čísly uvádějí průměrnou svislou rychlost bloku za první a poslední sekundu. Vedle je okamžitá rychlost na konci. U vody sledujeme průměr kvadratické střední rychlosti částic přímo pod blokem. Hodnota pro vodu zahrnuje pohyb ve všech směrech.

| Příjezd a odstup | Blok 0–1 s | Blok 9–10 s | Blok v 10 s | Voda 0–1 s | Voda 9–10 s |
|---|---:|---:|---:|---:|---:|
| Shora, 4,8 mm | −2,716 | −0,044 | −0,071 | 9,916 | 1,436 |
| Zdola, 4,8 mm | −5,637 | −0,037 | −0,072 | 14,959 | 1,567 |
| Shora, 3,8 mm | −4,906 | −0,019 | −0,063 | 14,061 | 0,985 |
| Zdola, 3,8 mm | −6,722 | +0,012 | +0,001 | 16,248 | 0,894 |

Blok může během sekundy změnit směr. Po příjezdu zdola při odstupu 4,8 mm urazil za první sekundu podle záznamu 7,028 mm a skončil o 5,637 mm níž. V poslední sekundě urazil 0,063 mm a klesl o 0,037 mm. Podrobnosti jsou v [měření po sekundách](klesani/seconds.csv) a v [souhrnu za delší úseky](klesani/summary.csv).

## Proč je pomalý pohyb zajímavý

Blok o rozměrech 150 × 150 × 90 mm vytlačuje při úplném ponoření 2,025 l vody. Při hustotě vody 1 000 kg/m³ a tíhovém zrychlení 9,81 m/s² vychází klidový vztlak 19,86525 N. Blok váží 2,356 kg a jeho tíha je 23,11236 N. V klidu by tedy měla zbývat síla 3,24711 N směrem dolů.

Tabulka ukazuje průměr za poslední sekundu v N. Sílu shora uvádíme jako velikost působení dolů. Odchylky porovnávají každou stěnu s tlakem v klidné vodě podle její aktuální hloubky pod objemovou hladinou. Výslednou sílu vody dostaneme odečtením horní síly od spodní.

| Příjezd a odstup | Zdola | Odchylka zdola | Shora | Odchylka shora | Síla vody |
|---|---:|---:|---:|---:|---:|
| Shora, 4,8 mm | 30,798 | +2,523 | 7,686 | −0,724 | 23,11229 |
| Zdola, 4,8 mm | 30,884 | +2,490 | 7,772 | −0,757 | 23,11226 |
| Shora, 3,8 mm | 30,884 | +2,091 | 7,772 | −1,156 | 23,11234 |
| Zdola, 3,8 mm | 30,868 | +2,243 | 7,755 | −1,004 | 23,11236 |

Ve všech čtyřech bězích působila voda zespodu silněji a shora slaběji, než odpovídá hydrostatickému odhadu. Větší část rozdílu připadla na spodní stěnu. Po odečtení tíhy zbývalo v průměru za poslední sekundu méně než 0,1 mN v absolutní hodnotě. To odpovídá malé změně rychlosti bloku během této sekundy. V přehrávači vyber **Síla → Odečíst tíhu bloku → 8–10 s** pro pohled na kratší výkyvy.

Samotná shoda síly vody s tíhou při téměř stálé rychlosti plyne z pohybové rovnice. Otevřenou otázkou je, proč k tak velké podpoře stačí tak pomalý pohyb. Z těchto měření nedokážeme oddělit odpor proudící vody od vlivu rozlišení a způsobu výpočtu kontaktu částic s blokem.

## Co jsme ověřili

- Nádrž má půdorys 330 × 270 mm. V každém běhu zůstalo 13 122 částic po 1 ml. Počáteční rozteč byla 10 mm, dosah odpuzování 9 mm a kontaktní odstup u podlahy 4,8 mm.
- Každý běh jsme počítali od naplnění. Všech 2 728 společných snímků včetně příjezdu, držení a dvou sekund po uvolnění souhlasí s v40 v toleranci 0,000001 v jednotkách jednotlivých sloupců. Při tomto přepočtu se navíc přesně shodoval obsah společné části CSV i všech 1 684 společných binárních řezů od příjezdu.
- Celkem jsme uložili 4 648 snímků včetně čtyř výchozích stavů. Výpočet proběhl ve 37 152 krocích po 1/480 s. Kontrola sleduje rozestupy částic a porovnává impuls výsledné síly se změnou hybnosti za každou ze 40 měřených sekund.

Výpočet běžel na CPU mimo Unreal Engine. Blok se mohl pohybovat jen svisle. U každé kombinace máme jednu historii pohybu. Deset sekund nestačí k určení trvalé rovnováhy. Výchozí parametry jádra jsme zachovali.

## Další pokus

Při uvolnění změnit pouze hmotnost bloku. Ke stejným čtyřem výchozím stavům přidat blok o hmotnosti vytlačené vody (2,025 kg) a stejně velký blok o 331 g lehčí než vytlačená voda (1,694 kg). Těžší varianta v41 má o 331 g víc. V klidné vodě tak čekáme nulovou výslednou sílu a dvě stejně velké síly opačných směrů. Porovnat první impulsy, posun po dvou a deseti sekundách a odchylky na obou stěnách, dokud jsou bloky plně ponořené. Zjistíme, jak citlivě model reaguje na změnu zatížení při stejné historii vody.
