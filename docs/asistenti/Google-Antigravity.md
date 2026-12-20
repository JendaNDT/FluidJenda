# Google Antigravity · jak pokračovat ve FluidJendovi

Začni [společnými pravidly](../../AGENTS.md). Komunikuj s uživatelem česky. Česky piš i dokumentaci, návody, hlášení a všechny uživatelské výstupy. Vlastní rozhraní pluginu musí být české i v anglickém editoru. Zachovej ustálené odborné názvy, fyzikální symboly a jednotky. Přesné názvy souborů, příkazy, klíče, API a položky cizích rozhraní neměň. Při prvním použití stručně vysvětli jejich význam česky.

Přečti [stav nádrže a testů obnovy](../Nadrz-v69.md), [návod k Údolí](../Udoli-3D.md) a [další krok po v69](../Plan-3D.md#dva-rezimy). Nádrž umí obnovit jeden stav i přehrát záznam bez přepočtu. [Porovnání hry a filmu](../protokoly/Film-nadrze.md) zahrnuje první sekundu na sítích 7,5 a 3,75 cm.

**Stav ověření.** Návod je určen pro Antigravity IDE, tedy místní vývojové prostředí. Postup podle dokumentace Googlu nebyl na tomto PC vyzkoušen. Webová či vzdálená úloha nemusí vidět místní editory.

## Pravidla a připojení

1. Otevři složku obsahující `FluidJendaLab.uproject` jako pracovní prostor. Kořenový `AGENTS.md` nese společné pokyny. [Pravidlo pro Antigravity](../../.agents/rules/fluidjenda.md) má `trigger: always_on`, což znamená trvale aktivní pravidlo. V nové konverzaci si nech shrnout obě pravidla. Při odlišné verzi je otevři ručně.
2. V horní části postranního panelu asistenta otevři `… → MCP Servers` (servery MCP), potom `Manage MCP Servers` (správa serverů) a `View raw config` (zobrazit soubor nastavení). Nejdřív zkontroluj existující servery.
3. Pro místní údaje použij soukromý soubor `~/.gemini/config/mcp_config.json` v domovské složce. Toto nastavení může platit i pro další projekty. Do existujícího objektu `mcpServers` přidej jen vybrané položky. Zachovej ostatní nastavení. Soubor pracovního prostoru `.agents/mcp_config.json` s osobními hodnotami do Gitu nedávej.

MCP propojuje asistenta s nástroji. [Předpoklady a kontrola připojení](Pripojeni.md) popisují všechny čtyři servery. Níže je neaktivní vzor. Nahraď `<UE_5.9>` absolutní cestou ke kořeni enginu a `<BLENDER_MCP>` a `<EPIC_MCP>` cestami ke dvěma ověřeným složkám pomocníků. Ověř v nich skutečné názvy programů a souborů. Adresu editoru porovnej s jeho protokolem. Vynech vše, co nepotřebuješ nebo nemáš připravené.

```json
{
  "mcpServers": {
    "blender": {
      "command": "<BLENDER_MCP>/venv/Scripts/python.exe",
      "args": [
        "-I",
        "<BLENDER_MCP>/server.py"
      ]
    },
    "unreal": {
      "serverUrl": "http://127.0.0.1:8000/mcp"
    },
    "unreal_insights": {
      "command": "<UE_5.9>/Engine/Binaries/Win64/UnrealInsightsMCP.exe"
    },
    "epic_launcher": {
      "command": "<EPIC_MCP>/venv/Scripts/python.exe",
      "args": [
        "-I",
        "<EPIC_MCP>/launcher_v2.py"
      ]
    }
  }
}
```

## Kontrola po načtení

Vrať se do správy serverů a ověř jejich stav a nabízené nástroje. Pokud změny ještě nevidíš, otevři novou relaci. `serverUrl` určuje adresu pro přenos přes HTTP, `command` spouštěný program a `args` jeho argumenty. Nesdílej tajné údaje mezi klienty a nepovoluj automaticky všechny operace.

Nejdřív povol jen čtení a spuštění zkontrolovaných místních pomocníků. Vyžádej výpis scén Blenderu (`blender_scenes`), sad nástrojů UE a Insights (`list_toolsets`, pokud je dostupný) a instalací Launcheru (`epic_engine_list_installed`). V UE potvrď `FluidJendaLab.uproject`, aktivní mapu a neuložené změny. Pro nádrž očekávej `/Game/Tank69/Tank69`. V Blenderu porovnej soubor, scénu i objekty. Při nejasnosti nic neměň. Bez MCP zůstaň u dostupných souborů a [testů jádra](../../Lab/Volume3D/README.md).

Oficiální zdroje pro kontrolu podrobností jsou [pravidla pracovního prostoru](https://antigravity.google/docs/rules/?tab=ide) a [nastavení serverů MCP](https://antigravity.google/docs/mcp/?tab=ide).
