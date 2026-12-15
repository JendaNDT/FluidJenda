# E04 · Ústup vlny mezi hrází a objížďkou

**V pravé stopě je na jemnější síti víc vody, přestože v celém metru koryta u mostu je jí méně.** V čase 61,1 s je rozdíl pod pravým předním kolem +7,80 mm, v ose koryta −9,81 mm a v objemu vody v daném metru −24,14 litru. Pro výsledek jízdy je důležité i rozložení vody napříč korytem.

[Průběh v kritickém období](../../Tests/Reference/ProfileWindow.csv) · [Profily ve 13 časech](../../Tests/Reference/ProfileSnapshots.csv) · [Časy poklesu](../../Tests/Reference/ProfileRecession.csv) · [Předchozí pokus](E04-sireni-vlny.md)

## Co zkusit na telefonu

Otevři **Porovnat sítě → Údolí → Profily** nebo použij odkaz s koncovkou `#profily`. Výchozí pohled ukazuje okolí objížďky v čase 61,1 s. Graf ukazuje rozdíl mezi výsledky na sítích 12,5 a 25 cm. Kladné hodnoty znamenají, že jemnější síť dává vyšší výsledek.

1. Klepni na **Max. rozdíl**. Graf skočí do zatáčky 54 m od hráze. V tomto místě má jemná síť na straně pravé stopy o 43,68 mm víc vody.
2. Vyber **Objížďka** a přepínej mezi **Hloubka**, **Průtok**, **Zásoba** a **Pokles**. V čase 61,1 s je v pravé stopě nad mostovkou 19,99 a 20,77 cm. Při změně času na **62,4 s** jsou pod hranicí 20 cm obě sítě.
3. Přepni na **Celý tok** a vyber **Hráz**. Na začátku výřezu je přítok shodný. Rozdíl v zásobě vody je zde větší než u mostu. Tlačítko **Max. rozdíl** vždy hledá největší absolutní rozdíl v právě viditelné části grafu.

## Kde se výsledky rozcházejí

Měříme vzdálenost ve směru x od hráze v x = 36 m. Vzdálenost 65 m označuje začátek měřicí plochy pod kolem v x = 101 m. Odchylky jsou vztažené k výsledku sítě 25 cm se stejnými časovými kroky jako jemná síť.

| Vzdálenost od hráze | Rozdíl hloubky na straně pravé stopy v 61,1 s |
|---:|---:|
| 0 m · vstupní profil | +371,27 mm |
| 1 m | +4,33 mm |
| 29 m · brod | −16,23 mm |
| 54 m · zatáčka | +43,68 mm |
| 59 m | −1,30 mm |
| 60 m | +0,09 mm |
| 61 m | +1,68 mm |
| 62 m | +3,49 mm |
| 63 m | +5,32 mm |
| 64 m | +6,63 mm |
| 65 m · objížďka | +7,80 mm |

**U hráze.** V prvním metru je v 61,1 s na jemné síti o 1,412 m³ vody víc. Mezi vstupním a následujícím profilem klesne rozdíl hloubky z 371,27 na 4,33 mm. Tento profil vyhodnocujeme zvlášť, protože zde řešič přímo předepisuje tok vody i hybnosti ze záznamu. Odezva na takovou hranici může záviset na velikosti buňky. Z tohoto pokusu nelze určit její podíl na výsledku u mostu.

**V zatáčce.** Ve všech 111 vzorcích od 54,0 do 65,0 s byl největší absolutní rozdíl hloubky na straně pravé stopy mezi 1. a 65. metrem v profilu 54 m. Rozdíl se pohyboval od +33,58 do +47,47 mm. Měrky mají pevnou polohu vůči ose koryta. Z této řady měření nelze vyčíst dráhu jednotlivé částice vody.

**Před objížďkou.** Ve všech 14 vzorcích od 61,1 do 62,4 s začíná poslední souvislá řada kladných, směrem k mostu rostoucích rozdílů v profilu 60 m. Rozdíl je tam zpočátku jen 0,09 mm. Hodnotu 1 mm v této řadě překročí v profilu 61 m. Jde o popis průběhu za těchto podmínek. Z pouhé vzdálenosti nelze určit místo fyzikální příčiny.

## Co rozhoduje u mostu

