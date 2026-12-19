# FluidJenda v60 · První spuštění na Windows

Tento balíček obsahuje zdrojový projekt FluidJendaLab, plugin FluidJenda a skript pro sestavení a zkoušku Údolí. Počítá s instalací Unreal Engine 5 a Visual Studia s nástroji pro vývoj her v C++ a Windows SDK odpovídajícími verzi enginu. Na počítači bez nich lze otevřít přiložený soubor Provoz.html s grafem obnovy a měřením CPU.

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

## Co ověřit ve v60

Při automatické zkoušce se krátce připojí samostatná nádrž. Pro bod (115, 210, 700) cm očekáváme základ 712 cm, zvlněnou hladinu 712,075 cm a rychlost vlny ve směru Z 1,5 cm/s. Po uložení, posunu a načtení se musí obnovit stejná výška a revize. Poté se připojí běžné Údolí. V jeho výchozí konfiguraci používej volbu Base. Volba WithWaves vyžaduje kompatibilní vlny.

Po prvním sestavení ověř v Blueprintu uzly Sample Water Detailed a Sample Water Batch. Zkontroluj shodu výsledku pro stejnou pozici, vrstvu a čas. Při měření v Unreal Insights sleduj události FluidJenda_QueryBase, FluidJenda_QueryBatch, FluidJenda_AdvanceValley, FluidJenda_SaveValley, FluidJenda_LoadValley a FluidJenda_HUD. Pro kontrolu snímku GPU bude potřeba skutečná vykreslovaná scéna.

Samostatné jádro prošlo testy na Windows s MSVC a na Linuxu s GCC. Sestavení s Unreal Header Tool, spuštění v editoru, funkčnost uzlů a zabalení hry ještě čekají na ověření. Laboratorní nádrže fungují v C++ mimo Chaos.

[Podrobný postup a ovládání](https://github.com/JendaNDT/FluidJenda/blob/v60/START.md#nový-počítač-s-windows-a-ue-5) · [Výsledky v60](https://github.com/JendaNDT/FluidJenda/blob/v60/docs/protokoly/Provoz-v60.md)
