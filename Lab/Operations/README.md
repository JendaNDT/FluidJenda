# Obnova a měření v60

[Protokol s výsledky](../../docs/protokoly/Provoz-v60.md) · [Stažení hotových záznamů](https://github.com/JendaNDT/FluidJenda/releases/download/v60/Provoz-data.zip) · [Offline report](https://github.com/JendaNDT/FluidJenda/releases/download/v60/Provoz.html)

## Opakování bez Unreal Enginu

Pro sestavení použij celý repozitář ve verzi v60, CMake 3.20+, C++17 a Python 3.12. Archiv měření obsahuje záznamy a nástroje k jejich kontrole. Následující příkazy se spouštějí v kořeni repozitáře.

```sh
python Tools/verify.py --inventory --profile-smoke
```

Ověření kontroluje seznam testů, spustí CTest a krátce vyzkouší měření. Test Region.Replay vytvoří ve složce `build/preflight/operations` šest uložených oblastí a tři tabulky CSV. Tuto složku použij pro celý profil. Na Linuxu jsou programy v `build/preflight`, při použití generátoru Visual Studio ve složce `build/preflight/Release` s příponou `.exe`.

```sh
build/preflight/RegionReplay --check build/preflight/operations
build/preflight/CpuBaseline --operations build/preflight/operations --paced
build/preflight/RegionLifecycle > build/preflight/operations/lifecycle.csv
python Lab/Operations/view.py build/preflight/operations
```

Na Windows například v příkazovém řádku cmd.exe po sestavení ve Visual Studiu přes CMake použij tyto cesty.

```bat
build\preflight\Release\RegionReplay.exe --check build\preflight\operations
build\preflight\Release\CpuBaseline.exe --operations build\preflight\operations --paced
build\preflight\Release\RegionLifecycle.exe > build\preflight\operations\lifecycle.csv
python Lab\Operations\view.py build\preflight\operations
```

- `RegionReplay ADRESÁŘ` vytvoří nové záznamy a přepíše stejnojmenné soubory. Varianta `--check ADRESÁŘ` je pouze čte. Takto lze ověřit i rozbalenou složku `data` z vydání. Při čtení šesti stavů vznikne pro každý pár vlastní nezávislá referenční simulace.
- `CpuBaseline --operations ADRESÁŘ --paced` trvá asi 18 minut. Bez přepínače běží bez čekání, `--quick` slouží ke kontrole nástroje. Před každým během je 120 zahřívacích snímků na jiné instanci. Pro srovnání výkonu drž stejnou sestavu i režim a ukonči ostatní zátěž.
- `RegionLifecycle` běží 1 800 sekund. Volitelný argument je počet sekund. Po každém cyklu ověří počet živých alokací.
- `compare.py A B` ověří přesnost obnovy uvnitř obou adresářů a porovná záznamy napříč platformami. `view.py ADRESÁŘ` ověří rozsah měření a sestaví soubor Provoz.html. Otevři ho v aktuálním Edge nebo Chromu. Přepínač `--partial` je pouze pro vývoj náhledu.
- Pro kontrolu reportu je navíc potřeba Python Playwright a Chromium. Příkaz `python Lab/Operations/check.py ADRESÁŘ CESTA_K_CHROMIU` vyzkouší ovládání bez sítě a zapíše dva snímky.

## Jak číst data

`replay.csv` má běh 0 bez přerušení a běhy 1–3 po obnově. Číslo kroku dělené 600 udává absolutní sekundy. Sloupec `gauge_m` je výška vůči původní hladině 7,12 m, `wall_m` je výchylka vůči okamžité střední hladině. Objem zahrnuje i dosud nedoručené dávky. Energie `waves_J` patří první nádrži, `tank_J` druhé. `events.csv` obsahuje jen nově potvrzené dopady. `resume.csv` zachycuje maxima rozdílů a porovnání konečných binárních stavů.

Každý řádek `frames.csv` odpovídá jednomu snímku. Dvojice režim a číslo běhu odkazuje na statistiky v `profile.csv`. Pole `query_ms` a `sleep_ms` mají v souhrnu jména `queries_ms` a `wait_ms`. Pro statistiku ukládání vstupují pouze snímky s kladnou velikostí uložené nádrže. `lifecycle.csv` zachycuje kontrolu po minutách. `comparison.json` v archivu pochází z porovnání v GitHub Actions.

## Citlivost na krok a rozlišení

Následující příkazy vytvoří dvě nezávislé sady dat. První půlí časový krok. Druhá zdvojnásobí rozlišení mřížky i počet módů v obou směrech při původním kroku. Průměr ani objem přenášené dávky se nemění. `--check` je určen pro základní nastavení. Každý z následujících běhů kontroluje vlastní uložené stavy přímo.

```sh
build/preflight/RegionReplay build/preflight/operations/half --half
build/preflight/RegionReplay build/preflight/operations/fine --fine
python Lab/Operations/sensitivity.py build/preflight/operations
```

Soubor `sensitivity.csv` porovnává plynulé běhy ve stejných 3 601 okamžicích od 0 do 60 s. Rozdíly obnovy v rámci daného rozlišení jsou v jeho vlastní tabulce `resume.csv`.
