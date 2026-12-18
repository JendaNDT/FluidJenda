# Laboratoř vlnění · v57

[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v57/Vlny.html) · [Video všech pokusů](https://github.com/JendaNDT/FluidJenda/releases/download/v57/Vlny.mp4) · [Blender](https://github.com/JendaNDT/FluidJenda/releases/download/v57/Vlny.blend) · [Data a snímky](https://github.com/JendaNDT/FluidJenda/releases/download/v57/Vlny-data.zip)

![Setkání vln ve dvou zdrojích](../media/Vlny-v57.jpg)

## Jak se dívat

Stáhni Vlny.html a otevři v aktuálním Edge nebo Chromu. Přehrávač obsahuje všechna data. Začíná uprostřed pokusu se dvěma zdroji. Kliknutím do mapy přemístíš měřicí bod, šipkami na mapě jej posuneš o jeden vzorek. V grafu vybereš čas. Volba **Sklon hladiny** zvýrazní směr a strmost vlny. Pro odečet výšky přepni na **Výška hladiny**. Nula je klidná hladina. Graf energie ukazuje procenta z maxima každého běhu. Číselný údaj nad grafem je celková energie vln v dané nádrži.

V Blenderu 4.3.2 otevři Vlny.blend a vyber scénu. Snímky 1 až 121 odpovídají 121 měřením. Doba fyzikálního kroku mezi snímky je uložena ve vlastnosti scény `SecondsPerSample`. Mezerník spustí časovou osu, F12 vykreslí snímek. Výšky jsou v metrech. Barva podle sklonu pomáhá poznat i malé změny, povrch je pro vykreslení vyhlazený. Video využívá mapy výšky přímo z jádra s pevnou barevnou škálou pro každý pokus. Všech osm pokusů je ve videu přehráno po 121 snímcích při 24 fps. Fyzikální čas je uveden v obrazu.

## Osm pokusů

| Pokus | Co počítáme | Co sledovat |
|---|---|---|
| Kapka deště | Impulz 1,8 µN·s se směrodatnou odchylkou 2,5 mm v nádrži 12 × 8 cm. Napětí 0,072 N/m. | Oddělování krátkých vlnek, největší zachycená výchylka 0,126 mm. |
| Kámen | Širší impulz 4 mN·s, odchylka 26 mm, hloubka 12 cm. | Šíření kruhů od středu k odrazivým stěnám. |
| Dva zdroje | Dva současné impulzy po 2 mN·s v 32 a 68 % délky nádrže. | Uprostřed se výchylky přesně sčítají v mezích testu. |
| Odraz | Zdroj v 80 % délky nádrže. | Pravá stěna odpovídá zrcadlovému zdroji na opačné straně. |
| Mělčina | Rovinná vlna v 16m žlabu, dno stoupá mezi šestým a osmým metrem. | Vrchol zpomalí při přechodu z 16 na 4 cm. |
| Poryv | Čtyři pohyblivé oblasti tlaku postupují doprava rychlostí 0,48 m/s po dobu 1 s. | Po odeznění poryvu vlnění pokračuje. Na konci 1,5 s zbývá 0,112 mJ. |
| Útlum | Voda, olej a med, vždy stejná počáteční stojatá vlna dlouhá 6 cm s amplitudou 0,6 mm. | Tři časové řady v jednom grafu. Přepnutí kapaliny zachová čas i polohu bodu. |
| Plovák | Vztlak a odpor při svislém pohybu uprostřed nádrže, ponor v klidu 2 cm. | Největší zachycená výchylka plováku 6,33 mm. Porovnej průběh s hladinou. |

Kapka a kámen představují tlakový účinek nárazu. Výpočet nepřidává objem kapky, neřeší ponoření kamene ani odstřik. Všechny pokusy kromě mělčiny předpokládají malé výchylky, stálou hloubku, klidné pozadí a obdélníkové stěny. Poryv je předepsaný tlak, bez atmosférického modelu. Plovák má jediný stupeň volnosti. Nevrací energii do vln a jeho energie se do grafu nezapočítává.

## Kontrola rychlosti a tlumení

V žlabu používáme původní `Flow` s 960 buňkami po délce. Do zobrazení přenášíme průměr vždy deseti buněk a stejný příčný profil. Rychlost vrcholu odvozujeme z časového odstupu maxim na dvou měrkách vzdálených 2 m. Počáteční vlna je gaussovská s odchylkou 0,57 m, středem ve 2 m a počátečním průtokem doprava.

| Hloubka | Malá vlna podle √(gh) | Výchozí amplituda 0,6 mm | Výchozí amplituda 3 mm |
|---|---:|---:|---:|
| 16 cm | 1,253 m/s | 1,260 m/s | 1,284 m/s |
| 4 cm | 0,626 m/s | 0,637 m/s | 0,675 m/s |

Vyšší pulz překročil na mělčině 6% toleranci proti teorii malých amplitud. Oba běhy jsou součástí programu, v přehrávači je menší pulz. Výsledek může ovlivnit nelinearita, numerický útlum a změna tvaru vrcholu. Vztah √(gh) předpokládá dlouhé vlny v mělké vodě. V žlabu počítáme energii výchylky a vodorovného proudění pro celou zobrazenou šířku, včetně numerických ztrát.

Při srovnání kapalin jsme vynechali povrchové napětí, aby se stejná vlna lišila pouze kinematickou viskozitou v pohybové rovnici. Energie je vztažená k počáteční hodnotě každé kapaliny.

| Kapalina | Hustota v kg/m³ | Dynamická viskozita v Pa·s | Energie po 0,6 s |
|---|---:|---:|---:|
| Voda | 1 000 | 0,001 | 97,45 % |
| Olej | 900 | 0,065 | 15,44 % |
| Med | 1 420 | 10 | 1,83 % |

Jde o výsledky lineárního modelu. Zvláště pro med přesahujeme běžnou platnost aproximace pro slabě viskózní vlny. Výsledky nejsou kalibrací na skutečné kapaliny.

## Jak funguje jádro

`SurfaceWaves` v C++ rozkládá výchylku do kosinových módů s nulovou normálovou derivací na stěnách. Vynechává konstantní mód, takže perturbace má nulový průměr. Pro vlnové číslo k a hloubku h používáme G = k tanh(kh), úhlovou frekvenci ω² = (g + σk²/ρ) G a tlumení β = 2νk². Každý mód bez vnějšího buzení řeší rovnici η″ + 2βη′ + ω²η = 0. Časový krok vychází z analytického řešení včetně přetlumeného případu. Energie módu na jednotku plochy je ρ/2 krát prostorový průměr součtu η′²/G a (g + σk²/ρ)η².

V testu bez viskozity se fázová rychlost určuje z času do první změny znaménka stojaté vlny. Při hloubce 5 cm a délce vlny 60, 6 a 1,5 cm vychází postupně 0,671, 0,318 a 0,231 m/s. Jde o rychlost odpovídající postupné vlně. Test porovnává periodu s disperzním vztahem. Zkouška odrazu používá druhou nádrž dvojnásobné délky se symetrickým buzením.

Prošlo 177 testů mimo Unreal včetně sedmi nových. Dva běhy vytvořily totožné tabulky i pole hladin. Po opětovném otevření souboru Blenderu jsme ověřili 1 210 sad výšek a všechny polohy plováku. [Opakování pokusů](../../Lab/Waves/README.md)

## Hranice v57

Modul je dostupný v samostatném jádře C++. Údolí zatím používá původní proudění. Vlnění není propojeno s událostmi z částic, dotazy v UE5 ani GPU materiálem. Sestavení na Windows a výkon v editoru zbývá ověřit. Další krok je během [prvního spuštění UE5](../Start-UE5-v57.md) ověřit základní sestavení a poté ve zkušební nádrži porovnat výšku vykreslené hladiny s dotazem na výšku a rychlost ve stejném místě a čase.
