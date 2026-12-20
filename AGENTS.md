# FluidJenda · společná pravidla práce

Komunikuj s uživatelem česky. Česky piš i dokumentaci, návody, hlášení a všechny uživatelské výstupy. Vlastní rozhraní pluginu musí být české i v anglickém editoru. Zachovej ustálené odborné názvy, fyzikální symboly a jednotky. Přesné názvy souborů, příkazy, klíče, API a položky cizích rozhraní neměň. Při prvním použití stručně vysvětli jejich význam česky. Například ν označuje kinematickou viskozitu v m²/s. [Podmínky přijetí českého pluginu](docs/Cestina-pluginu.md) platí i pro budoucí funkce.

## Nejdřív zjisti stav

1. Otevři kořen s `FluidJendaLab.uproject`. Zkontroluj `git status -sb` (větev a změny), `git log -1 --oneline` (poslední místní uložení), `git diff` a `git diff --cached` (rozpracované a připravené změny). Nezahazuj práci jiných lidí. Při souběhu klientů se domluv, kdo zapisuje.
2. Urči, zda pracuješ s webovým repozitářem, místní kopií nebo skutečně připojeným editorem. Podle [kontroly připojení](docs/asistenti/Pripojeni.md) ověř projekt, mapu či soubor a neuložené změny. Bez jistoty o cíli zůstaň u čtení. Nepřepínej mapu, neukládej přes neznámou práci a nezavírej ani neovládej běžící pokus bez domluvy.
3. Proveď jen zadanou změnu. Před odevzdáním zkontroluj rozdíl a odpovídající testy. Popiš výsledek, omezení a co nebylo ověřeno. Odeslání na GitHub vyžaduje pokyn uživatele. Nepřidávej osobní cesty, hesla, místní konfiguraci, záznamy relací ani sestavené soubory.

## Kde navázat

- [Rozpracovaná fyzika v68](docs/Plan-3D.md#navazat-v68) · Před změnou porovnej [výchozí výsledky](docs/protokoly/Koruna-v68.md) a [posuny sítě](docs/protokoly/v68-koruna/posun.csv). Pokusná volba `--rim` splnila impuls P7 v okně nárazu, D05 zůstává otevřené. Zachovej obě časová okna a původní meze.

- [Nádrž v69](docs/Nadrz-v69.md) počítá prostorovou vodu na CPU. Umí obnovit jeden stav. [Údolí](docs/Udoli-3D.md) se vytváří při hře na mapě `Entry`. Zachovej obě ukázky.
- [Plán po v69](docs/Plan-3D.md#dva-rezimy) počítá s herním a filmovým režimem jednoho jádra před větším rozšířením Údolí ve v70. [Porovnání nádrže](docs/protokoly/Film-nadrze.md) pokrývá první sekundu hry na síti 7,5 cm a filmu na síti 3,75 cm. [Kontrola vlny na síti 2,5 cm a rozbor zpomalení](docs/protokoly/Vlna-nadrze.md) používají zvýšený limit průchodů jen v pokusu. Rozpočet a odezva hry i testy D07 a D10 zůstávají otevřené.
- `Plugins/FluidJenda/Source` obsahuje jádro a propojení s Unrealem. `Source/FluidJendaLab` a `Content` patří ukázkovému projektu. Přenosné testy jsou v `Tests`. Nezaměňuj metry jádra za centimetry editoru.
- [První spuštění](START.md) · [Testy jádra](Lab/Volume3D/README.md) · [ChatGPT a Codex](docs/asistenti/ChatGPT-Codex.md) · [Claude Code](docs/asistenti/Claude-Code.md) · [Google Antigravity](docs/asistenti/Google-Antigravity.md)
