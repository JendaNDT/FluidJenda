# FluidJenda v62 · První spuštění na Windows

Tento balíček obsahuje zdrojový projekt FluidJendaLab, plugin FluidJenda a skript pro sestavení a zkoušku Údolí. Počítá s instalací Unreal Engine 5 a Visual Studia s nástroji pro vývoj her v C++ a Windows SDK odpovídajícími verzi enginu. Na počítači bez nich lze otevřít přiložený soubor Smesi.html s řezy nádrží a optickou referencí.

## Postup

1. Rozbal celý archiv například do C:\Dev. Ve složce FluidJenda vedle souboru FluidJendaLab.uproject otevři PowerShell.
2. Pokud máš jedinou standardní instalaci z Epic Games Launcheru, spusť následující příkaz.

```powershell
.\Tools\Start-FluidJenda.ps1 -Play
```

Při více instalacích přidej parametr `-UnrealRoot` s cestou ke složce obsahující adresář Engine. Skript vypíše verzi enginu, sestaví cíl editoru pro Win64, spustí zkoušku bez grafiky a při úspěchu otevře hru. Pokud Windows blokuje spuštění staženého skriptu, můžeš místo něj vytvořit projektové soubory přes nabídku .uproject a zvolit ve Visual Studiu `Development Editor` pro `Win64` (vývojové sestavení editoru pro 64bitová Windows).

3. Při automatické zkoušce očekávej návratový kód 0 a řádek `FluidJendaSmoke PASS` v novém souboru Saved\Logs\Smoke-*.log. Při chybě sestavení zaznamenej první chybu s názvem souboru a verzí UE.
4. V okně spusť klávesou P výpust, klávesou K ulož stav, klávesou F zkus brod, klávesou L načti stav a klávesou G zkus objížďku. Mezerník pozastavuje a obnovuje běh. Klávesou R obnovíš scénu.

Automatická zkouška ověřuje výběr oleje a předání viskozity, povrchového napětí, smáčivosti a kontaktního úhlu do nastavení částic, odmítnutí neplatné hustoty, vodu v Údolí, přetlak 23 544 Pa při hloubce 240 cm, průtok, bilanci a obnovu stavu. Údolí používá vodu. Klávesy K a L v této scéně dál používají původní formát Údolí.

## Co ověřit ve v62

Při automatické zkoušce se krátce připojí samostatná nádrž. Pro bod (115, 210, 700) cm očekáváme základ 712 cm, zvlněnou hladinu 712,075 cm a rychlost vlny ve směru Z 1,5 cm/s. Po uložení, posunu a načtení se musí obnovit stejná výška a revize. Součástí stejného testu je obnovení pěny s pokrytím první buňky 50 % a jednoho vzorku vzduchu. Poté se připojí běžné Údolí. V jeho výchozí konfiguraci používej volbu Base. Volba WithWaves vyžaduje kompatibilní vlny.

Po prvním sestavení ověř v Blueprintu uzly Sample Water Detailed a Sample Water Batch. Zkontroluj shodu výsledku pro stejnou pozici, vrstvu a čas. Při měření v Unreal Insights sleduj události FluidJenda_QueryBase, FluidJenda_QueryBatch, FluidJenda_AdvanceValley, FluidJenda_SaveValley, FluidJenda_LoadValley a FluidJenda_HUD. Pro kontrolu snímku GPU bude potřeba skutečná vykreslovaná scéna.

## Směsi v62

Skript po sestavení kontroluje také zdrojovou komponentu `UFluidJendaMixtureComponent`. Dočasně založí nádrž se dvěma vrstvami, přepne polohu vzorku mezi olejem, vodou a vzduchem a zkusí první krok rozpouštění. Výchozí herní scéna zůstává Údolí. Pro optický pokus si v editoru připrav samostatného aktéra a dynamickou instanci materiálu. Hotová mapa ani materiál pro směsi v archivu nejsou.

1. Přidej komponentu Fluid Jenda Mixture a přiřaď Camera Material. V Blueprintu spusť Reset Tank s volbou Layers, Stirred Oil, Solute nebo Honey. Rozměr dna je 10 × 10 cm. Volba Solute přidává 100 g suché složky, Honey zahrnuje 18 g vody v medu.
2. Volej Step Tank v pevném kroku 0,01 s. Čas z vykreslování akumuluj, po každém úspěšném kroku odečti 0,01 s. Při chybě zastav smyčku. Pro roztok je prvních 12 s předepsaný pohyb. Vnější nádrž C++ lze přímo číst přes Present.
3. Volej Sample Camera jednou za snímek s polohou v lokálních centimetrech od dolního rohu a délkou dráhy v jednom prostředí v cm. Pro Layers ověř v bodech (5, 5, 3), (5, 5, 6) a (5, 5, 8) cm postupně vodu, olej a vzduch. Indexy lomu mají být 1,333, 1,467 a 1. Ve vzduchu se propustnost vrací k bílé. Kladná návratová hodnota označuje úspěšný odečet i mimo nádrž.
4. Materiál přijímá skaláry FJInside, FJLayer (1 voda, 2 olej, 3 roztok, 0 vzduch nebo rozhraní), FJIOR, FJMassFraction a FJOilVolume. Vektory FJAbsorption a FJScattering jsou v m⁻¹, FJTransmission je již vypočtený lineární přímý přenos RGB. Útlum započítej jednou. Pro více vrstev je nutné paprsek rozdělit a počítat lom na jednotlivých rozhraních.
5. Porovnej obraz se záložkou Optika v Smesi.html. Vykreslení vrstev, ponoření kamery, měření času snímku v Unreal Insights a sestavení zabalené hry zbývá ověřit na skutečném PC s UE5.

Samostatné jádro prošlo testy na Windows s MSVC a na Linuxu s GCC. Sestavení s Unreal Header Tool, spuštění v editoru, funkčnost uzlů a zabalení hry ještě čekají na ověření. Laboratorní nádrže fungují v C++ mimo Chaos.

[Podrobný postup a ovládání](https://github.com/JendaNDT/FluidJenda/blob/v62/START.md#nový-počítač-s-windows-a-ue-5) · [Výsledky v62](https://github.com/JendaNDT/FluidJenda/blob/v62/docs/protokoly/Smesi-v62.md)
