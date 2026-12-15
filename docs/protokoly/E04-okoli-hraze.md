# E04 · Zjemnění sítě čtyři metry před hrází

**Při odjezdu v 59,0 s vůz po zjemnění okolí hráze správně zastavil podle reference. V 59,1 až 59,4 s ho obě smíšené sítě stále pustily předčasně.** Za jednu opravenou jízdu jsme zaplatili o 7,7 % delším výpočtem. Výchozí nastavení živého Údolí proto zůstává stejné.

[Průjezdy](../../Tests/Reference/ApproachSummary.csv) · [Maxima pod koly](../../Tests/Reference/ApproachPeaks.csv) · [Hloubky a objemy](../../Tests/Reference/ApproachGauge.csv) · [Rozdíly proti referenci](../../Tests/Reference/ApproachDepth.csv) · [Bilance](../../Tests/Reference/ApproachBalance.csv) · [Časy výpočtu](../../Tests/Reference/ApproachTiming.csv)

## Co vyzkoušet na telefonu

V **Porovnat sítě → Údolí → Profily → Spojení** vyber **Okolí hráze**. Odkaz s koncovkou `#hraz` otevře přímo odjezd v 59,0 s. Telefon přehrává záznamy z C++.

- **Za** znamená začátek jemné sítě 4 m za hrází. **Před** zahrnuje i hráz a poslední čtyři metry nádrže. **Celá** je [referenční výpočet z v18](E04-reference.md) s buňkami 12,5 cm na celé mapě.
- V **Průjezdech** klepni na **Další neshoda**. Od 59,1 s pustí auto obě smíšené sítě. Tlačítko **První průjezd na celé jemné síti** vybere odjezd v 59,5 s.
- V **Hloubkách** porovnej příchod vlny v 17,5 s s ústupem v 61,1 s. Hloubky na měrkách se počítají od dna, při jízdě se odečítá výška mostovky 65 cm.
- Ve **Výkonu** vyber celých 72 s nebo jeden dvanáctisekundový úsek. Tabulka pod grafem uvádí počet buněk a výpočetních kroků za celý běh.

## Rozhodnutí pod koly

Nízký vůz jede po objížďce rychlostí 4 m/s. Pro každý z 61 odjezdů od 54,0 do 60,0 s měříme ve 4 801 polohách vodu nad vozovkou na ploše 25 × 25 cm pod každým kolem. Trasu měříme až do konce i po případném zastavení. Dosažení 20 cm včetně pod kterýmkoli kolem stačí k zastavení.

| Odjezd | Počet jízd | Za | Před | Celá |
|---|---:|---|---|---|
| 54,0–58,9 s | 50 | Zastaví | Zastaví | Zastaví |
| 59,0 s | 1 | Projede | Zastaví | Zastaví |
| 59,1–59,4 s | 4 | Projede | Projede | Zastaví |
| 59,5–60,0 s | 6 | Projede | Projede | Projede |

Při odečtu po 1 cm v 59,0 s rozhodlo pravé přední kolo po ujetí 14,05 m. Maximum u původní varianty bylo 19,9970 cm, u nové 20,0110 cm a v referenci 20,3187 cm. Posun o **0,140 mm** mezi oběma smíšenými sítěmi stačil na změnu výsledku. Pro odjezd v 59,4 s zůstalo na nové síti maximum 19,7351 cm proti referenčním 20,0487 cm.

Shoda s referencí vzrostla z **56 na 57 jízd z 61**. Žádné nové předčasné povolení ani chybné zastavení nepřibylo. Výsledky všech jízd zůstaly stejné při odečtech po 1, 2 i 4 cm (2,5, 5 a 10 ms). Při nejhustším odečtu se průměrná absolutní odchylka maxima vůči referenci snížila z 2,08 na 1,80 mm a největší z 3,27 na 3,14 mm. Jde o časově se překrývající jízdy po jedné vlně. Shoda s jemnou sítí nedokládá přesnost vůči skutečnému proudění.

## Výpočet a bilance

[Generátor měření](../../Tests/Reference/CoupledRuns.cpp) posunul rozhraní z polohy 40 m do 32 m od západního okraje mapy. Hráz leží ve 36 m. Na západě zůstávají buňky 25 cm, na východě mají 12,5 cm. Obě části si předávají vodu i hybnost v obou směrech. Průtok průrvou vychází z výpočtu. [Příprava jemné části](../../Tests/Reference/UniformValley.h) přebírá výšku dna, počáteční hladinu a vnější hrany původních buněk stejně jako reference. Obě poloviny každého 25cm úseku hráze se otevírají společně.

