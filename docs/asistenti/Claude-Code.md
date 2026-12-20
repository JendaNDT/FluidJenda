# Claude Code · jak pokračovat ve FluidJendovi

Začni [společnými pravidly](../../AGENTS.md). Komunikuj s uživatelem česky. Česky piš i dokumentaci, návody, hlášení a všechny uživatelské výstupy. Vlastní rozhraní pluginu musí být české i v anglickém editoru. Zachovej ustálené odborné názvy, fyzikální symboly a jednotky. Přesné názvy souborů, příkazy, klíče, API a položky cizích rozhraní neměň. Při prvním použití stručně vysvětli jejich význam česky.

Přečti [stav nádrže a testů obnovy](../Nadrz-v69.md), [návod k Údolí](../Udoli-3D.md) a [další krok po v69](../Plan-3D.md#dva-rezimy). Nádrž umí obnovit jeden stav i přehrát záznam bez přepočtu. [Porovnání hry a filmu](../protokoly/Film-nadrze.md) zahrnuje první sekundu na sítích 7,5 a 3,75 cm.

**Stav ověření.** Postup vychází z dokumentace výrobce. Claude Code nebyl na tomto PC při této kontrole vyzkoušen. Nepřebírá automaticky servery Codexu.

## Místní projekt a oprávnění

1. V PowerShellu otevři složku s `FluidJendaLab.uproject`. Příkaz `claude` spustí klienta, pokud je už nainstalovaný. Důvěru potvrď až po kontrole projektu.
2. [CLAUDE.md](../../CLAUDE.md) načítá společný soubor pomocí `@AGENTS.md`. Příkaz `/memory` ukáže zdroje instrukcí. Pokud je správa organizace vynechala, požádej o ruční přečtení souborů v povoleném rozsahu.
3. V PowerShellu použij `claude mcp list` pro výpis serverů. Přidávej pouze chybějící. Volba `--scope local` uloží údaje soukromě pro aktuální projekt do `~/.claude.json` v domovské složce. Volba `--transport` určuje způsob spojení. Za oddělovačem `--` následuje program spouštěný klientem a jeho argumenty. Neschvaluj cizí soubor `.mcp.json` bez kontroly.

MCP propojuje asistenta s nástroji. [Předpoklady a kontrola připojení](Pripojeni.md) popisují všechny čtyři servery. Níže je neaktivní vzor. Nahraď `<UE_5.9>` absolutní cestou ke kořeni enginu a `<BLENDER_MCP>` a `<EPIC_MCP>` cestami ke dvěma ověřeným složkám pomocníků. Ověř v nich skutečné názvy programů a souborů. Adresu editoru porovnej s jeho protokolem. Vynech vše, co nepotřebuješ nebo nemáš připravené.

```powershell
claude mcp add --scope local --transport stdio blender -- "<BLENDER_MCP>/venv/Scripts/python.exe" -I "<BLENDER_MCP>/server.py"
claude mcp add --scope local --transport http unreal "http://127.0.0.1:8000/mcp"
claude mcp add --scope local --transport stdio unreal_insights -- "<UE_5.9>/Engine/Binaries/Win64/UnrealInsightsMCP.exe"
claude mcp add --scope local --transport stdio epic_launcher -- "<EPIC_MCP>/venv/Scripts/python.exe" -I "<EPIC_MCP>/launcher_v2.py"
```

## Kontrola v novém sezení

Spusť `claude` ve stejném adresáři a otevři `/mcp`, tedy přehled připojení. Při chybě zkontroluj cestu k programu, argumenty a místní oprávnění. Zachovej rozhodování o jednotlivých zápisech.

Nejdřív povol jen čtení a spuštění zkontrolovaných místních pomocníků. Vyžádej výpis scén Blenderu (`blender_scenes`), sad nástrojů UE a Insights (`list_toolsets`, pokud je dostupný) a instalací Launcheru (`epic_engine_list_installed`). V UE potvrď `FluidJendaLab.uproject`, aktivní mapu a neuložené změny. Pro nádrž očekávej `/Game/Tank69/Tank69`. V Blenderu porovnej soubor, scénu i objekty. Při nejasnosti nic neměň. Bez MCP zůstaň u dostupných souborů a [testů jádra](../../Lab/Volume3D/README.md).

Oficiální zdroje pro kontrolu podrobností jsou [projektové pokyny a jejich načítání](https://code.claude.com/docs/en/memory) a [připojení MCP a rozsah nastavení](https://code.claude.com/docs/en/mcp).
