# v68 · Časování a návrat souvislého proudu

**Čas výpočtu je v laboratoři oddělený od záznamu. Dopad na P7 zůstává otevřený.** Dosavadní varianta splňuje toleranci P7 v 16 z 28 případů. Pokusná ztráta rychlosti na hraně zlepšuje polohu výsledného zatížení, ale zhoršuje smáčení a impuls P7. Zůstává vypnutá. Nastavení [nádrže v69](../Nadrz-v69.md) se nemění.

[Graf vývoje impulsu na všech sítích](v68-proud/porovnani.html) · [Tabulka obou variant](v68-proud/porovnani.csv) · [Šest kontrol časování](v68-proud/casovani.csv) · [Opakování výpočtu](../../Lab/Volume3D/README.md) · [Předchozí pokus](Stopa-v68.md)

## Co změnila frekvence ukládání

Dříve jemný záznam vyžádal po každé milisekundě nový stav řešiče. Tím změnil délky kroků i postup při překročení meze stability. V obou režimech teď [laboratoř](../../Lab/Volume3D/SurfaceLab.cpp) počítá po blocích 10 ms a uvnitř používá podkroky podle omezení řešiče. Dočasné odečty při zamítnutí pokusu zahodí. Záznam zveřejní až po přijetí výpočtu. Do jádra přibyl volitelný pozorovatel pro volnou hladinu.

- Tlak se během podkroku bere jako konstantní. Do každého intervalu patří část impulsu úměrná délce překryvu. Pro špičku rozhoduje maximum přes zasahující podkroky. Tvar vody se přebírá z posledního dokončeného podkroku. Podrobnější výstup neobsahuje nové fyzikální kroky.
- Na dělení 32 × 20 × 32 buněk na metr se shodují oba způsoby záznamu ve všech šesti dvojicích běhů, včetně společných stavů, řezů, smáčení, počtů kroků a opakování. Největší rozdíl mezi integrály ve výstupních tabulkách P1 a P7 po součtu deseti intervalů je 5,50 × 10⁻¹² Pa·s. Zvlášť se kontrolují i impulsy P5, P6 a P8.
- U dosavadní varianty při limitu 1 ms oba výstupy vykázaly 2 614 podkroků, 57 opakování a 64,7746 Pa·s na P7. Při limitech 2 / 1 / 0,5 ms se všechny tři soubory s běžným záznamem po 10 ms shodují po bajtech s předchozím během. Změna **limitu fyzikálního kroku** dál mění výsledek.

## Kde se proud vrací

Ve variantě `kapky` zůstává [dosavadní přenos](Stopa-v68.md). Varianta `hrana` přidává volbu `--edge`. [Při přenosu hybnosti](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Advection.cpp) se u stoupající vody sleduje přírůstek dostupných bočních průřezů ΔA nad hranou. Pro svislý průřez A se odhaduje ztráta při rozšíření pomocí K = (ΔA / (A + ΔA))². Rychlost w se dělí výrazem 1 + K w Δt / (2 Δx). Jde o místní aproximaci. Nezachycuje postupné odtržení vodního listu ani skutečnou turbulenci. Parametry čidel do ní nevstupují. Volba nezasahuje do klesající vody, řídkých kapek ani proudění bez rozšíření.

Časy jsou konce intervalů po 10 ms. Nástup tlaku P7 je první interval v okně nárazu s impulsem alespoň 0,86271 Pa·s, tedy 10 % nejvyššího naměřeného desetimilisekundového impulsu. Smáčení značí první odečet s alespoň 10 % mokré plochy sondy od začátku pokusu. Práh slouží pouze k porovnání simulací. Pro smáčení nemáme samostatnou experimentální řadu.

| Veličina, medián 28 případů | Měření | Kapky | Hrana |
|---|---:|---:|---:|
| Nástup tlaku P7 | 1,07 s | 1,285 s | 1,230 s |
| Smáčení P7 | — | 1,30 s | 1,35 s |
| Impuls P7 od 0,90 do 1,20 s | 19,28 Pa·s | 0,00045 Pa·s | 0,00254 Pa·s |
| Poloha sestupného toku do 1,20 s | — | 571,1 mm | 591,9 mm |
| Poloha zatížení P5 až P8 | 758,9 mm | 721,3 mm | 728,5 mm |
| Absolutní odchylka polohy zatížení | — | 37,7 mm | 30,4 mm |
| Průměrná absolutní chyba čtyř impulsů v jednom běhu | — | 67,73 Pa·s | 61,15 Pa·s |

