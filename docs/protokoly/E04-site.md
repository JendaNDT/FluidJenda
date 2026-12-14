# Údolí · Jak rozlišení mění průtok a průjezdnost

14. prosince 2026 · [Ovládání E04](E04.md) · [Pravidla průjezdnosti](../Implementacni-plan.md#trasy)

**Pro vývoj doporučujeme síť 50 cm.** Proti 1 m se v pokusu s výpustí snížil průměrný absolutní rozdíl hloubky v brodu vůči síti 25 cm z 3,72 na 1,37 cm. Výpočet na 50 cm zabral přibližně osminu času potřebného na 25 cm. Na telefonu zůstává výchozí 1 m. Pro rychlé porovnání všech výsledků vyber pod mapou **Porovnat sítě**.

**Čas opětovného otevření brodu pořád závisí na síti.** Nejjemnější síť je srovnávací běh. Zkouška měří citlivost na rozlišení, shodu s rovnicí otvoru a zachování objemu. Absolutní přesnost v reálném údolí by vyžadovala nezávislá data.

## Kdy lze v herním modelu projet

Při otevření výpusti v čase 0 a zavření ve 20 s zůstává objížďka C průjezdná. Brod B se uzavře při dosažení 20 nebo 30 cm v některé ze stop. Po dvou sekundách nepřetržitě pod 17 nebo 27 cm se znovu otevře.

| Buňka | Nízký vůz, zavřeno | Vysoký vůz, zavřeno | Nízký vůz, volno při zákazu na 25 cm | Nízký vůz, zákaz při volnu na 25 cm |
|---|---|---|---|---|
| 1 m | 9,1–50,1 s | 9,6–41,5 s | 0,8 s | 5,2 s |
| 50 cm | 8,7–46,8 s | 9,1–40,2 s | 0,4 s | 1,9 s |
| 25 cm | 8,3–44,9 s | 8,7–40,1 s | srovnávací běh | srovnávací běh |

Na síti 50 cm dostane nízký vůz v úseku 8,3–8,7 s povolení k jízdě, které už na 25 cm nedostane. Při poklesu vody pak na 50 cm čeká o 1,9 s déle. U vysokého vozu je příslušný rozdíl při poklesu jen 0,1 s.

Při průrvě zůstává B po prvním zaplavení uzavřený do konce minuty. Na C se při limitu 30 cm rozhodnutí v závěru liší. Síť 1 m ji ponechá zavřenou, 50 cm ji otevře v 58,1 s a 25 cm v 58,0 s. Za zavřenou hrází zůstaly obě cesty po celou dobu suché.

[Změny stavů pro všechny profily](../../Tests/Reference/ValleyRoutes.csv) vycházejí ze 601 vzorků na běh. Stav v čase t platí pro následujících 0,1 s. Poslední vzorek v 60 s nezvětšuje hodnocenou dobu. Každý interval má platná data. Časy ve sloupci `transitions_s` střídají uzavření a otevření, výchozí stav je volný.

## Jak se mění voda pod hrází

| Scénář | Buňka | Nejvyšší průtok za 0,1 s | Celkem přes hráz | Největší zaplavená plocha | První 2 cm na B |
|---|---|---|---|---|---|
| Výpust 20 s | 1 m | 20,69 m³/s | 297,13 m³ | 1 002 m² | 8,3 s |
| Výpust 20 s | 50 cm | 19,37 m³/s | 291,59 m³ | 984,25 m² | 8,1 s |
| Výpust 20 s | 25 cm | 17,32 m³/s | 286,43 m³ | 974 m² | 7,7 s |
| Průrva | 1 m | 53,63 m³/s | 1 739,56 m³ | 1 458 m² | 7,7 s |
| Průrva | 50 cm | 53,87 m³/s | 1 739,53 m³ | 1 419 m² | 7,6 s |
| Průrva | 25 cm | 54,13 m³/s | 1 737,45 m³ | 1 398,875 m² | 7,5 s |

Plocha je součet ploch buněk za hrází v x ≥ 36 m s hloubkou alespoň 2 cm. Měří se vždy v jednom okamžiku. U objížďky se pro průjezdnost zvlášť odečítá výška mostovky. Maximální průtok výpustí nastal ve všech třech případech v prvních 0,1 s. V 10 s byly průtoky 14,99, 14,77 a 14,55 m³/s. Úvodní špička závisí na rozlišení výrazněji než celkový přenesený objem.

- [Odečty A, B, C a bilance](../../Tests/Reference/ValleyRuns.csv) uvádějí čas dosažení 2 cm a maxima. Zásoba na začátku při stejné hladině 2,4 m se mezi nejhrubší a nejjemnější sítí liší o přibližně 0,072 m³ kvůli vzorkování reliéfu.
- [Průtoky, plochy a rozdíly](../../Tests/Reference/ValleyGrids.csv) zahrnují průměrné absolutní rozdíly vůči 25 cm ve stejných časech od 0,1 do 60,0 s. Nezávisle se sčítá voda před hrází. Odchylka úbytku zásoby od integrovaného průtoku i odchylka bilance celé mapy zůstaly pod 5 × 10⁻¹⁰ m³.
- [Test výpusti](../../Tests/Core/ValleyTests.cpp) používá dvě klidné nádrže s rozdílem hladin 0,10 m a otvor 6 × 0,085 m. V obou směrech se první krok shoduje se vztahem pro rychlost výtoku a součinitelem 0,62 v toleranci 10⁻¹² m³/s. Test potvrzuje implementaci zvolené rovnice. Skutečný součinitel by vyžadoval kalibraci.

## Dvě kontroly příčiny rozdílu

1. **Poloha stopy.** Vedle běžné hodnoty buňky jsme dopočítali hloubku mezi středy sousedních buněk ve směru x přesně pro obě stopy ±0,8 m. Pro nízký vůz se časy znovuotevření B změnily na 50,2, 46,9 a 44,9 s. Samotná poloha příčného vzorku rozdíl nevysvětluje. Tato diagnostika nemění rozhodování ve hře.
2. **Stejný přítok.** Z běhu na 25 cm jsme zaznamenali 200 průměrných průtoků po 0,1 s. V nových bězích jsme hráz ponechali zavřenou. Vodu jsme přidávali jako vnější zdroj rovnoměrně do první řady buněk za hrází v pásu širokém 6 m. Do každé sítě přišlo 286,427944 m³ se stejným časovým průběhem. [Znovuotevření pro nízký vůz](../../Tests/Reference/ValleyInflow.csv) vyšlo na 49,8, 46,7 a 44,9 s. Mezi 50 a 25 cm zůstalo 1,8 s. Pro vysoký vůz vyšlo 41,3, 40,1 a 40,1 s.

Druhý test sjednocuje průtok a šířku vstupu. Velikost buněk, vzorky dna a délka vnitřních kroků se stále liší. Nelze z něj připsat zbývající rozdíl jedinému mechanismu.

## Náklady výpočtu

Test proběhl na jednom vlákně cloudového CPU AMD EPYC 9V74, Debian 13, GCC 14.2, C++17, Release s `-O3 -DNDEBUG`. Před každou kombinací proběhlo deset zahřívacích kroků na kopii stavu. Časovač zahrnuje jen `Valley::Tick()` s fyzikou a měrkami. Kreslení, zápis CSV, další kontrolní součty a spuštění programu jsou mimo měření. Tabulka uvádí medián tří součtů pro 60 s simulace. V posledním sloupci je 95. percentil délky kroku při výpusti, vypočtený z 1 800 časů.

| Buňka | Síť | Zavřeno | Výpust 20 s | Průrva | 95. percentil na 0,1 s simulace |
|---|---|---|---|---|---|
| 1 m | 128 × 64 | 0,26 s | 0,36 s | 0,49 s | 0,85 ms |
| 50 cm | 256 × 128 | 1,83 s | 2,77 s | 3,36 s | 5,84 ms |
| 25 cm | 512 × 256 | 15,06 s | 21,83 s | 29,30 s | 44,32 ms |

[Časy jednotlivých běhů, percentily a maxima](../../Tests/Reference/ValleyTimings.csv) jsou orientační pro tento stroj. Spuštění ve WebAssembly, výkon v UE a čas snímku vyžadují vlastní měření. Tímto testem se neuzavírá E06.

**Další pokus** by měl použít menší výřez koryta s brodem, stejný přítok a buňku 12,5 cm. Nejprve ověřit na 25 cm, že posunutí hranic výřezu nemění časy vůči celé mapě. Potom poměřit okamžik poklesu pod 17 cm a dobu do znovuotevření na sítích 50, 25 a 12,5 cm. Zůstane-li rozdíl významný, přezkoumat numerické tlumení a popis dna.

## Jak měření zopakovat

Z kořene projektu v prostředí Bash s CMake, překladačem C++17 a Pythonem 3 lze vytvořit všechny podklady bez UE. Výstupní adresář je oddělený od uložených výsledků.

```sh
set -e
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --target ValleyRuns
for i in 1 2 3
do
    mkdir -p "build/bench/$i"
    build/core/ValleyRuns --measure "build/bench/$i"
done
python3 Tests/Reference/CompareGrids.py build/bench/{1,2,3} --out build/report
build/core/ValleyRuns --inflow > build/report/ValleyInflow.csv
```

[Vyhodnocení](../../Tests/Reference/CompareGrids.py) porovnává časové řady a souhrny všech tří opakování, počet a pořadí vzorků, průtoky, bilanci a změny stavů. Do `build/report` uloží čtyři tabulky. Pátou vytvoří poslední příkaz. Pro aktualizaci webu po kontrole výsledků nahraď odpovídající CSV v `Tests/Reference` a spusť [sestavení a kontrolu stránky](E02-E04.md#sestavení-ze-zdrojů).
