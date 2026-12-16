# E05 · Jak přesně počítáme vztlak?

[Video](https://github.com/JendaNDT/FluidJenda/releases/download/v30/Tlak.mp4) · [Přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v30/Tlak.html) · [Výsledky všech běhů](tlak/summary.csv) · [Zopakovat měření](../../Lab/Pressure/README.md)

**U držené nádoby klesla průměrná absolutní chyba síly o 71 %. Při postupném plnění zůstala nádoba na hladině i přes překročení nosnosti.** Experimentální nastavení proto v jádře zůstává volitelné. Přehrávač ho vybírá při otevření, aby šlo snadno porovnat výsledky.

## Co jsme změnili

V [předchozí zkoušce](Volnost-v29.md) se překvapivě nepotopila nádoba s náplní 540 ml. Při volném plování se průměrná síla ve svislém směru po ustálení přiblíží tíze i při nesprávném ponoru. Proto nyní nádobě předepíšeme polohu a měříme sílu potřebnou k rovnováze.

Jádro samostatně eviduje dva zdroje reakce vody na plášť. První pochází z příspěvku stěny k hustotě v částicovém řešiči. Druhý vzniká při vracení středů částic z nepřípustné oblasti u stěny. Celkový impulz a moment se do pohybu předávají pouze jednou.

Původní `Kernel` doplňuje hustotu integrálem jádra Poly6 přes poloprostor. `Contact` tento člen zvenčí vynechává. Nový pokus `HalfKernel` používá polovinu integrálu i odpovídajícího gradientu. Je to experimentální váha mezi dvěma krajními volbami. Samotnou výslednou sílu žádným koeficientem nenásobíme. Kontakt a výpočet uvnitř dutiny zůstávají stejné. Volbu podporují `OpenVessel`, `FloatingVessel` a `FreeVessel`.

## 30 měření při předepsaném ponoru

Nádrž 330 × 270 mm obsahuje 9 342 ml vody. Vnější půdorys nádoby měří 150 × 150 mm, výška je 90 mm. Za 0,40 s posuneme vodorovnou nádobu z výšky dna 60 mm na 40, 45, 50 nebo 55 mm. Pátá zkouška přidává při pohybu na 45 mm vodorovný posun o polovinu rozteče. Mění se tím poloha vůči původním řadám částic i vzdálenost od stěn nádrže. Po zastavení držíme nádobu 0,60 s. Pro porovnání bereme posledních 0,30 s. V těchto bězích zůstala dutina prázdná.

Pro plochu nádrže A, plochu dna nádoby B, objem vody V a výšku dna z je rovnovážný ponor h = (V − A z) / (A − B). Vztlak je ρ g B h. Počítáme s vodou o hustotě 1 000 kg/m³ a tíhovým zrychlením 9,81 m/s². Hladina tedy při ponořování stoupá. Porovnání s klidovým vztahem během pohybu má pouze orientační význam.

| Rozteč | Původní příspěvek | Poloviční příspěvek | Jen kontakt |
|---|---:|---:|---:|
| 10 mm | 1,030 N | **0,332 N** | 1,175 N |
| 15 mm | 2,260 N | **0,630 N** | 1,036 N |
| Všech deset poloh dohromady | 1,645 N | **0,481 N** | 1,105 N |

Tabulka uvádí průměr absolutních odchylek pěti poloh na každou rozteč. Při výšce dna 45 mm a rozteči 10 mm je klidový vztlak 17,673 N. [Původní model](tlak/kernel-10-45-0.csv) dal 18,635 N, [poloviční příspěvek](tlak/half-10-45-0.csv) 17,434 N a [pouhý kontakt](tlak/contact-10-45-0.csv) 16,377 N. Při rozteči 15 mm a výšce 45 mm vyšel nejlépe samotný kontakt. Jde o jedinou geometrii a časový krok nejvýše 1/480 s. Údaje v tabulce neurčují přesnost pro jiné tvary ani pro skutečnou vodu.

## Šest zkoušek vytlačování vody

Vnější dno v průběhu jedné sekundy přiblížíme k podlaze z 60 mm na jednu rozteč a půl sekundy polohu držíme. Nádoba se částečně zaplaví. Z původních 1 350 ml pod půdorysem nádoby zbývá na konci následující objem.

| Mezera | Objem podle rozměrů | Původní příspěvek | Poloviční příspěvek | Jen kontakt |
|---|---:|---:|---:|---:|
| 10 mm | 225 ml | 227 ml | 253 ml | 274 ml |
| 15 mm | 337,5 ml | 347,625 ml | 378 ml | 408,375 ml |

Objem odhadujeme podle počtu středů částic pod půdorysem. U hran proto celý objem jedné částice započteme na jednu stranu. Rozdíl od geometrie může vznikat tímto odečtem i stlačením částic. Celkový objem vody včetně náplně zůstal 9 342 ml. V obou mezerách byl geometrickému objemu nejblíže původní výpočet. Zkouška končí s vodou pod nádobou. Kontakt dvou nepropustných ploch při nulové mezeře zatím neověřuje.

## Devět zkoušek při plnění

Plášť má 1 600 g a v klidu zbývá po okraj rezerva 425 g. Zdroj přidává 180 ml/s od času 0,50 s. Nádoba se může pohybovat svisle a otáčet kolem jedné osy. Tabulka ukazuje výšku středu dna jednu sekundu po ukončení dávky.

| Dávka a rozteč | Původní příspěvek | Poloviční příspěvek | Jen kontakt |
|---|---:|---:|---:|
| 540 ml, 10 mm | 42,74 mm | 40,43 mm | 38,02 mm |
| 540 ml, 15 mm | 47,02 mm | 42,59 mm | 41,99 mm |
| 756 ml, 15 mm | 44,25 mm | 35,10 mm | 31,43 mm |

Ve všech devíti bězích zůstala uvnitř celá dávka a na konci nebyla uvnitř žádná okolní voda. Nádoba klesla hlouběji, přesto se v měřeném čase nepotopila. Změna příspěvku stěny tedy sama o sobě problém neřeší. Žádný z výpočtů nespouští zaplavení podle předem zadané hranice.

## Další zkouška

Při stejných hloubkách změřit sílu při spouštění i zvedání. Zopakovat s delším čekáním po zastavení, při různých rychlostech a s vodou rozrušenou před začátkem pohybu. Sledovat současně sílu na vnější dno, polohu hladiny u okraje a průtok přes něj. Tak půjde odlišit vliv uspořádání částic a zpoždění proudění od chyby na okraji nádoby. Všechna dosavadní měření proběhla mimo Unreal Engine a bez fyzického siloměru.
