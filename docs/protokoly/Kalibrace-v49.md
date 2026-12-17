# E05 · Kalibrace příspěvku stěn během prvních 100 ms

[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v49/Kalibrace.html) · [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v49/Kalibrace.mp4) · [Graf](https://github.com/JendaNDT/FluidJenda/releases/download/v49/Kalibrace.jpg) · [Data a výchozí stavy](https://github.com/JendaNDT/FluidJenda/releases/download/v49/Kalibrace-data.zip) · [Opakování pokusu](../../Lab/Calibration/README.md)

**Zatím ponecháváme 50 %.** Při tomto nastavení síla nejméně kolísala a měla nejmenší průměrnou absolutní odchylku od teoretického vztlaku. Přesto po příjezdu bloku zdola působila voda přibližně o 4 N slaběji než po příjezdu shora. Tento rozdíl by v klidné vodě při stejném ponoření měl zmizet.

## Jak jsme měřili

V [předchozím pokusu](Steny-v48.md) jsme zjistili, že vynechání příspěvku stěn bloku při výpočtu hustoty podstatně oslabí sílu vody. Nyní jsme zkoušeli menší změny. Procenta vyjadřují podíl plného příspěvku stěny k hustotě i jejímu gradientu. Při 40 a 60 % tak násobíme obě složky výchozího modelu s polovičním příspěvkem hodnotami 0,8 a 1,2. Nastavení mění pouze měřicí program.

Použili jsme [čtyři uložené stavy z v46](Gravitace-v46.md). Blok přijel shora nebo zdola. Nejmenší dovolený odstup středu částice od jeho povrchu byl 4,8 nebo 3,8 mm. Blok o rozměrech 150 × 150 × 90 mm jsme drželi zcela ponořený 47,5 mm nade dnem. Vytlačí 2,025 l vody. Při hustotě 1 000 kg/m³ a zrychlení 9,81 m/s² je teoretický vztlak v klidu **19,86525 N**.

Pro každou variantu jsme obnovili polohy 13 122 částic a jednou vynulovali rychlosti. Pak jsme na CPU mimo Unreal Engine nechali proběhnout 48 navazujících kroků po 1/480 s se čtyřmi iteracemi na krok. Gravitace, odpuzování blízkých dvojic, kolize i zrcadlení u stěn nádrže zůstaly zapnuté. V každém kroku zůstal objem vody 13,122 l.

## Výsledky za 100 ms

Měříme pouze svislou sílu vody na pevný blok. Kladné znaménko označuje sílu vzhůru. Každá hodnota je impuls za krok dělený jeho délkou. Čtyři výchozí stavy mají stejnou váhu.

| Příspěvek stěn | Průměrná síla (N) | Prům. absolutní odchylka (N) | Kolísání (N) | Rozdíl příjezdů (N) |
|---|---:|---:|---:|---:|
| 40 % | 18,446 | 2,889 | 2,681 | 3,855 |
| 50 % | 18,590 | 1,975 | 0,003 | 3,949 |
| 60 % | 18,706 | 3,658 | 3,880 | 3,759 |

Absolutní odchylku od klidového vztlaku počítáme v každém kroku, aby se kladné a záporné chyby vzájemně nevyrušily. Kolísání je průměr čtyř populačních směrodatných odchylek kolem vlastních průměrů jednotlivých průběhů. Rozdíl příjezdů je průměr velikostí rozdílů ve shodném kroku a při stejném odstupu.

Při 60 % byl rozdíl mezi příjezdy v průměru nejmenší. Současně síla nejvíc kolísala. V druhých 50 ms vychází při 60 % průměr 19,506 N, jen 0,360 N pod referencí. Průměrná absolutní odchylka za stejné období ovšem dosahuje 2,775 N.

| Příspěvek stěn | Odchylka 0–50 ms (N) | Odchylka 50–100 ms (N) | Kolísání 0–50 ms (N) | Kolísání 50–100 ms (N) |
|---|---:|---:|---:|---:|
| 40 % | 2,919 | 2,859 | 3,178 | 1,838 |
| 50 % | 1,974 | 1,975 | 0,002 | 0,003 |
| 60 % | 4,542 | 2,775 | 4,672 | 2,643 |

## Omezení a další krok

Všechny čtyři výchozí stavy vznikly při 50 %. Jen u zbývajících dvou variant se příspěvek skokově změnil. Nulování rychlostí ponechalo původní rozmístění částic. Naměřené kolísání proto zahrnuje i reakci na přepnutí a z tohoto pokusu nelze vybrat nejlepší hodnotu pro ustálenou vodu.

Příště nastavíme každou hodnotu už před naplněním nádrže a zachováme ji při příjezdu i držení bloku. Potom zopakujeme stejné měření 100 ms a porovnáme přesnost, kolísání i citlivost na směr příjezdu.

[Jednotlivé kroky](kalibrace/traces.csv) · [Porovnání příjezdů](kalibrace/history.csv) · [Výsledky po drahách](kalibrace/cases.csv) · [Souhrn](kalibrace/summary.csv)