| Za 72 s simulace | Za | Před | Celá |
|---|---:|---:|---:|
| Buněk | 401 408 | 425 984 | 524 288 |
| Kroků | 19 240 | 19 274 | 19 290 |
| Čas výpočtu | 184,78 s | 199,07 s | 290,54 s¹ |
| Přes hráz | 1 867,277 m³ | 1 864,589 m³ | 1 867,996 m³ |
| Odteklo z mapy | 1 354,371 m³ | 1 353,490 m³ | 1 357,397 m³ |

¹ Celá mapa se počítala samostatně ve v18. V novém párovém měření jsme spustili obě smíšené sítě na jednom logickém jádře AMD EPYC 9V74 v Linuxu s GCC 14.2 a optimalizací `-O3`. Každou simulovanou sekundu jsme vystřídali pořadí. Čas zahrnuje výpočet vody a otevírání hráze, bez ukládání, profilů a odečtů pod koly. Přibylo 6,1 % buněk a 14,30 s výpočtu. Původní síť zopakovala všech pět souborů měření z [v17](E04-poloha-site.md) beze změny.

Z počátečních 2 408,089 m³ je v nové jemné části už při startu **190,262 m³**. Za 72 s do ní přes rozhraní přibylo čistých 1 712,798 m³ a před hrází v ní zůstalo 38,472 m³. Rozdíl součtu prvních dvou objemů a poslední zásoby odpovídá vodě, která prošla hrází. [Kontrola](../../Tests/Reference/CompareApproach.py) samostatně sčítá průtok průrvou po jednotlivých krocích. V 721 okamžicích ověřuje zásobu na obou stranách rozhraní, před hrází, v korytě a v metrových úsecích. Největší odchylka bilance nové sítě byla pod 4,79 × 10⁻¹⁰ m³ před zaokrouhlením. Záložka **Bilance** dělí všechny tři výpočty ve společném řezu 48 m za hrází.

## Proč přesnější příchod vlny nestačí

| Měrka v pravé stopě u mostu | Za | Před | Celá |
|---|---:|---:|---:|
| Hloubka v 17,5 s | 20,74 cm | 26,15 cm | 26,71 cm |
| Hloubka v 61,1 s | 85,90 cm | 85,89 cm | 86,06 cm |
| Pokles pod 85 cm při ústupu | 62,6 s | 62,6 s | 63,0 s |

U mostu se největší absolutní odchylka hloubky za celých 72 s snížila z 10,69 na 1,03 cm. Obě maxima nastala při příchodu vlny, kdy byla voda pod mostovkou. Při ústupu v časech 54–65 s se průměrná absolutní odchylka na stejné měrce snížila jen z 1,82 na 1,47 mm. Vůz přijíždí na most několik sekund po odjezdu.

## Ověření

V plném ZIPu jsou obě nová měření v `Mereni/pristup/coupled`. Referenci a potom oba měřené běhy lze zkontrolovat z kořene rozbaleného projektu.

```sh
python3 Tests/Reference/CompareUniform.py Mereni/vlna/uniform --out build/report --check
python3 Tests/Reference/CompareApproach.py Mereni/pristup --out build/report --check
```

Nové párové měření spustíš s CMake, C++17 a Pythonem 3. Poslední příkaz zabere několik minut. Kontroluje výsledky vůči uloženým tabulkám, dobu výpočtu měří znovu.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target ApproachTests
ctest --test-dir build/core -C Release -R FluidJenda.Approach --output-on-failure
cmake --build build/core --config Release --target CheckApproach
```

## Další krok

Zopakovat všechny tři běhy se stejným krokem výpočtu vody 2,5 ms a ověřit, že ho podmínka stability nikde nezkrátila. Dnes každý běh volí krok samostatně. Během prvních čtyř sekund otevírání hráze udělala původní síť 881 kroků, nová i reference 899. Společný krok umožní oddělit vliv časování od vlivu polohy rozhraní. Porovnat průtok průrvou, maxima pod koly a všech 61 rozhodnutí, zejména čtyři zbývající neshody.
