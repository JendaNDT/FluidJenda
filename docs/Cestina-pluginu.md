# Čeština výsledného pluginu FluidJenda

**Podmínka přijetí.** Člověk bez znalosti angličtiny musí zvládnout použít všechny funkce FluidJendy, i když má Unreal Editor přepnutý do angličtiny. Týká se to také ukázek, nápovědy, instalace, hlášení a případných dalších panelů. Vlastní nabídky Unreal Enginu, Blenderu a jiných programů zůstávají v jazyce těchto aplikací. V návodech uváděj jejich skutečné názvy spolu s českým významem.

## Co je dnes dostupné

Následující zjištění vycházejí z kontroly zdrojů v69. Vzhled všech položek přímo v anglickém editoru a v distribuovaném balíčku se ještě musí ověřit.

| Oblast | Zjištění ve v69 |
|---|---|
| [Popis pluginu](../Plugins/FluidJenda/FluidJenda.uplugin) | Popis v seznamu doplňků je anglický a mluví o mělké vodě a dotazech v jednotkách SI. Deklarovány jsou dva běhové moduly. V jejich zdrojích nebyl nalezen vlastní panel editoru, samostatná stránka nastavení ani vlastní sada tlačítek editoru. |
| [Veřejné rozhraní](../Plugins/FluidJenda/Source/FluidJendaRuntime/Public) | Hlavičky obsahují 15 funkcí zpřístupněných vizuálnímu programování Blueprint a 64 deklarovaných vlastností včetně vnitřních. Chybí výslovná metadata `DisplayName` (zobrazovaný název), `ToolTip` (nápověda při najetí) a `Units` (jednotky). Část komentářů pro nápovědu je anglicky. Počet deklarací není počet viditelných ovládacích prvků. |
| [Odečty vody](../Plugins/FluidJenda/Source/FluidJendaRuntime/Public/FluidJendaSubsystem.h) a [materiál](../Plugins/FluidJenda/Source/FluidJendaRuntime/Public/FluidJendaMaterial.h) | Dostupné jsou jednotlivé, podrobné i dávkové odečty, čas simulace a vlastnosti kapaliny. Například `Wet` znamená vodu v místě dotazu, `Dry` sucho, `Stale` zastaralý výsledek, `Outside` místo mimo oblast a `Invalid` neplatný odečet. `Capillarity` je skupina nastavení kapilarity. |
| Další komponenty | Zpřístupňují pokusy se směsmi a tepelnou komorou, ovládání zvuku a vyčištění efektu pěny. [Prostorové dotazy v69](../Plugins/FluidJenda/Source/FluidJendaRuntime/Public/FluidJendaVolumeComponent.h) jsou zatím v C++. Funkce pro čtení prostorového snímku zde nemají samostatné uzly Blueprint. |
| [Nádrž](../Source/FluidJendaLab/Private/TankHUD.cpp) a [chyby výpočtu](../Source/FluidJendaLab/Private/TankView.cpp) | Ovládací panel nádrže je česky. Při chybě výpočtu se ale přímo zobrazuje `Result.reason`, tedy technický důvod z jádra, který může být anglicky. Také názvy objektů v [předloze mapy](../Tools/Tank69.py) jako `Sluice` (stavidlo) zůstávají anglické. |

## Jak mají vypadat popisky

Vnitřní identifikátory a formát uložených dat zachovej stabilní. Odděl od nich zobrazované názvy a nápovědu. České výchozí texty musí fungovat i bez českého jazykového balíčku editoru. Výraz „pin“ označuje vstup nebo výstup uzlu Blueprint.

| Identifikátor nebo symbol | Navržený popisek | Co vysvětlit uživateli |
|---|---|---|
| `SampleWater` | Odečíst vodu v bodě | Nejprve ověř stav odečtu. Čas se zadává v sekundách simulace. |
| `PositionCm` | Poloha ve světě (cm) | Souřadnice dotazu v Unreal Enginu. |
| `DepthCm` | Hloubka vody (cm) | Výška vodního sloupce nad dnem. |
| `BottomPressurePa` | Přetlak u dna (Pa) | Hydrostatický přetlak bez atmosférického tlaku a nárazové špičky. |
| `CustomViscosityPaS` | Dynamická viskozita μ (Pa·s) | Vyjadřuje odpor kapaliny proti vzájemnému posunu vrstev. |
| ν | Kinematická viskozita ν (m²/s) | Podíl dynamické viskozity a hustoty, ν = μ/ρ. Není to hodnota pole `CustomViscosityPaS`. |
| `StepTank` | Posunout pokus se směsí o krok | Rozlišit pokus se směsí od kroku prostorové nádrže. |

Zachovej zavedené odborné názvy, značky a jednotky. U méně známých pojmů přidej krátké české vysvětlení. Chyba musí říct, co se stalo, zda zůstal stav zachovaný a jak pokračovat. Původní technický kód lze ponechat v podrobnostech. Například při porušeném souboru má uživatel číst „Soubor nádrže je poškozený. Stav se nezměnil. Zkus načíst nepoškozenou zálohu.“

## Jak češtinu převzít

1. V čistém projektu s anglickým editorem zkontrolovat seznam doplňků, přidání komponenty, panely, nastavení, tlačítka a všechny vlastní nápovědy. U dosud nevytvořených prvků evidovat, že nejsou dostupné.
2. Vyhledat funkce podle českých názvů, propojit uzly a ověřit názvy vstupů a výstupů, stavové volby, rozměry a převody jednotek. Otevřít také starší uložený Blueprint a zkontrolovat zachované propojení.
3. Projít nádrž i Údolí a zkusit neplatný odečet a poškozenou kopii uloženého stavu. Zkontrolovat diakritiku, čitelnost, chybové zprávy a další postup v editoru i v zabalené hře.
4. Výsledky doložit seznamem funkcí a snímky. Neověřenou položku označit jako otevřenou. Přijetí podle [D16](Plan-3D.md#cestina-pluginu) vyžaduje, aby všechny dodané uživatelské části FluidJendy šly obsloužit česky.
