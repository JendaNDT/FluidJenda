# E04 · Vliv kroku vody na objížďku

**Sjednocení kroku vody na 2,5 ms nezměnilo ani jedno rozhodnutí.** Při zjemnění před hrází stále projedou čtyři auta, která by na souvislé jemné síti zastavila. Jde o odjezdy v 59,1 až 59,4 s po průrvě. Výchozí režim živé simulace proto zůstává adaptivní.

[Souhrn](../../Tests/Reference/FixedSummary.csv) · [Změny vůči v19](../../Tests/Reference/FixedChanges.csv) · [Kola na smíšených sítích](../../Tests/Reference/FixedPeaks.csv) · [Kola na souvislé síti](../../Tests/Reference/FixedUniformPeaks.csv)

## Zkouška na mobilu

V **Porovnat sítě → Údolí → Profily → Spojení** vyber **Pevný krok** nebo použij koncovku `#krok`. Odjezd v 59,0 s ukazuje rozdílné rozhodnutí obou smíšených sítí. Klepni na **Další neshoda** a přepínej **Krok vody**. Odjezd i poloha měrky zůstanou vybrané. Druhý přepínač u odjezdu mění četnost odečtu pod koly. Telefon přehrává výsledky výpočtů v C++.

## Výsledky

| Počátek sítě 12,5 cm | Kroky ve v19 | Kroky ve v20 | První průjezd v obou bězích | Shoda s pevnou referencí |
|---|---:|---:|---:|---:|
| 4 m za hrází | 19 240 | 28 800 | 59,0 s | 56 ze 61 |
| 4 m před hrází | 19 274 | 28 800 | 59,1 s | 57 ze 61 |
| Celá mapa | 19 290 | 28 800 | 59,5 s | referenční výpočet |

Při odjezdu v 59,0 s činila maximální výška vody nad mostovkou pod koly postupně 19,9922 cm, 20,0056 cm a 20,3094 cm. V 59,4 s ukázala varianta před hrází 19,7273 cm a reference 20,0368 cm. Ve všech třech případech rozhodovalo pravé přední kolo. Limit 20 cm včetně, plocha odečtu 25 × 25 cm i rychlost 4 m/s zůstaly stejné jako při [měření ve v19](E04-okoli-hraze.md).

Při odečtu po 1 cm změna časového kroku posunula maxima v absolutní hodnotě nejvýše o 0,116 mm, 0,119 mm a 0,149 mm. Mezi variantou před hrází a souvislou sítí při stejném časování zůstal největší rozdíl 3,095 mm. Samotné časování tedy v tomto pokusu zbývající neshody nevysvětluje. Test nerozlišuje vliv rozlišení vzdálenější části nádrže a způsobu předávání vody přes rozhraní. Referenční síť je srovnávací model. Skutečná přesnost v terénu nebyla měřena.

## Způsob měření

- [Generátor propojených sítí](../../Tests/Reference/CoupledRuns.cpp) a [souvislá síť](../../Tests/Reference/UniformRuns.cpp) odvozují cílové časy z čísla kroku. Při zkrácení kroku nebo opakování kvůli stabilitě se běh ukončí s chybou. Oba výpočty otevřou průrvu v průběhu 1 600 kroků. Průtok vyplývá z proudění.
- [Kontrola](../../Tests/Reference/CompareFixed.py) ověřila přesnou shodu všech 28 800 okamžiků, nulový počet opakování a bilanci. Při 721 odečtech byla největší absolutní odchylka zásoby na třech sítích postupně 4,59 × 10⁻¹⁰, 4,63 × 10⁻¹⁰ a 2,17 × 10⁻⁹ m³. Po 72 s prošlo průrvou 1 867,257 m³, 1 864,567 m³ a 1 867,969 m³.
- Pro každý výpočet se zaznamenalo 61 jízd × 4 801 poloh × 4 kola. Opakované vyhodnocení po 1, 2 i 4 cm dalo stejná rozhodnutí. Jízdy sdílejí jednu vlnu.
- Obě smíšené sítě se střídaly po jedné sekundě simulace na jednom logickém jádře AMD EPYC 9V74. Výpočet trval 314,38 s a 343,51 s. Souvislá síť běžela souběžně na druhém jádře 496,27 s. Časy ovlivňuje souběžná práce v cloudovém prostředí. Procentuální změnu proti dřívějším běhům s jiným zatížením z nich neodvozujeme.

[Časy po sekundách](../../Tests/Reference/FixedTiming.csv) · [Bilance smíšených sítí](../../Tests/Reference/FixedBalance.csv) · [Bilance reference](../../Tests/Reference/FixedUniformBalance.csv) · [Měrky](../../Tests/Reference/FixedGauge.csv) · [Měrky reference](../../Tests/Reference/FixedUniformGauge.csv) · [Odchylky hloubky](../../Tests/Reference/FixedDepth.csv)

## Opakování

Z kořene plného balíčku spustí následující příkaz vyhodnocení již uložených měření.

```sh
python3 Tests/Reference/CompareFixed.py Mereni/pevny-krok --out build/report --check
```

Čerstvý výpočet všech tří vln lze spustit i z malého balíčku. Na jednom jádře vyžaduje řádově desítky minut.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target CheckFixed
```
