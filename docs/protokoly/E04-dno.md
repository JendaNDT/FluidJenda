# E04 · Vliv výšek dna na průjezdnost brodu

**Při převzetí výšek dna z hrubší sítě se brod pro nízký vůz otevřel ve 44,7 s.** V [předchozím pokusu](E04-brod.md) se celkové zjemnění z 25 na 12,5 cm projevilo posunem ze 44,9 na 44,4 s. Nový mezikrok ukazuje, že ke změně přispívá jak rozlišení výpočtu vody, tak vzorkování terénu.

[Souhrn všech variant](../../Tests/Reference/BedSummary.csv) · [Rozdíly po dvojicích](../../Tests/Reference/BedComparison.csv) · [Nové časové řady](../../Tests/Reference/BedTrace.csv) · [Původní časové řady a přítok](../../Tests/Reference/FordTrace.csv)

## Co zkusit na telefonu

Otevři **Porovnat sítě → Vliv dna**. V prvním sloupci je velikost buňky pro vodu a pro výšku dna v centimetrech. Obě jemné sítě počítají vodu ve 480 × 256 buňkách. V prostředním řádku sdílejí čtyři sousední buňky jednu výšku. V posledním má každá vlastní výšku.

- **Nízký vůz → Otevření** · Ve 44,4 s je na jemném dně volno. Na převzatém dně schází do otevření 0,3 s. V obou případech je hloubka pod 17 cm, ale prodleva začala v jiný čas.
- **Nízký vůz → Zavření** · Posuň čas na 7,9 s. Na převzatém dně dosáhla voda 20,8 cm, na jemném jen 19,6 cm. V tomto okamžiku zavírá brod pouze prostřední varianta.
- **Pevný krok 4 ms** sjednotí časové kroky všech tří výpočtů. Posuvník zůstane na zvoleném čase. Tlačítko **Přepočítat převzaté dno** zopakuje prostřední variantu pro zvolený krok v samostatném vlákně prohlížeče. Přepnutí kroku přepočet zastaví.

Graf vychází z měření v pevně zadané scéně. Přepínání grafů nemění dno ani stav hry.

## Příchod a ústup vlny

| Buňka pro vodu | Buňka pro dno | První 2 cm | Maximum v brodu | Zavření 20 cm | Pod 17 cm | Otevření 20 cm | Zavření 30 cm | Pod 27 cm | Otevření 30 cm |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 25 cm | 25 cm | 7,7 s | 67,14 cm | 8,3 s | 42,9 s | 44,9 s | 8,7 s | 38,1 s | 40,1 s |
| 12,5 cm | 25 cm | 7,4 s | 68,09 cm | 7,9 s | 42,7 s | 44,7 s | 8,3 s | 38,4 s | 40,4 s |
| 12,5 cm | 12,5 cm | 7,4 s | 67,60 cm | 8,0 s | 42,4 s | 44,4 s | 8,4 s | 38,3 s | 40,3 s |

Hloubka je maximum ve dvou stopách kol. Při dosažení 20 nebo 30 cm se brod uzavře. K otevření potřebuje dvě sekundy souvisle pod 17 nebo 27 cm. Tabulka uvádí odečty po 0,1 s při proměnném kroku. Po přechodu na pevný krok zůstaly ve všech třech případech stejné časy příchodu, zavření, začátku prodlevy i otevření. Hloubky se mírně změnily.

**Nízký vůz** · Při zachování dna se po zjemnění sítě pro vodu brod otevřel o 0,2 s dříve. Převzorkování dna na téže jemné síti posunulo otevření o dalších 0,3 s dopředu. Při příchodu vlny naopak jemnější dno oddálilo zavření o 0,1 s.

**Vysoký vůz** · Zjemnění sítě pro vodu na převzatém dně opozdilo otevření o 0,3 s. Jemnější dno pak tuto změnu o 0,1 s zmenšilo. Výsledný rozdíl je 0,2 s opačným směrem než u nízkého vozu.

Tyto posuny popisují konkrétní pořadí změn a konkrétní vlnu. Nelze z nich odvodit obecný procentní podíl chyb ani spolehlivě určit skutečný okamžik otevření. Předmětem testu je stav celé trasy v daném okamžiku. Při jízdě rozhoduje hloubka pod každým kolem v okamžiku jeho průjezdu.

Při výpočtu vody na síti 12,5 cm a proměnném kroku změnilo jemnější dno hloubku v brodu v průměru o 3,88 mm a nejvíce o 13,40 mm. Počítáme absolutní rozdíl ve stejných časech od 0,1 do 60 s. Za celou minutu se kvůli této změně oba modely neshodly v průjezdnosti po dobu 0,4 s pro nízký vůz a 0,2 s pro vysoký.

## Kontrolní běhy

