# E04 · Automatické průjezdy brodem B

**Stav brodu při odjezdu nestačí k předpovědi jízdy.** Na jemné síti s jemným dnem byl při 80 ze 601 odjezdů nízkého vozu brod volný, ale vůz po cestě zastavil. Ve 102 případech naopak vyjel při uzavřeném brodu a projel. Voda se během jízdy mění a každé kolo projíždí stejným místem v jiném čase.

[Souhrn jízd](../../Tests/Reference/DriveSummary.csv) · [Rozdíly podle odjezdu](../../Tests/Reference/DriveComparison.csv) · [Jednotlivé jízdy](../../Tests/Reference/DriveTrace.csv) · [Předchozí pokus s výškou dna](E04-dno.md)

## Co zkusit na mobilu

1. V **Porovnat sítě → Průjezdy** vyber nízký vůz. Při odjezdu ve **34,2 s** byl brod ve všech třech variantách označený jako zavřený. Na nejjemnějším dně vůz přesto projel. Voda dosáhla u levého předního kola nejvýše 19,87 cm. V ostatních dvou výpočtech přesáhla 20 cm.
2. Klepni na **Další rozdíl**. Ve **34,3 s** zastaví už jen prostřední varianta. Při stejném dně vyšlo na síti 25 cm maximum 19,94 cm, při jemnějším výpočtu vody 20,07 cm. K rozdílnému výsledku stačil rozdíl přibližně 1,3 mm.
3. Přepni na vysoký vůz a vyzkoušej odjezd ve **28,9 s**. Vůz projede pouze na síti 25 cm. Klepnutím na řádek změníš podrobnosti jízdy. Barva zvýrazní kolo s největší hloubkou. Schéma ukazuje všechna čtyři kola ve stejném okamžiku.
4. Odjezd nastav na **0 s**. Na síti 25 cm je při startu suchá cesta. Nízký vůz zastaví po 8,42 s, kdy na pravé zadní kolo dorazí vlna.

První číslo ve sloupci **Voda / dno** označuje rozměr výpočetní buňky v centimetrech. Druhé číslo označuje rozteč vzorků výšky dna. Záložka zobrazuje uloženou sérii s proměnným krokem. Živá scéna je při prohlížení v pauze a její vlastní úpravy terénu či výpusti se do série nepřenášejí.

## Výsledky

Při odjezdech po 0,1 s od 0 do 60 s včetně absolvoval každý profil 601 pokusů na každé síti. V tomto scénáři všechny dřívější odjezdy skončily zastavením a všechny pozdější dojezdem. Vyhodnocení zpracovává každý odjezd samostatně a zaznamená i případné další změny.

| Profil | Voda / dno | První úspěšný odjezd | Projel | Zastavil | Při startu volno, zastavil | Při startu zavřeno, projel |
|---|---|---:|---:|---:|---:|---:|
| Nízký | 25 / 25 cm | 34,3 s | 258 | 343 | 83 | 106 |
| Nízký | 12,5 / 25 cm | 34,4 s | 257 | 344 | 79 | 103 |
| Nízký | 12,5 / 12,5 cm | 34,2 s | 259 | 342 | 80 | 102 |
| Vysoký | 25 / 25 cm | 28,9 s | 312 | 289 | 87 | 112 |
| Vysoký | 12,5 / 25 cm | 29,7 s | 304 | 297 | 83 | 107 |
| Vysoký | 12,5 / 12,5 cm | 29,6 s | 305 | 296 | 84 | 107 |

**Rozlišení změnilo výsledek u 2 odjezdů nízkého vozu** (34,2 a 34,3 s) **a u 8 odjezdů vysokého vozu** (28,9 až 29,6 s). Při všech těchto odjezdech ukazovaly všechny tři varianty zavřený brod. Přímé srovnání krajních sítí dává 1 odlišný odjezd nízkého a 7 vysokého vozu. Prostřední síť s převzatým dnem odhalila další případ u každého profilu.

Ve všech 3 606 jízdách se při zopakování s pevným krokem 4 ms shodlo rozhodnutí projet nebo zastavit. Celkem proběhlo 7 212 jízd a 13 509 143 společných odečtů čtyř kol včetně počátečních poloh. Shoda obou sérií se týká výsledku jízdy. Přesná hloubka, okamžik největší hloubky a místo zastavení se mohou lišit. Žádná síť zatím nemá nezávislé fyzikální ověření v této scéně.

## Co se měří

