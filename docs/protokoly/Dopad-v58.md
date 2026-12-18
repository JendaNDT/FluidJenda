# Dopad vody na hladinu · v58

[Stáhnout ukázky a měření](https://github.com/JendaNDT/FluidJenda/releases/tag/v58) · [Reprodukce](../../Lab/Impact/README.md) · [Přejímací podmínky](../Plan-v58-v64.md#v58)

**Co se změnilo.** Částice ve volném pádu teď při dotyku s hladinou předá nádrži svoji hmotnost a vodorovnou hybnost. Svislý dopad vytvoří kruhy, které se odrážejí od stěn. Odezva plováku je jednosměrná. Jde o výpočet v samostatném C++ jádře. Integrace s Chaos, mapa nádrže a měření v UE5 zatím chybějí.

## Výsledky

Nádrž 0,90 × 0,60 m, 90 × 60 buněk, hloubka 0,12 m, 64,8 l vody. Bez větru, přítoku, odtoku a vnitřních stěn. Jeden vzorek s roztečí 1 cm nese 1 ml vody. Výška pádu je počáteční mezera mezi kontaktním poloměrem částice a hladinou. Deset dávek startuje současně ze dvou řad v různých výškách. Dopadají mezi 115 a 201,67 ms. Měrky A, B a C leží na y = 30,5 cm a postupně na x = 27,5 cm, 0 cm a 53,5 cm. V tabulce je maximum absolutní výchylky vlny u C bez středního vzestupu. Plovák se měří od původní rovnováhy. První vlna znamená překročení 1 µm u C od začátku pokusu.

| Pád | Vzestup průměru | Vlna u C | První vlna | Zdvih plováku | Energie ve 2 s → 60 s |
|---|---:|---:|---:|---:|---:|
| 1 ml z 20 cm | 1,85185 µm | 130,910 µm | 230,00 ms | 223,80 µm | 16,720 → 8,468 µJ |
| 10 × 1 ml z 6,5 až 20 cm | 18,51852 µm | 261,435 µm | 121,67 ms | 380,43 µm | 96,828 → 59,003 µJ |
| 1 ml z 5 cm | 1,85185 µm | 65,996 µm | 208,33 ms | 113,74 µm | 4,243 → 2,150 µJ |
| Bez dopadu | 0 | 0 | žádná | 0 | 0 → 0 |

**Citlivost.** Výchozí krok 1/600 s, 48 × 32 módů. Při 1/1200 s je pro 20 cm rozdíl maxima vlny pod 0,001 µm a čas se v přesnosti kroku nezmění. Maximum plováku klesne o 0,53 µm. Při 96 × 64 módech při původním kroku je maximum vlny 130,758 µm (−0,116 %) a první detekce 250 ms (+20 ms). Slabé předběžné výchylky závisejí na spektrálním ořezu a prahu. První překročení proto zatím nepoužívat jako přesný čas herního zásahu. Maxima pocházejí z jednotlivých kroků, přehrávač ukládá jen 60 vzorků za sekundu.

## Přenos a energie

[LandWaves a ReadPool](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Impact.cpp) používají výšku základní hladiny a vlny ze stejného času. Volající posílá pouze uvolněné částice. Laboratoř žádnou nádobu nemá. Kontaktní pásmo je ±0,48 rozteče. Výběr se seřadí a ověří ještě před změnou polí. Dva současné zásahy mají dvě stopy. Původní Land a Take zůstávají dostupné.

1. Základ stoupne rovnoměrně o objem dělený plochou. Vodorovná hybnost se připíše příslušným sloupcům. Při svislých pádech zůstává základ v klidu. Šikmý přenos ověřuje samostatný test jediné transakce. Následné proudění s proměnlivou hloubkou není součástí tohoto modelu.
2. Vztažná výška pro potenciální energii je původní hladina. Vstup je součet m·(v²/2 + g·Δz). Od něj se odečte změna energie sloupců včetně ρ·g·plocha·Δh²/2. Gravitace působící za letu je už zahrnuta v rychlosti. Přenos trvá nulový čas. Podložka převezme podepsanou svislou hybnost a moment včetně změny výšky středu sloupců. Vlnění nemá střední mód.
3. Pro buzení se použije kladná rychlost přibližování podél normály omezená sestupnou rychlostí. Směrodatná odchylka Gaussovy stopy je maximum ze dvou roztečí a rozměrů nádrže dělených počty módů, zde 2 cm. Energie navíc je omezena na 25 % menší z dostupné a nárazové energie. Jde o volitelný odhad, zatím bez kalibrace podle skutečného pádu. Zbytek energie se do vln nevrací.
4. Výpočet porovnává změnu energie všech módů včetně interference. Půlením intervalu se společně omezí všechny impulzy dávky podle energie i konzervativní obálky 5 % hloubky. U desátého nárazu vyšel koeficient 0,7002. Jeden pád z 20 cm přidal 17,176 µJ při rozpočtu 489,234 µJ. Reakce podložky ve směru z je −1,97835 mN·s.
5. Plovák používá vztah z v57 se statickým ponorem 2 cm, zrychlení 9,81·(η−z)/0,02 + 12·(∂η/∂t−v). Výšku η měříme od klidu. Vlny a plovák běží dvě sekundy, pasivní test poté sleduje energii vln a množství vody do 60 s.

**Srovnání s v23.** Místní přidání 1 ml do jedné buňky vytvoří ihned 10 mm navíc. Samotný Flow dává u C maximum 12,01 µm a první překročení v 348,33 ms. Mřížka s krokem 1 cm rozliší teoreticky délky od 2 cm, modální pole podél os od přibližně 3,8 cm. Ve společném pásmu se obě metody překrývají, pro dlouhé vlny se navíc blíží stejnému fyzikálnímu limitu. Proto se zde místní přenos a plné modální buzení nesčítají. Místní varianta slouží ke srovnání, její zvýšení hladiny samo vyžaduje potenciální energii.

## Ověření a omezení

- **B1** Největší chyba hmotnosti při přenosech a kontrolách do 60 s je pod 6,1 × 10⁻¹² kg. Vzestup odpovídá 10⁻⁶ m³ / 0,54 m² na dávku. Kontrola probíhá v double před exportem.
- **B2** Dva oddělené zásahy, jeden šikmý, kontrolují vodorovnou hybnost, podepsanou reakci a moment kolem počátku do 10⁻¹² v SI. Plovák zatím není druhým tělesem uzavřené bilance.
- **B3** Po dopadu energie nepřekročí dostupný rozpočet. Test s předchozí vlnou a velmi malým rozpočtem vynutí omezení. Pasivní modální krok používá analytický viskózní útlum z v57 bez přídavného numerického tlumení. Ztráty při samotném sloučení jsou modelové. Test kontroluje horní mez růstu, neměří fyzikální účinnost přenosu.
- **B4** Pevný krok při 30, 60 a 120 FPS dává totožné události a konečnou odezvu ve stejném programu. Obnova z kopie v paměti po 0,1 s před prvními dopady. Obnova z verzovaného souboru zůstává ve v60.
- **B5** Duplicitní nebo chybné indexy, nesouhlas času či materiálu a neplatná účinnost převod odmítnou. Sucho, stěna, změna dna, nepodporované rozměry, otevřený okraj, nerovnoměrná hloubka, odchylka hloubky přes 1 % nebo velká amplituda vedou k odečtu základní hladiny. Po úspěšném náhradním Land se stav vln vypne, důvod zůstane v ImpactReport. Před novým pokusem je třeba společně inicializovat hodiny. Stávající testy v23 a v57 včetně odrazu zůstaly v sadě.

Blender 4.3.2 obsahuje čtyři scény po 121 snímcích a při 24 FPS přehrává děj rychlostí 0,4×. Kontrola po znovuotevření porovnává klíče povrchu, polohu plováku i viditelnost a polohy padajících dávek. Barva zesiluje kontrast sklonu. Koule znázorňují objem padajících vzorků. Jde o zaznamenaná data, bez nového řešení fyziky v Blenderu. Přehrávač pracuje offline a u několika dopadů v jednom snímku uvádí přesný čas zvolené události.