Poloha sestupu je vážená klesajícím průtokem v řezu nad hranou mezi 0,90 a 1,20 s. Řez může zahrnovat i vodu, která kvádr mine. Polohu zatížení odhadujeme jako průměr souřadnic čidel vážený kladnou částí jejich celkových impulsů od 0,90 do 1,40 s. Je to odhad ze čtyř míst. Skutečné místo prvního dotyku vodního listu z něj nelze určit. V tabulce uvádíme i polohy sond po omezení na dostupné stěny. Pro chyby jednotlivých tlakových impulsů se zachovává znaménko.

**Proč dřívější tlak nestačí.** Při dělení 32 × 30 × 32 a limitu 1 ms přišel ve variantě s hranou první výrazný impuls P7 v 1,22 s. Celých 1,397 Pa·s připadlo na odhad reakce tenké vrstvy. Při posledním odečtu v intervalu byla mokrá plocha nulová. Práh smáčení nastal až v 1,35 s. U 17 z 28 pokusů s hranou tvoří tento odhad přes 90 % prvního výrazného impulsu. U dosavadní varianty takový případ nenastal. Poslední odečet nevylučuje krátký dotyk uvnitř intervalu.

Kontrola po 1 ms na dělení 32 × 20 × 32 ukázala ve variantě s hranou nulové smáčení P7 ve všech deseti odečtech prvního výrazného intervalu pro všechny tři limity kroku. Při limitu 1 ms se celý impuls 1,248 Pa·s do 1,26 s v tomto intervalu připsal tenké vrstvě. Smáčení dosáhlo 10 % až v 1,426 s, tedy po skončení okna nárazu. U dosavadní varianty při limitu 2 ms dal naopak první výrazný impuls v 1,21 s výhradně tlak plynu. Pouhé odečtení reakce vrstvy by nevyřešilo pozdní příchod vody.

## Rozhodnutí podle MARIN

Měření P7 od 0,90 do 1,40 s činí 92,98 Pa·s. Pásmo ±15 % odpovídá 79,04 až 106,93 Pa·s. Současně se sledují P1, hladiny H2 a H4 i zachování objemu. Původní D05 hodnotí jiné okno P7 od 0,40 do 0,90 s. Platí nezměněné [vyhodnocení](../../Tests/Reference/SurfaceChecks.py).

| Splněné případy | Kapky | Hrana |
|---|---:|---:|
| P7, hlavní řada | 3/10 | 1/10 |
| P7, mezisítě | 10/12 | 0/12 |
| P7, krychlové buňky | 3/6 | 1/6 |
| P7 celkem | 16/28 | 2/28 |
| Náraz včetně ostatních mezí | 15/28 | 2/28 |
| Původní D05 | 0/28 | 0/28 |

Ve variantě s hranou uspěla pro P7 pouze dělení 32 × 32 × 32 a 28 × 28 × 28 při limitu 1 ms. Rozpětí P7 je 24,24 až 194,97 Pa·s proti 55,79 až 158,91 Pa·s bez ztráty. Maximální relativní odchylka objemu v obou řadách je pod 8,3 × 10⁻¹². [Nové porovnání](../../Tests/Reference/StreamComparison.py) vrací kód 1. Výsledky úplného nárazu i D05 se u všech 56 řádků shodují s původním ověřením. Pro dosavadní řadu byly využity i dříve uložené běhy se stejnou fyzikou.

Prošly všechny testy Release (316), cílené testy Debug (61), kontrola přístupů do paměti ve 25 skupinách přenosu, syntetické zkoušky a kontrolní spuštění v UE 5.9 bez grafiky. Další krok je sledovat spodní rozhraní souvislého proudu během celého podkroku, oddělit skutečný kontakt od odhadu reakce nad mezerou a ověřit přenos normálové hybnosti na nakloněném listu se známou dráhou. Pak zopakovat obě okna na všech sítích bez posunu časů či čidel.
