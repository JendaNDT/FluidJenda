# E04 · Jak velikost buňky mění volbu trasy

**Při otevření výpusti na 20 s ovlivnila velikost buňky volbu mezi brodem a objížďkou. Při průrvě rozhodovala o tom, zda ještě projet objížďkou, nebo počkat.** V obou scénářích dohromady se tři sítě rozcházely ve 144 z 2 404 porovnání. Při zavřené hrázi se shodly ve všech 1 202 případech.

[Souhrn a dvojice sítí](../../Tests/Reference/ReliabilitySummary.csv) · [Výsledky po intervalech](../../Tests/Reference/ReliabilityWindows.csv) · [Princip předpovědi](E04-predpoved.md) · [Pravidla jízdy](E04.md)

## Co zkusit na mobilu

Tento protokol popisuje původní tři sítě. [Aktuální přehled](E04-udoli-125.md) zahrnuje i 12,5 cm, proto se časy některých intervalů změnily.

1. V **Jízda → Porovnat odjezdy na čtyřech sítích** zvol **Výpust na 20 s** a nízký vůz. Přehled je dostupný i přes **Porovnat sítě → Údolí → Odjezdy**. Ovladače mění čas ve výsledcích pokusu. Rozehrané Údolí zůstane v pauze.
2. Přepni na **50 a 25 cm**. Při odjezdu ve 34,3 s vychází průjezd brodem pouze na jemnější ze dvou vybraných sítí. Klepni na **−**. O desetinu sekundy dřív se obě sítě shodnou na objížďce.
3. Přepni na **Všechny**, **Průrva** a vysoký vůz. Klepni na **50,7–53,8 s**. V časech 50,7 a 50,8 s vychází průjezd po objížďce pouze na síti 50 cm. Dvěma klepnutími na **+** se dostaneš do 50,9 s, kdy už vůz projede i na 25 cm.

V živé scéně spusť **Jízda → Předpovědět průjezd · 12 s**. Při neshodě se zobrazí **Nejistá volba trasy** s vysvětlením, na kterých sítích vůz projede. Ani jedno tlačítko odjezdu se v takovém případě nezvýrazní. Podrobnosti o čase, hloubce a kole stále pocházejí z právě zvolené sítě.

## Kdy se doporučení rozchází

Každý řádek zahrnuje 601 časů odjezdu od 0,0 do 60,0 s po 0,1 s. Meze intervalů zahrnují oba krajní odjezdy. Poslední měřený odjezd je v 60,0 s. U intervalu 57,6–60,0 s proto nevíme, kdy se sítě opět shodnou.

| Scénář | Mez vozu | Sporná cesta | Časy odjezdu v sekundách | Odlišná volba z 601 |
|---|---:|---|---|---:|
| Výpust na 20 s | 20 cm | B | 0,0–0,4 a 34,3–38,1 | 44 |
| Výpust na 20 s | 30 cm | B | 0,0–0,9 a 28,9–30,6 | 28 |
| Průrva | 20 cm | C | 15,4–16,1 a 57,6–60,0 | 33 |
| Průrva | 30 cm | C | 16,1–16,7 a 50,7–53,8 | 39 |
| Zavřená hráz | 20 cm | žádná | žádné | 0 |
| Zavřená hráz | 30 cm | žádná | žádné | 0 |

**Proč kontrolovat i prostřední síť.** Při průrvě a odjezdu vysokého vozu v 50,7 s bylo na objížďce nejvíc ponořené pravé přední kolo. Pod ním jsme naměřili 34,60 cm na síti 1 m, 29,99 cm na síti 50 cm a 30,24 cm na síti 25 cm. Na prostřední síti vůz minul hranici 30 cm o pouhých 0,11 mm. O průjezdu rozhodují nezaokrouhlené hodnoty.

| Dvojice sítí | Neshody volby z 2 404 odjezdů s výpustí nebo průrvou |
|---|---:|
| 1 m a 50 cm | 122 |
| 50 cm a 25 cm | 24 |
| 1 m a 25 cm | 142 |

Přímé porovnání 1 m a 25 cm by vynechalo oba případy kolem 50,7 s. Rozdíly mezi dvojicemi se překrývají. Každý čas odjezdu se proto do celkové neshody započítá jen jednou pro daný scénář a profil.

## Jak měření vzniklo

