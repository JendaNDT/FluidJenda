# FluidJenda v58 · První spuštění na Windows

Tento balíček obsahuje zdrojový projekt FluidJendaLab, plugin FluidJenda a skript pro sestavení a zkoušku Údolí. Počítá s instalací Unreal Engine 5 a Visual Studia s nástroji pro vývoj her v C++ a Windows SDK odpovídajícími verzi enginu. Na počítači bez nich lze otevřít přiložený soubor Dopad.html se čtyřmi pokusy.

## Postup

1. Rozbal celý archiv například do C:\Dev. Ve složce FluidJenda vedle souboru FluidJendaLab.uproject otevři PowerShell.
2. Pokud máš jedinou standardní instalaci z Epic Games Launcheru, spusť následující příkaz.

```powershell
.\Tools\Start-FluidJenda.ps1 -Play
```

Při více instalacích přidej parametr `-UnrealRoot` s cestou ke složce obsahující adresář Engine. Skript vypíše verzi enginu, sestaví cíl editoru pro Win64, spustí zkoušku bez grafiky a při úspěchu otevře hru. Pokud Windows blokuje spuštění staženého skriptu, můžeš místo něj vytvořit projektové soubory přes nabídku .uproject a zvolit ve Visual Studiu `Development Editor` pro `Win64` (vývojové sestavení editoru pro 64bitová Windows).

3. Při automatické zkoušce očekávej návratový kód 0 a řádek `FluidJendaSmoke PASS` v novém souboru Saved\Logs\Smoke-*.log. Při chybě sestavení zaznamenej první chybu s názvem souboru a verzí UE.
4. V okně spusť klávesou P výpust, klávesou K ulož stav, klávesou F zkus brod, klávesou L načti stav a klávesou G zkus objížďku. Mezerník pozastavuje a obnovuje běh. Klávesou R obnovíš scénu.

Automatická zkouška ověřuje výběr oleje a předání viskozity, povrchového napětí, smáčivosti a kontaktního úhlu do nastavení částic, odmítnutí neplatné hustoty, vodu v Údolí, přetlak 23 544 Pa při hloubce 240 cm, průtok, bilanci a obnovu stavu. Údolí používá vodu. SurfaceExchange::LandWaves a SurfaceWaves jsou volitelné součásti C++ jádra. Pokusy s vlnami běží mimo Unreal a do Údolí zatím nejsou zapojené. V projektu UE5 se první zkouška zaměřuje na Údolí a načtení parametrů. Samostatné jádro prošlo testy na Windows s MSVC. Sestavení s UE5, Unreal Header Tool, spuštění a zabalení hry zatím čekají na ověření.

[Podrobný postup a ovládání](https://github.com/JendaNDT/FluidJenda/blob/v58/START.md#nový-počítač-s-windows-a-ue-5) · [Výsledky v58](https://github.com/JendaNDT/FluidJenda/blob/v58/docs/protokoly/Dopad-v58.md)
