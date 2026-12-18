# E05 · Vliv rychlosti a závěr zkoušek vztlaku

[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v52/Tempo.html) · [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v52/Tempo.mp4) · [Graf](https://github.com/JendaNDT/FluidJenda/releases/download/v52/Tempo.jpg) · [Měření a stavy](https://github.com/JendaNDT/FluidJenda/releases/download/v52/Tempo-data.zip) · [Zopakování](../../Lab/Speed/README.md)

**Sérii kalibrací pevně drženého bloku uzavíráme.** Při čtyřikrát pomalejším pohybu stoupl průměrný rozdíl sil po návratu z 0,565 na 1,326 N. Prototyp stabilně reprodukuje měření, ale stejnému ponoření pořád odpovídají různé síly. Výchozí nastavení jádra ponecháváme. Pro předměty, u kterých záleží na přesném neutrálním vztlaku, zůstává částicový výpočet experimentální.

## Výsledky po pěti sekundách

V každém ze čtyř výchozích stavů porovnáváme dvě opačná vychýlení o 2,5 mm. Uvedené rozdíly jsou průměry velikostí rozdílů mezi dvojicemi za posledních 100 ms. V posledním sloupci porovnáváme osm jednotlivých pohybů s příslušnou nehybnou kontrolou.

| Jedna cesta | Nejvyšší rychlost | Rozdíl sil | Rozdíl tlaků pod blokem | Prům. změna síly proti kontrole |
|---|---:|---:|---:|---:|
| 0,15 s | 25,00 mm/s | 0,565 N | 23,24 Pa | 0,282 N |
| 0,30 s | 12,50 mm/s | 0,969 N | 38,96 Pa | 0,485 N |
| 0,60 s | 6,25 mm/s | 1,326 N | 53,09 Pa | 0,663 N |

Rozdíl se zvětšil ve všech čtyřech stavech. Blok, který se nejprve zvedl a vrátil shora, měl pokaždé větší výslednou sílu vzhůru než blok, který nejdřív klesl. Tabulka uvádí rozdíly svislých sil v N podle původního příjezdu a odstupu středu částic od bloku.

| Původní příjezd | Odstup | 0,15 s | 0,30 s | 0,60 s |
|---|---:|---:|---:|---:|
| Shora | 4,8 mm | 0,645 | 1,138 | 1,452 |
| Zdola | 4,8 mm | 0,419 | 0,801 | 1,117 |
| Shora | 3,8 mm | 0,830 | 1,209 | 1,487 |
| Zdola | 3,8 mm | 0,364 | 0,729 | 1,249 |

## Co přesně měříme

Vycházíme ze [čtyř stavů v50](Priprava-v50.md) při 50 % příspěvku stěn. Každý obsahuje 13 122 částic po jednom mililitru. U každé rychlosti obnovíme třikrát stejné polohy a rychlosti vody. Jedna kopie zůstane bez pohybu bloku, ve dvou se blok vychýlí opačnými směry. Každá cesta používá plynulý průběh 3t² − 2t³ pro t od 0 do 1. Po návratu držíme blok pět sekund ve výšce 47,5 mm nade dnem. Kontrola běží po stejnou dobu jako příslušný pohyb včetně držení.

Výsledná svislá síla vody je síla na spodní stěnu minus velikost síly na horní stěnu. Tlak pod blokem odvozujeme pouze ze síly na spodní stěnu dělené její plochou 0,15 × 0,15 m. Vyjadřuje průměrné zatížení celé plochy. Místní tlakové špičky z něj určit nelze. Časová okna 0–0,1 s, 0,9–1 s a 4,9–5 s počítáme od dokončení návratu.

Rozdíl mezi pohyby a chyba vůči klidovému vztlaku měří dvě různé věci. Teoretický vztlak plně ponořeného bloku je 19,86525 N. Průměrná absolutní odchylka od této hodnoty v posledním okně byla podle doby jedné cesty 1,787, 1,776 a 1,840 N. Nejrychlejší pohyb tedy nezaručuje nejpřesnější vztlak. Prodloužením cesty se současně mění rychlost, zrychlení i doba působení na vodu. Pokus neurčuje, který konkrétní mechanismus rozdíl způsobuje.

## Rozhodnutí pro vývoj

- [v50](Priprava-v50.md) ukázala, že skoková změna příspěvku stěn sama vyvolá kolísání. V dalších scénách zachováme jednotné nastavení od naplnění. Laboratorní blok dál používá 50 %.
- [v51](Vychyleni-v51.md) ukázala, že na směru pohybu záleží i při shodném výchozím stavu. Většina rozdílu připadla na spodní stěnu.
- v52 potvrdila, že pomalejší pohyb nesrovná výsledné síly. Do pluginu nepřidáváme korekci podle směru ani umělé omezení rychlosti. Tuto sadu ponecháme jako regresní test pro budoucí změny řešiče.
- Dalším milníkem je [první sestavení a spuštění Údolí na Windows](../Start-UE5-v52.md). Projekt ověří začlenění pluginu a průtok vody. Částicová zkouška bloku zatím běží samostatně mimo Unreal Engine.

## Kontroly

Celkem jsme spočítali 36 průběhů, 12 312 snímků a 98 496 kroků po 1/480 s. Kontrolovali jsme zachování 13,122 l vody, odstup od bloku a rozklad impulsů. Všech 12 průběhů při 0,15 s se shodovalo se záznamy v51. U každé trojice kontrol se shodovaly všechny snímky v jejich společném čase.

[Jednotlivé případy](tempo/cases.csv) · [Dvojice](tempo/pairs.csv) · [Souhrn](tempo/summary.csv) · [Úplné průběhy](tempo/traces.csv.gz)