- **Převzaté dno** · [Výpočet koryta](../../Lab/Channel.cpp) používá shodný počátek sítě. Pro jemnou buňku s indexy i, j vyhodnotí výšku ve středu původní buňky s indexy ⌊i/2⌋, ⌊j/2⌋. [Test](../../Tests/Core/ValleyTests.cpp) ověřuje přesnou shodu každé výšky s modelem 25 cm v obou velikostech výřezu. Nedochází k vyhlazení ani interpolaci.
- **Přítok a hranice** · Původní záznam výpusti dodal 286,427944 m³ za 20 s. Následuje 40 s bez přítoku. Opakování výřezu 60 × 32 m s převzatým dnem na ploše 92 × 40 m změnilo hloubku nanejvýš o 0,0096 mm. Všech 601 odečtů včetně počátečního mělo stejné stavy obou profilů i časovače. Boční hranice zůstaly suché.
- **Časový krok** · Při pevném kroku proběhlo mezi dvěma odečty 25 kroků po 4 ms, celkem 15 000 kroků. Stále platí podmínka stability CFL a kontrola nezápornosti hloubky. Jakékoli zkrácení kroku by kontrolní běh ukončilo.
- **Plocha přítoku** · V základním běhu jde celý průtok do prvního sloupce buněk v pásu širokém 6 m podél hráze. Při zjemnění se zmenší jeho rozměr ve směru proudění z 25 na 12,5 cm. Proto pokus `parent_wide_fixed` dělí průtok rovným dílem do dvou jemných sloupců. Při stejných 4 ms a převzatém dně se příchod 2 cm posunul ze 7,4 na 7,6 s a otevření pro nízký vůz zůstalo ve 44,7 s.
- **Plocha měření** · U jemných sítí navíc počítáme průměr hloubek každé čtveřice 2 × 2 pod původní stopou. Teprve z těchto průměrů vezmeme maximum podél obou stop. V tabulce výsledků mají tyto kontrolní odečty předponu `block_`. Nemění stav simulace ani údaje v grafu.

Ve všech devíti bězích zůstala odchylka celkové bilance vody i bilance před řezem v brodu pod 10⁻¹¹ m³. Opakování výpočtu na převzatém dně s proměnným krokem dalo shodné hodnoty ve všech 601 odečtech. Původní běhy na 25 a 12,5 cm se shodují se záznamem předchozího pokusu v toleranci 10⁻⁹ m.

### Po sjednocení podmínek

Zde mají oba výpočty stejné dno, časový krok 4 ms, vstupní plochu 6 × 0,25 m a měřicí plochy 25 × 25 cm.

| Buňka pro vodu | Zavření 20 cm | Otevření 20 cm | Zavření 30 cm | Otevření 30 cm |
|---|---:|---:|---:|---:|
| 25 cm | 8,3 s | 44,9 s | 8,7 s | 40,1 s |
| 12,5 cm | 8,1 s | 44,7 s | 8,5 s | 40,2 s |

Zbývající rozdíl otevření nízkého profilu je 0,2 s. Výsledek stále závisí na prostorovém rozlišení výpočtu proudění. K určení, jakou část způsobuje numerické tlumení, by bylo zapotřebí srovnání s jinou metodou nebo nezávislým řešením.

## Jak test zopakovat bez Unreal Enginu

V prostředí Bash s CMake, C++17 a Pythonem 3 spusť z kořene projektu následující příkazy.

```sh
set -e
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --target FordRuns
mkdir -p build/bed
build/core/FordRuns --bed build/bed/raw.csv
python3 Tests/Reference/CompareBed.py build/bed/raw.csv --out build/report
```

[FordRuns](../../Tests/Reference/FordRuns.cpp) provede devět minutových běhů včetně opakování převzatého dna. V distribučním archivu obsahuje stejné podklady soubor `Mereni/dno.csv`. Pro kontrolu stačí v posledním příkazu nahradit cestu k surovým datům.

[Vyhodnocení](../../Tests/Reference/CompareBed.py) kontroluje počet kroků a odečtů, soulad přítoku a původních časových řad, opakování, hranice, zásobu vody, přenos přes řez v brodu i průběh časovačů. Ověřené tabulky `BedTrace.csv` a `BedSummary.csv` v `Tests/Reference` používá [webová laboratoř](E02-E04.md#sestavení-ze-zdrojů). Po sestavení lze přehrát kontrolu s pevným krokem v Chromiu pomocí `python3 Lab/check.py --full-bed`.

## Další vývoj

Přehrát stejnou jízdu přes brod na všech třech variantách s odjezdy po 0,1 s. Při zkušební rychlosti 4 m/s ujede vůz za 0,5 s dva metry. Zaznamenat stav každého kola a rozlišit, kdy se liší pouze doporučení trasy a kdy jedna simulace vůz zastaví a druhá jej nechá projet.