| Měření v 61,1 s | Síť 25 cm | Síť 12,5 cm |
|---|---:|---:|
| Hloubka od dna v pravé stopě | 84,986 cm | 85,766 cm |
| Hloubka v ose koryta | 69,549 cm | 68,568 cm |
| Hloubka na druhé straně | 51,256 cm | 52,815 cm |
| Rychlost poklesu v pravé stopě | 7,016 mm/s | 6,696 mm/s |
| Přítok do metrového úseku | 20,395 m³/s | 20,445 m³/s |
| Odtok z metrového úseku | 20,473 m³/s | 20,516 m³/s |
| Zásoba v metrovém úseku | 7,999 m³ | 7,975 m³ |
| Zaplněná plocha průřezu | 7,942 m² | 7,926 m² |

Na obou sítích voda z úseku ubývá. V pravé stopě podkročí mez 85 cm od dna v časech **61,1 a 62,4 s**. Osa koryta klesne pod tutéž výšku v časech 49,8 a 48,7 s. V ose koryta tedy jemná síť dosáhne meze dříve, v pravé stopě později. Také při porovnání celé zaplněné plochy chybí obdobné zpoždění. Při poklesu pod 65, 70 a 75 % maxima hrubší sítě dosáhla jemná síť těchto mezí stejně brzy nebo o 0,2 s dříve.

U kola záleží i na poloze zkušební hranice. Při poklesu pod 80, 85 a 90 cm od dna se časy na obou sítích liší o 0,5, 1,3 a 0,4 s. V živé hře zůstává limit nízkého vozu 20 cm nad mostovkou. Tento pokus neposkytuje nezávislé měření pro volbu přesnější sítě.

## Metoda a kontroly

- [WaveRuns](../../Tests/Reference/WaveRuns.cpp) používá shodný vstup, dno i rozvrh 26 589 kroků z [pokusu se šířením vlny](E04-sireni-vlny.md). Soubory s průběhem vlny, časovými kroky a odečty pod všemi koly se v obou přehráních shodovaly po jednotlivých bajtech s předchozí verzí.
- [Měření](../../Tests/Reference/Profiles.h) pokrývá 92 metrových úseků od x = 36 do x = 128 m a 721 časových okamžiků po 0,1 s. Na každé síti vzniklo 66 332 záznamů. Zásoba je součet objemů přes celou šířku daného úseku. Zaplněná plocha je průměr plochy průřezu v prvních 25 cm úseku.
- Osa je střed nejnižší buňky společného dna v daném řezu. Tři měrky používají stejné čtverce 25 × 25 cm v ose a 3,5 m na každou stranu v souřadnici y. Měrka na straně nižšího y u objížďky odpovídá původnímu odečtu v pravé stopě. Ve všech ostatních řezech jsou to pomocné měrky bez mostovky.
- [Řešič](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Flow.cpp) vrací podepsaný průtok přes vnitřní hrany před krokem. Integrujeme pouze skutečně přijatý krok. Do původně suchého úseku přiteklo tolik, kolik v něm zůstalo a odteklo. Největší absolutní odchylka na kterékoli síti byla pod 1,6 × 10⁻¹⁰ m³.
- [Vyhodnocení](../../Tests/Reference/CompareProfiles.py) kontroluje také návaznost sousedních řezů, vstup, celkový objem, odtok a původní měrku u mostu. Průtok a rychlost poklesu jsou průměry za sekundu se středem ve zvoleném čase. Časy poklesu označují první vzorek pod mezí po posledním dosažení nebo překročení meze. Prázdná hodnota znamená, že takový přechod do 72 s chybí.

## Zopakování

Po rozbalení ZIPu stačí v kořeni projektu spustit Python 3. V adresářích `Mereni/vlna/matched` a `Mereni/vlna/fine` najdeš `profiles.csv`. Sloupce `in_m3` a `out_m3` obsahují kumulativní objemy od začátku průrvy. V tabulce `ProfileSnapshots.csv` jsou už přepočtené na průtoky v m³/s.

```sh
python3 Tests/Reference/CompareProfiles.py Mereni/vlna --out build/report --check
```

Úplný přepočet v C++17 zahrnuje i kontrolu původních průjezdů. Trvá několik minut.

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target ProfileTests
ctest --test-dir build/core -C Release -R FluidJenda.Profile --output-on-failure
cmake --build build/core --config Release --target CheckProfiles
```

## Další krok

Posunout vstupní řez ze 36 na 40 m. Zaznamenat v novém řezu průtok a obě složky toku hybnosti z téhož výpočtu na síti 25 cm. Opakovat kontrolu na hrubé síti a porovnat oba výřezy na jemné síti. Pokud velká odchylka sleduje novou hranici, změříme, jak daleko se její vliv přenáší a zda mění 13 sporných jízd.
