# v68 · Proud nad nízkou překážkou

**P7 vyhověla ve všech 28 případech.** Dříve vyhověla ve 24. Největší absolutní odchylka impulsu je 13,51 % na síti 36 buněk/m při kroku do 0,5 ms. Celý náraz vyhověl ve 24 případech z 28, původní zkouška D05 v žádném. Prostorové rozložení tlaku zůstává nepřesné. Pokusná volba je ve výchozím nastavení vypnutá a nádrž v69 se nemění.

[Porovnání průběhů](v68-koruna/porovnani.html) · [Impulsy, hladiny a objem](v68-koruna/porovnani.csv) · [Pořadí nárazu](v68-koruna/poradi.csv) · [Poloha vody](v68-koruna/prichod.csv) · [Časování](v68-koruna/casovani.csv) · [Opakování pokusu](../../Lab/Volume3D/README.md)

## Co se měří

Stejně jako u [předchozího pokusu](Rohy-v68.md) sčítáme tlakové impulsy z přijatých kroků v čase 0,90–1,40 s. Sonda P7 zůstává na X = 0,733 m, Y = 0,026 m. Měření MARIN je 92,9833 Pa·s. Pro každý jednotlivý případ platí ±15 % (79,036 až 106,931 Pa·s). Před porovnáním se čas neposouvá. D05 má původní okno 0,40–0,90 s.

Jde o 28 kombinací prostorového a časového dělení. Prvních 22 již používá alespoň 32 buněk/m ve směru proudu a na výšku. Posledních šest zachovává původní krychlovou síť, bez zjemnění. Krok je v této řadě nejvýše 1 ms. V průběhu vývoje jsme na stejných datech zkoušeli různé varianty přenosu, tření a kontaktu. Výsledky proto nejsou nezávislou validací.

## Co mění pokusná volba `--rim`

Vstupem je výška kvádru v metrech. Pokud na ni připadá méně než pět buněk, tedy pod dosavadní mezí pro zjemnění `--crest`, aktivuje se úprava na původní síti. Je to volba pro laboratorní úlohu s jediným kvádrem. Působí na celou výpočetní oblast, včetně vody před překážkou. Není to obecný rozpoznávač jednotlivých překážek.

- Při vodorovném přenosu svislé hybnosti počítáme sklon svislé rychlosti ze dvou jednostranných rozdílů. Při shodném znaménku bereme menší absolutní sklon (omezovač minmod). Na obou stranách přenosu se použije stejná oprava. Pokud je dolní buňka částečně prázdná, chybí otevřená sousední stěna nebo je příliš málo vody, zůstává přenos prvního řádu.
- U suché mezery pod souvislou vodou rozlišujeme volný prostor uvnitř buňky a otevřenou cestu k atmosféře přes sousední stěnu. Pokud má tlaková rovnice už otevřené rozhraní k plynu, nepřidáváme ještě samostatný volný tok do téže mezery. Výpočet tlaku zachyceného vzduchu se nemění.
- U horní hrany rozlišujeme průchozí sloupec a vodu nad stupněm. Polovina objemu průchozího sloupce patří dolnímu otvoru, druhá polovina a všechna voda nad stupněm hornímu. Součet vždy zachová celý objem. Toto pravidlo používáme pro svislou složku uvnitř oblasti, pokud střed řezu leží v překážce a buňka už byla zaplavena. Příznak `flooded` se pamatuje do poklesu zaplnění pod polovinu. Při prvním smáčení zůstává dosavadní rozdělení. Pro svislé rohy dál platí předchozí pravidlo.
- Na celé rovné svislé stěně uvnitř oblasti oddělujeme normálovou reakci od tečného tření. U řezů a vodorovné horní plochy ponecháváme původní odpor překážky. Vnější stěny i rovina symetrie zůstávají beze změny.

Pro plochou stěnu odhadujeme smykové napětí podle vztahu pro turbulentní proud na hladké desce. Počítáme místní Reynoldsovo číslo Re = |u| Δ / ν, kde u je tečná složka rychlosti, Δ délka buňky v tomto směru a ν kinematická viskozita. Součinitel kvadratického odporu odhadujeme jako 0,037 / max(1, Re)⁰·², nejméně tření stěny a nejvýše odpor překážky. Pro nulovou viskozitu použijeme jen nastavené meze. Jde o aproximaci s délkou buňky místo délky vyvinuté mezní vrstvy. Neřeší přechod mezi laminárním a turbulentním prouděním.

## Výsledky

Všech 10 hlavních a 12 mezilehlých běhů dalo bajtově shodné časové řady s předchozí verzí. V krychlové řadě se počet úspěchů P7 zvýšil ze dvou na šest. Průměr absolutních procentních chyb P7 ve všech 28 případech klesl z 13,90 na 7,65 %. Medián se mírně zhoršil z 6,50 na 6,61 %.

| Buněk/m | P7 dříve (Pa·s) | P7 nyní (Pa·s) | Chyba P7 | Nástup (s) | Posun sítě Y o půl buňky (Pa·s) |
|---:|---:|---:|---:|---:|---:|
| 20 | 154,03 | 103,45 | +11,26 % | 1,16 | 103,40 |
| 22 | 30,11 | 87,05 | −6,38 % | 1,31 | 154,18 |
| 24 | 91,70 | 80,96 | −12,93 % | 1,31 | 50,72 |
| 26 | 154,32 | 99,60 | +7,12 % | 1,24 | 67,38 |
| 28 | 90,21 | 84,30 | −9,34 % | 1,33 | 55,63 |
| 30 | 115,21 | 98,17 | +5,57 % | 1,30 | 6,31 |

