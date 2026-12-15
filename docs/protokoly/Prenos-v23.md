# FluidJenda v23 · přenos vody mezi dvěma nádržemi

[Interaktivní pokus a graf](https://github.com/JendaNDT/FluidJenda/releases/download/v23/Prenos.html) · [Zpomalené video](https://github.com/JendaNDT/FluidJenda/releases/download/v23/Prenos.mp4) · [Měření v ZIPu](https://github.com/JendaNDT/FluidJenda/releases/download/v23/Prenos-data.zip) · [Sestavení a rozhraní C++](../../Lab/Hybrid/README.md)

Z levé nádrže jsme odebrali půl litru vody. Po přenosu a vylití do pravé nádrže v ní přibylo přesně 500 ml v rozlišení pokusu. Voda urazila část dráhy jako prostorové částice a po dopadu se rozlila v plošném modelu. Druhý pokus se stojatou vlnou ukázal, že směrem ke stěnám žlabu lze zpřesnit odhad hustoty a snížit umělý útlum vlnění.

## Vyzkoušej přenos

Stáhni `Prenos.html` a otevři ho v prohlížeči s WebAssembly. Pokud telefon zobrazí jen náhled souboru, otevři video. Není potřeba Unreal Engine ani Blender.

1. Zvol **500 ml**, **Uprostřed** a **120°**. Klepni na **Nabrat a přenést**. Sleduj součet 14 700 ml. Oranžové částice už opustily nádobu a ještě nedopadly do plošné vody.
2. Zopakuj pokus s **90°**. Během vylévání nastav **0°** a nech vodu uklidnit. Změnou na **120°** vylij zbytek. Úhel lze měnit i při přenosu. Nádoba se začne naklánět po dvou sekundách simulace.
3. Přesuň místo vylití a vyzkoušej další množství. Změna množství nebo místa připraví nový pokus. Tažením po scéně změníš pohled.
4. V záložce **Vlna ve žlabu** porovnej starou a novou křivku s teorií. Přenos vody běží živě. Graf zobrazuje uložená měření.

## Kam se poděl půllitr

| Okamžik | Vlevo | V nádobě | Ve vzduchu | Vpravo | Celkem |
|---|---:|---:|---:|---:|---:|
| Před odběrem | 11 200 | 0 | 0 | 3 500 | 14 700 |
| Po odběru | 10 700 | 500 | 0 | 3 500 | 14 700 |
| 3,30 s | 10 700 | 156 | 273 | 3 571 | 14 700 |
| 4,00 s | 10 700 | 0 | 0 | 4 000 | 14 700 |

Údaje jsou v mililitrech. Největší objem mimo nádrž i nádobu v tomto pokusu byl 297 ml. Bilance vychází z objemu buněk a jednotlivých částic. Nezávisí na vzhledu hladiny.

Levá nádrž má rozměry 40 × 20 cm, hloubku 14 cm a počáteční rychlost 4 cm/s ve směru +X. Vpravo je 50 × 20 cm vody o hloubce 3,5 cm. Nádrže odděluje pevná přepážka. Plošný výpočet používá buňky 5 × 5 cm. Při spuštění se ve čtyřech buňkách vlevo převede vrchních 3, 5 nebo 7 cm vody na částice s roztečí 1 cm. Každá nese jeden mililitr. Nádoba se zvedne, přejede nad druhou nádrž a otáčí se rychlostí nejvýše 90°/s. Při kontaktu částice s aktuální hladinou se její objem vrátí do konkrétní buňky. Obě simulace se synchronizují po 1/600 s.

**Hybnost.** Při odběru přebírá částice vodorovnou rychlost buňky. Při dopadu přechází do buňky objem a vodorovná hybnost. Svislou složku plošný model neřeší, ukládáme ji jako samostatný impuls. V centrálním půllitrovém pokusu činil součet svislých nárazů −1,173 N·s. Záporné znaménko označuje směr dolů. Bilance se kontroluje přímo při převodech. Mezi nimi na vodu působí i stěny, pohyb nádoby a gravitace.

**Kontroly.** V [osmi zaznamenaných pokusech](vymena/carry.csv) byla největší absolutní odchylka celkového objemu menší než 2,1 × 10⁻¹⁷ m³. Odchylka hybnosti přímo při převodu po započtení svislého impulsu nepřekročila 1,1 × 10⁻¹⁴ N·s. Jde o výsledky konkrétního běhu C++ na Linuxu. Testy dále ověřují suchou cílovou buňku, zbytek menší než jedna částice, úplné vyprázdnění, nesouhlas časů, překryvy a opakovaný index. Chybná dávka se odmítne celá.

## Rychlost a útlum vlny

Žlab je dlouhý 1,2 m a široký 15 cm. Voda má hloubku 20 cm. V první chvíli je hladina rovná a rychlost má prostorový profil první nebo druhé stojaté vlny s maximální vodorovnou rychlostí u hladiny 0,14 m/s. Pro malé gravitační vlny bez tlumení platí

```text
k = n π / L
ω² = g k tanh(k h)
T = 2π / ω
c = ω / k
```

Porovnáváme dvě vlnové délky při stejném kroku 1/120 s a čtyřech iteracích na krok. Rychlostní pole promítáme na počáteční tvar vlnění a normalizujeme jeho výchozí hodnotou. Periodu odhadujeme z průchodů této křivky nulou směrem dolů, oddělených alespoň polovinou teoretické periody. Z ní dopočítaná fázová rychlost je rychlost odpovídající postupné vlně stejné délky. Stojatá vlna sama necestuje podél žlabu.

| Délka vlny | Rozteč | Teoretická perioda | Původní perioda | Nová perioda | Amplituda po jedné teoretické periodě, původní → nová |
|---|---|---:|---:|---:|---:|
| 2,4 m | 5 cm | 1,789 s | 1,363 s | 1,828 s | −3,0 % → 53,4 % |
| 2,4 m | 2,5 cm | 1,789 s | 1,617 s | 1,724 s | 27,2 % → 61,4 % |
| 1,2 m | 5 cm | 0,992 s | 0,831 s | 1,065 s | 3,0 % → 46,9 % |
| 1,2 m | 2,5 cm | 0,992 s | 0,961 s | 0,979 s | 29,9 % → 56,2 % |

Nová volba `mirrorWalls` doplní u stěn, hran a rohů při výpočtu hustoty zrcadlené obrazy sousedních částic. Obrazům nepřísluší další voda. U delší vlny s jemnější roztečí se odvozená fázová rychlost posunula z 1,484 na 1,392 m/s při teoretických 1,342 m/s. Střední kvadratická odchylka rychlostní křivky od ideálního průběhu za první periodu klesla ve všech čtyřech kombinacích.

Poslední sloupec se odečítá v nejbližším kroku k teoretické periodě. Projevuje se v něm útlum i posun fáze. Záporná hodnota znamená opačný směr. Poměr kinetické energie k počáteční je uveden zvlášť ve sloupci `kinetic_T`. Ten ovlivňuje i přeměna energie na polohovou. U silně utlumených původních průběhů je odhad periody z průchodů nulou méně spolehlivý. Lineární teorie je kontrolní aproximace. Model stále tlumí vlny a nebyl porovnán s měřením skutečné vody.

[Souhrn osmi běhů](vymena/flume.csv) · [Časové řady po každém kroku](vymena/trace.csv)

## Meze a další pokus

- V tomto pokusu se voda při nabrání převede najednou v už ponořené nádobě. Pohyb ruky je předepsaný. Zatím chybí postupné plnění přes okraj, vytlačování okolní vody při zanořování i zpětná síla na ruku.
- Zrcadlení je volitelné pro rovinné stěny výpočetního kvádru. Vlastní pohyblivá nádoba a nepravidelný terén potoka tuto úpravu zatím nepoužívají. Výsledky žlabu proto nelze přenést přímo na [potok v22](Castice-v22.md).
- Ověření proběhlo mimo Unreal Engine. V Chromiu bez sítě jsme vyzkoušeli velikosti 360 × 800, 390 × 844 a 1280 × 860 i přerušení a dokončení vylévání u všech devíti kombinací množství a místa. Skutečný telefon, MacBook, Unreal Engine a cílový výkon čekají na ověření.

Dalším krokem je postupné nabírání přes pohyblivý okraj nádoby. V první zkoušce se bude měnit hloubka a rychlost zanoření ve stojaté vodě. Při zvedání ověříme zbývající objem v nádobě, vytlačení vody, vztlak a zatížení úchopu.