- Celé Údolí má rozměr 128 × 64 m. Všechny pokusy začínají v čase 0 s s původním brodem. Každá síť počítá vlastní reliéf, odtok z nádrže a příchod vlny. [Starší výřez brodu](E04-prujezdy.md) používá společný předepsaný přítok.
- [Generátor](../../Tests/Reference/ReliabilityRuns.cpp) provede 3 scénáře × 3 sítě × 601 odjezdů × 2 trasy × 2 profily. Těchto **21 636 jízd** dává 3 606 porovnání volby trasy. Přednost má průjezdný brod B, následuje objížďka C a potom čekání.
- Zkušební vozy neovlivňují vodu. Překrývající se odjezdy na stejné síti sdílejí jeden průběh vody do 72 s. Předpověď čte průřezy ve stopách kol. Kontrolní vůz odebírá vzorky přímo z buněk stejnou funkcí jako živá jízda. Obě metody používají společná pravidla pohybu a zastavení.
- Na stejné síti musí souhlasit rozhodnutí, čas a místo ukončení jízdy, maximální hloubka, čas maxima a číslo kola. Při neshodě výpočet selže. Kontroluje se i bilance vody s mezí 10⁻⁷ m³. [Vyhodnocení](../../Tests/Reference/CompareReliability.py) ověřuje úplnost, duplicity, stavy při odjezdu podle dřívějších záznamů, prahy, polohy a pořadí zastavení obou profilů.
- `ReliabilityWindows.csv` uvádí první a poslední desetinu sekundy v každém úseku se stejnou kombinací výsledků. Například `C_stop_50` má hodnotu 1, pokud vůz na objížďce na síti 50 cm zastaví. `ReliabilitySummary.csv` vyhodnocuje zvlášť B, C a doporučení (`choice`). Změna záložní trasy nemusí změnit první volbu.

Při přepočtu ve WebAssembly vyšlo stejných 21 636 rozhodnutí o průjezdu jako v nativním C++. Shodovaly se tedy i všechny intervaly. V obou případech jde o tutéž sadu odjezdů.

## Kdy lze použít záznam

Telefon počítá dvanáctisekundový výhled na kopii právě zvolené sítě. [Porovnání](../../Lab/Reliability.js) dohledá výsledky měření podle historie zásahů, času odjezdu a profilu. Ověří také shodu obou živých výsledků s příslušnou sítí. Na telefonu se tak při každém dotazu nemusí znovu počítat tři celé vlny.

Po ruční změně výpusti, pozdějším spuštění scénáře, úpravě terénu či propustku, po 60 s nebo při chybějící historii je k dispozici jen předpověď na vybrané síti. Návrat ovladače do původní polohy nevrátí vodu do původního stavu. Nové soubory ukládají původ scénáře. Starší soubory lze načíst, shoda sítí u nich zůstane neověřená. Reset obnoví výchozí podmínky.

**Meze výkladu.** Shoda sítí se týká herního rozhodnutí. Nedokládá přesnost hloubek, správnost fyzikálního modelu ani bezpečnost jízdy ve skutečné vodě. Vzorky téže vlny se překrývají, takže podíl neshod nelze vykládat jako pravděpodobnost chyby libovolné jízdy.

## Opakování bez Unreal Enginu

V kořenové složce spusť s CMake, C++17 a Pythonem 3 následující příkazy. První kontrola zkouší umělé kombinace výsledků včetně změny jediného odjezdu a odlišného výsledku záložní trasy. Druhá přepočítá celé Údolí a porovná výsledky s verzí v repozitáři.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
ctest --test-dir build/core -C Release -R FluidJenda.Reliability --output-on-failure
cmake --build build/core --config Release --target CheckReliability
```

Podrobnosti každé jízdy jsou v `build/core/reliability/journeys.csv`. Pro kontrolu stejné série ve WebAssembly lze použít Node.js 24 a Python s balíčkem `ziglang==0.14.1`. Proměnná prostředí `PYTHON` může určit cestu k interpretu. Skript spouští výpočet pod WASI. Zkoušky dotykového rozhraní v Chromiu používají Playwright.

```sh
node Tests/Reference/CheckReliabilityWasm.mjs
python3 Lab/build.py
python3 Lab/check.py
```

Obě sady záznamů v distribučním ZIPu lze zkontrolovat i bez kompilace.

```sh
python3 Tests/Reference/CompareReliability.py Mereni/odjezdy/cpp.csv --out build/report --check
python3 Tests/Reference/CompareReliability.py Mereni/odjezdy/wasm.csv --out build/wasm-report --check
```

## Další vývoj

[Zkouška na 12,5 cm pro celé Údolí](E04-udoli-125.md) ověřila těchto 24 odjezdů i zbytek minuty. Zahrnuje dobu výpočtu a špičkovou paměť.
