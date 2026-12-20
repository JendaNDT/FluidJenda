# ChatGPT a místní Codex · jak pokračovat ve FluidJendovi

Začni [společnými pravidly](../../AGENTS.md). Komunikuj s uživatelem česky. Česky piš i dokumentaci, návody, hlášení a všechny uživatelské výstupy. Vlastní rozhraní pluginu musí být české i v anglickém editoru. Zachovej ustálené odborné názvy, fyzikální symboly a jednotky. Přesné názvy souborů, příkazy, klíče, API a položky cizích rozhraní neměň. Při prvním použití stručně vysvětli jejich význam česky.

Přečti [stav nádrže a testů obnovy](../Nadrz-v69.md), [návod k Údolí](../Udoli-3D.md) a [další krok po v69](../Plan-3D.md#dva-rezimy). Nádrž umí obnovit jeden stav i přehrát záznam bez přepočtu. [Porovnání hry a filmu](../protokoly/Film-nadrze.md) zahrnuje první sekundu na sítích 7,5 a 3,75 cm.

## ChatGPT v prohlížeči

1. V `Settings → Plugins` (Nastavení → Doplňky) vyber GitHub, přihlas se u GitHubu a povol přístup jen k potřebnému repozitáři `JendaNDT/FluidJenda`. Dostupnost závisí na účtu a správci.
2. Vlož pokyn „Načti z větve main soubor AGENTS.md a návody pro v69. Česky shrň, co už funguje a co zbývá ověřit. Nic neupravuj.“ Když připojení chybí, přilož potřebné soubory bez citlivých údajů.
3. Přístup k repozitáři sám nezpřístupní neodeslané změny, místní programy ani okna. Pro sestavování a práci se scénou vyber relaci Codexu, která opravdu běží na počítači s projektem. Ověř to kontrolou pracovní složky a nástrojů.

## Codex na počítači s editory

1. Otevři místní kořen projektu. V novém vlákně požádej o shrnutí načtených pravidel `AGENTS.md` a ověření `git status -sb`. Výpis ukáže větev a rozpracované soubory.
2. Pokud je dostupný příkazový řádek Codexu, použij `codex mcp list` pro seznam připojení. Jeho výstup může obsahovat osobní cesty. Na tomto PC už existují všechny čtyři záznamy. Nepřidávej je podruhé.
3. Pro vlastní nastavení je výchozím místem `~/.codex/config.toml`, kde `~` označuje domovskou složku uživatele. Jestli používáš vlastní `CODEX_HOME`, hledej soubor tam. Přidej jen chybějící oddíly do soukromého nastavení. Nezapisuj je do repozitáře. Po změně ověř nové vlákno.

MCP propojuje asistenta s nástroji. [Předpoklady a kontrola připojení](Pripojeni.md) popisují všechny čtyři servery. Níže je neaktivní vzor. Nahraď `<UE_5.9>` absolutní cestou ke kořeni enginu a `<BLENDER_MCP>` a `<EPIC_MCP>` cestami ke dvěma ověřeným složkám pomocníků. Ověř v nich skutečné názvy programů a souborů. Adresu editoru porovnej s jeho protokolem. Vynech vše, co nepotřebuješ nebo nemáš připravené.

```toml
[mcp_servers.blender]
command = "<BLENDER_MCP>/venv/Scripts/python.exe"
args = ["-I","<BLENDER_MCP>/server.py"]

[mcp_servers.unreal]
url = "http://127.0.0.1:8000/mcp"

[mcp_servers.unreal_insights]
command = "<UE_5.9>/Engine/Binaries/Win64/UnrealInsightsMCP.exe"

[mcp_servers.epic_launcher]
command = "<EPIC_MCP>/venv/Scripts/python.exe"
args = ["-I","<EPIC_MCP>/launcher_v2.py"]
```

## První kontrola

Nejdřív povol jen čtení a spuštění zkontrolovaných místních pomocníků. Vyžádej výpis scén Blenderu (`blender_scenes`), sad nástrojů UE a Insights (`list_toolsets`, pokud je dostupný) a instalací Launcheru (`epic_engine_list_installed`). V UE potvrď `FluidJendaLab.uproject`, aktivní mapu a neuložené změny. Pro nádrž očekávej `/Game/Tank69/Tank69`. V Blenderu porovnej soubor, scénu i objekty. Při nejasnosti nic neměň. Bez MCP zůstaň u dostupných souborů a [testů jádra](../../Lab/Volume3D/README.md).

**Rozsah ověření.** Na tomto PC byly zkontrolovány místní záznamy Codexu a tři procesy s přenosem přes standardní vstup a výstup. Editor a Fab byly ověřeny v předchozí relaci. Stav ověř znovu, zvlášť po změně projektu nebo restartu.

Oficiální zdroje pro kontrolu podrobností jsou [připojení GitHubu v ChatGPT](https://help.openai.com/en/articles/11145903-connecting-github-to-chatgpt), [načítání AGENTS.md](https://developers.openai.com/codex/guides/agents-md/) a [nastavení MCP v Codexu](https://developers.openai.com/codex/mcp/).