Nástup výrazného zatížení v měření je 1,07 s. V okamžiku měřeného nárazu je na síti 30 sonda suchá, nejnižší buňka se souvislou vodou začíná až ve výšce 0,20 m a svislá rychlost je ještě kladná. V měřicím okně tvoří 27,79 Pa·s částečný kontakt (1 až 99 % smáčení) a 70,38 Pa·s téměř plný kontakt. Přímý příspěvek plynu v tomto okně je nulový.

| Impuls (Pa·s) | P5 | P6 | P7 | P8 |
|---|---:|---:|---:|---:|
| Měření | 96,64 | 81,48 | 92,98 | 47,09 |
| Krychlová síť 30 | 0,00 | 23,33 | 98,17 | 140,25 |

Měření ukazuje první výrazný náraz na P6 v 1,05 s a poslední na P8 v 1,22 s. Na síti 30 přichází jako první P8 v 1,27 s, poté P7 v 1,30 s a P6 až v 1,35 s. P5 v daném okně ani nedosáhne rozlišovacího prahu. Shoda jednoho integrálu by proto sama o sobě nepotvrdila správný směr postupu kontaktu.

Průměrná absolutní chyba profilu P5–P8 se ve všech případech mírně zhoršila z 65,46 na 65,60 Pa·s. Na sítích 20, 22, 26 a 28 je výsledný impuls P5 dokonce záporný. Záporné hodnoty jsme neořízli. Těžiště kladného zatížení leží ve směru proudu o 27 až 49 mm dál než v měření. U krajních sond může hrubá síť posunout odečet na nejbližší dostupnou stěnu. Skutečné souřadnice jsou v tabulce porovnání.

Posun příčné sítě zachovává polohu sond i překážky. Uspěl jen jeden ze šesti takových případů. Dalších 12 běhů posouvá podélně překážku a sondy o ±10 mm, čímž se mění i vzdálenost od stavidla. Všechny posuny vyhodnocujeme zvlášť. Na sítích 24 a 30 a v obou hlavních bězích 36 překročila střední kvadratická odchylka hladiny H2 mez 3 cm. Další krok je rozlišit obtékání boční hrany a okamžik odtržení spodního rozhraní od horní plochy, včetně ověření záporných tlaků při odvětrání. Rozhodující bude poloha i čas celé stopy, včetně posunů sítě.

## Co jsme v krátkých bězích vyloučili

Bez rozdělení průchozího sloupce podle geometrie dávala předposlední varianta na síti 30 impuls 107,58 Pa·s a na síti 24 impuls 92,80 Pa·s. Po úpravě se změnily právě tyto dvě krychlové řady. Síť 30 se zlepšila a síť 24 se přiblížila dolní mezi.

Samotné tření rovné stěny se součinitelem 0,003 dalo na síti 20 hodnotu 102,45 Pa·s a na síti 30 hodnotu 113,42 Pa·s. Změna odvětrání při oddalování vody na síti 30 vedla ve zkoušených variantách k 109,99 až 125,22 Pa·s. Prosté rozšíření pravidla pro svislé rohy také na horní hranu ve všech směrech dalo 115,36 Pa·s. Při úpravě jen svislé složky se naopak impuls propadl na 36,57 Pa·s. Tyto průzkumné běhy končily v 1,40 s. Do tabulek úplných dvousekundových běhů nevstupují. V uložené variantě používáme stejné rovnice i součinitele pro všechny krychlové sítě.

## Další kontroly

[Bilance nad překážkou](v68-koruna/bilance.csv) · [Příčné rozložení](v68-koruna/prurez.csv) · [Kontakt v podkrocích](v68-koruna/smaceni.csv) · [Posuny](v68-koruna/posun.csv)

`Rim` ověřuje přenos hybnosti v uzavřeném víru v obou osách a směrech, klouzání filmu po obou stranách svislé stěny, tlak v devíti řezech horní hrany, neplatná nastavení a návrat k původní metodě od pěti vrstev. `RimContact` porovnává 81 dosednutí na různě vysoké dno. `RimSlab` kontroluje 108 pádů souvislé vrstvy s různou mezerou a tloušťkou. Tyto zkoušky izolují části modelu. Ve skutečném pokusu se navíc kombinuje rozstřik, odvětrání a boční odtok.

Největší relativní změna objemu byla pod 1,02 × 10⁻¹¹ a největší chyba bilance nad překážkou v podkroku pod 9,61 × 10⁻¹⁷ m³. Na krychlových sítích 20, 24 a 30 se při záznamu po 1 a 10 ms shodovaly fyzikální kroky, opakování i řezy. Rozdíl integrálů byl pod 6,51 × 10⁻¹² Pa·s. Skripty odmítly deset chybných vstupů a neúplných záznamů.

Po poslední úpravě rozdělení hmotnosti jsme zopakovali všech šest krychlových případů i 18 posunů. V ostatních 22 případech je tato větev vypnutá. Použili jsme jejich dvousekundové běhy před poslední úpravou a znovu ověřili shodu obou intervalů záznamu na síti 32 × 20 × 32 buněk/m s krokem do 1 ms.

Prošlo 330/330 testů Release, 75/75 vybraných testů Debug a 35 skupin s kontrolou paměti AddressSanitizer. Kontrolou paměti prošla i laboratoř. V UE 5.9 prošlo sestavení a pět kontrol bez grafiky včetně vzduchu a nádrže v69. V Unrealu běžel výchozí režim, pokusná varianta v laboratoři. Samostatný výpočet v `SurfaceChecks.py` potvrdil výsledky nárazu i D05 ve všech 56 záznamech. Porovnání MARIN vrací kód 1 kvůli otevřeným fyzikálním mezím.
