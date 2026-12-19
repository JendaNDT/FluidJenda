# Jak ověřit připojení ke správnému projektu

Komunikuj s uživatelem česky. Česky piš i dokumentaci, návody, hlášení a všechny uživatelské výstupy. Vlastní rozhraní pluginu musí být české i v anglickém editoru. Zachovej ustálené odborné názvy, fyzikální symboly a jednotky. Přesné názvy souborů, příkazy, klíče, API a položky cizích rozhraní neměň. Při prvním použití stručně vysvětli jejich význam česky.

Vyber [ChatGPT a Codex](ChatGPT-Codex.md), [Claude Code](Claude-Code.md) nebo [Google Antigravity](Google-Antigravity.md). V každém klientu nejprve zkus čtení. Následující zadání můžeš zkopírovat do nového chatu.

> Přečti AGENTS.md a zjisti větev, poslední změnu a neuloženou práci. Pouze čtením ověř, zda vidíš FluidJendaLab, kterou mapu má otevřenou editor a zda běží hra. U Blenderu uveď soubor a scénu. Nic neotvírej, nepřepínej, neukládej ani nezavírej. Pokud něco nelze zjistit, řekni co. Odpověz česky bez soukromých cest.

## Co musí být připravené

MCP je rozhraní mezi asistentem a nástroji. Při spojení `stdio` spouští klient místní pomocný proces a komunikuje s ním přes standardní vstup a výstup. Při `Streamable HTTP` se klient připojuje na adresu běžícího serveru. Adresa `127.0.0.1` patří počítači, na kterém běží klient. Ve vzdáleném prostředí může označovat úplně jiný stroj.

Tabulka popisuje kontrolu místní sestavy pro v69. Při každém návratu ověř dostupnost znovu.

| Připojení | K čemu slouží a co potřebuje | Co se ověřilo |
|---|---|---|
| `blender` přes `stdio` | Blender 5.3 pro modely, materiály a náhledy. Klient spouští vlastní skript `server.py` přes Python s knihovnou MCP. Doplněk `codex_blender_local.py` si se skriptem vyměňuje soubory v místní složce `sessions`. | Server nabídl sedm nástrojů a odpověděl na výpis scén. Při této kontrole nebyla otevřená scéna. |
| `unreal` přes HTTP | Unreal Editor 5.9 pro mapy, materiály, herní svět a nástroje katalogu Fab. Potřebuje spuštěný editor s aktivním experimentálním doplňkem `Unreal MCP` od Epicu. | Dříve fungovalo vyhledávání ve Fab i práce s mapou. Při poslední kontrole na nastaveném portu 8000 žádný server nenaslouchal. |
| `unreal_insights` přes `stdio` | Měření výkonu z pořízeného záznamu. Klient spouští `Engine/Binaries/Win64/UnrealInsightsMCP.exe` bez argumentů. | Odpověděl výpis sad nástrojů bez otevřeného okna Insights. Analýza konkrétního záznamu se tím nepotvrdila. |
| `epic_launcher` přes `stdio` | Komunitní pomocník pro přehled místních instalací a plánování spuštění. Používá `launcher_v2.py` a knihovnu `dcc_mcp_epic` s úpravou pro novější seznam instalací. | Výpis našel UE 5.9 i bez otevřeného Launcheru. Nákupy, stahování ani aktualizace nebyly součástí ověření. |

Skripty obou pomocníků, doplněk Blenderu a jejich prostředí Pythonu nejsou v repozitáři. V uživatelském nastavení Codexu zkontroluj pouze příslušné položky `command` (spouštěný program), `args` (argumenty) nebo `url` (adresa). Každý pomocník má vlastní Python. Přepínač `-I` ho spouští izolovaně. Na jiném PC musíš mít důvěryhodné odpovídající soubory i závislosti a shodnou složku pro spojení s Blenderem. Zde doplněk používá `%LOCALAPPDATA%/CodexBlenderMCP/sessions` v místních datech uživatele. Skript `server.py` hledá `sessions` vedle sebe. Při přenosu ověř, že obě cesty vedou na stejné místo. Samotné zkopírování šablony nic nenainstaluje.

## Kontrola bez úprav

1. **Projekt.** V kořeni spusť `git status -sb` a `git log -1 --oneline`. Zkontroluj také změny v editoru, které ještě nejsou na disku. Druhý klient může pracovat ve stejné složce. Seznam nástrojů načti přes `tools/list`, tedy výpis funkcí serveru, nebo přes nabídku klienta.
2. **Unreal.** V otevřeném projektu ověř přes `Edit → Plugins` (Úpravy → Doplňky) stav `Unreal MCP`, interně `ModelContextProtocol`. Spuštění samostatné hry pomocí `-game` samo nepotvrzuje dostupnost editoru. Pokud chce uživatel připojení zprovoznit a doplněk je aktivní, lze v konzoli editoru UE 5.9 spustit `ModelContextProtocol.StartServer`. Je to změna stavu serveru. Při pouhé kontrole ji neprováděj. Ověř v protokolu skutečnou adresu, zde byla nastavena `http://127.0.0.1:8000/mcp`. Ponech přístup místní.
3. **Mapa.** Vyhledej `list_toolsets` (sady nástrojů), potom `describe_toolsets` nebo `describe_tools` (popis sad či jednotlivých funkcí), pokud je server nabízí. Při přímém výpisu vyhledej čtecí funkce rovnou. Zjisti projekt, aktivní svět, běh hry a seznam neuložených map a obsahu. Chybí-li takový nástroj, porovnej údaje v editoru a jeho označení neuložených změn. Nespouštěj automaticky vzdálený kód. Pro [nádrž](../Nadrz-v69.md) očekávej `FluidJendaLab.uproject` a `/Game/Tank69/Tank69`. [Údolí](../Udoli-3D.md) se vytváří za běhu v `/Engine/Maps/Entry`. Samotná prázdná mapa v editoru neprokazuje chybu. Fab ověř pouze výpisem dostupných nástrojů.
4. **Blender.** Pro živou scénu musí běžet Blender. V jeho 3D pohledu je v postranním panelu pod klávesou N záložka `Codex`. `Local MCP active` znamená aktivní spojení, `Paused` pozastavení. Vyžádej `blender_scenes` (seznam scén) a `blender_scene` (detail vybrané relace). Ověř název souboru, scény a známé objekty. Prázdný seznam je možný i s funkčním serverem. Výpis nemusí obsahovat celou cestu ani stav uložení. U stejnojmenných souborů nebo nejasných změn ověř cíl v okně Blenderu s uživatelem.
5. **Insights a Launcher.** Pro kontrolu stačí v Insights `list_toolsets` a u Launcheru `epic_engine_list_installed` (nainstalované verze). Správnou mapu z nich nezjistíš. Pro pozdější měření použij až odsouhlasený soubor `.utrace` s průběhem běhu. Launcher není nutný pro přímé spuštění již nainstalovaného editoru.

## Když spojení chybí

Povol jen nezbytné čtení a spuštění zkontrolovaného pomocníka. I místní server může předat obsah scény modelu. Přístup k zápisu, snímkům obrazovky, libovolnému Pythonu, účtům a stahování posuzuj zvlášť. Neukládej přístupové údaje do repozitáře. Při nejasném výsledku příkazu nejprve přečti stav. Neopakuj zápis naslepo.

Bez MCP lze číst kód, plánovat a v místní kopii po zadání spouštět [samostatné testy](../../Lab/Volume3D/README.md). Pro živou úpravu nejprve vyřeš identitu scény a oprávnění. Připojení k GitHubu, přístup k místnímu disku a přístup do editoru jsou tři samostatné věci.