- **Voda** · Základem je [stejná vlna](E04-dno.md) s přítokem 286,427944 m³ za 20 s. Dále zdroj nepřidává vodu. Aby byly i příjezd a výjezd pokryté výpočtem, zahrnuje oblast x = 36 až 96 m a y = 6 až 58 m. Postranní okraje zůstaly suché. Prvních 601 odečtů hloubky brodu se shoduje s předchozím měřením v toleranci 10⁻⁹ m. Pro poslední odjezd pokračuje simulace do 72 s.
- **Stav při startu** · Každých 0,1 s se vyhodnotí maximum podél obou stop na celé trase. Brod se zavírá při 20 nebo 30 cm a otevírá po dvou sekundách souvisle pod 17 nebo 27 cm. Zkušební vůz smí vyjet i při uzavření.
- **Jízda** · Střed vozu se pohybuje po x = 65 m z y = 8 do 56 m směrem na jih rychlostí 4 m/s. Levá kola jsou v x = 65,8 m a pravá v x = 64,2 m. Přední náprava je 1,2 m před středem, zadní 1,2 m za ním. Bez zastavení trvá průjezd 12 s. [Pohyb a rozhodnutí](../../Lab/Valley.h) sdílí test s živou jízdou v Údolí.
- **Zastavení** · Na začátku a po každém přijatém vnitřním kroku se změří čtyři hloubky v poloze kol. První dosažení limitu alespoň jedním kolem jízdu ukončí. Při shodě rozhodne první maximum v pořadí levé přední, pravé přední, levé zadní, pravé zadní. Chybějící nebo neplatný vzorek vyvolá chybu testu.
- **Rozsah modelu** · [Testovací vozy](../../Lab/Passage.h) neovlivňují proudění ani sebe navzájem. Jednu vlnu proto mohou sdílet všechny odjezdy obou profilů. Model vyhodnocuje jen hloubku. Zastavení je herní pravidlo. Dynamiku podvozku, vztlak, sílu proudu a skutečnou bezpečnost přejezdu tento test neposuzuje.

## Automatické ověření

Z kořene projektu v prostředí s CMake, C++17 a Pythonem 3 lze spustit rychlou kontrolu a samostatně úplnou sérii.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target PassageTests
ctest --test-dir build/core -C Release -R FluidJenda.Passages --output-on-failure
cmake --build build/core --config Release --target CheckDrives
```

[Rychlý test](../../Tests/Core/PassageTests.cpp) kontroluje obě přesné meze na každém kole, neplatná data, suchou jízdu s posledním odjezdem a kaluž zasaženou mezi dvěma odečty po 0,1 s. U kaluže porovná polohu i čas zastavení s živou jízdou.

Cíl `CheckDrives` vyžaduje Python 3 dostupný při konfiguraci CMake. [DriveRuns](../../Tests/Reference/DriveRuns.cpp) provede obě série a [kontrolní skript](../../Tests/Reference/CompareDrives.py) nezávisle zkontroluje vstup, časovače, bilanci, čas a místo každého průjezdu, počty vzorků, maxima a výsledky. Porovnává rozhodnutí s uloženou verzí. Časy a veličiny v metrech v souhrnech jednotlivých jízd porovnává v toleranci 10⁻⁷ v odpovídajících jednotkách. Pro nové měření bez porovnání s uloženými výsledky lze vynechat přepínač `--check` při samostatném spuštění skriptu.

Výstup je v `build/core/drive`. V balíčku jsou původní záznamy v `Mereni/prujezdy`. Jejich kontrolu lze spustit bez opakování simulace.

```sh
python3 Tests/Reference/CompareDrives.py Mereni/prujezdy/auto Mereni/prujezdy/fixed --out build/report --check
```

| Soubor | Obsah |
|---|---|
| `wave.csv` | Odečty brodu, stavy trasy, objemy, přítok a počet vnitřních kroků po 0,1 s. |
| `trips.csv` | Jedna jízda na řádek včetně počtu měření, prvního maxima každého kola a výsledku. Číslo kola začíná nulou. |
| `wheels.csv` | Souběžné hloubky kol při startu, po 0,1 s, při maximech jednotlivých kol a při zastavení. Zbylé mezikroky se vyhodnocují za běhu. Poloha středu je v `y_m`. |
| `DriveTrace.csv` | Data pro mobil. Sloupce `fl_m` až `rr_m` obsahují maxima každého kola. Sloupce s předponou `at_` zachycují současné hloubky v okamžiku celkového maxima. |

## Další vývoj

Vyhodnotit odjezd teď pomocí zkušební jízdy nad kopií stavu na dalších 12 s. Ukázat předpoklad dalšího ovládání hráze, změřit čas výpočtu a ověřit předpovědi na této sérii. Živá scéna musí zůstat beze změny. Při zásahu do hráze nebo terénu musí stará předpověď pozbýt platnosti.
