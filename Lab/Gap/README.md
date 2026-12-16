# E05 · Mezera pod ponořeným blokem

[Výsledky a omezení](../../docs/protokoly/Mezera-v35.md) · [Souhrn](../../docs/protokoly/mezera/summary.csv)

V kořeni repozitáře s Pythonem 3.10+, CMake 3.20+ a překladačem C++17 spusť

```sh
python3 Lab/Gap/series.py --audit
python3 Tools/verify.py
```

První příkaz ověří všech 1 250 vzorků a přepočítá souhrn přímo z uložených dat. Druhý zahrnuje i tři testy k této sérii. `Pressure.Split` kontroluje dva protisměrné impulsy, jejich vzájemné vyrušení, zachování výsledku při neplatném kroku a vynulování po odpojení stěny. `Gap.Fresh` spustí začátek obou běhů. `Gap.Archive` kontroluje archiv včetně integrace rychlosti po uvolnění.

## Nový výpočet a přehrávač

```sh
python3 Lab/Gap/series.py
python3 Lab/Gap/web.py
python3 Lab/Gap/check_web.py
python3 Lab/Gap/movie.py
```

První příkaz sestaví GapProbe a spustí dvě simulace souběžně. Výstupy najdeš v `build/gap/series`. Přepínač `--check` jen zkontroluje místní CSV a přepočítá souhrn. Pro HTML potřebuješ i binární řezy vytvořené během simulace. Kontrola přehrávače vyžaduje Playwright pro Python a Chromium jako `chromium`. Video vyžaduje navíc FFmpeg s libx264. Výsledné soubory najdeš v `build/gap`.

Pro jednotlivý běh po sestavení použij například `build/core/GapProbe build/gap/test.csv 48`. Místo 48 lze zadat 38. Volitelný poslední parametr je číslo koncového snímku od 1 do 624. Na Windows může být program v `build/core/Release` s příponou .exe.

## Sloupce a znaménka

- Každá řádka v `gap-48.csv` a `gap-38.csv` odpovídá kroku záznamu 1/60 s. Snímek 0 popisuje výchozí stav bez dosud změřených sil. `stage` čísluje úseky po 36 snímcích od nuly. Úseky 0 až 13 jsou řízené, od snímku 505 se blok může pohybovat svisle. `velocity_mm_s` uvádí rychlost při volném pohybu, v řízené části je vyplněna nulou.
- `gap_mm` udává mezeru nad podlahou, `bottom_N` a `top_N` kladné velikosti svislých sil zdola a shora za poslední interval. `water_N` je jejich rozdíl, kladně vzhůru. Příspěvek korekcí hustoty je označen `density`. Odečtením od celku získáme příspěvek kontaktní projekce. Tlak v Pa odpovídá svislé síle dělené celou plochou stěny, včetně účinků zaoblených kontaktů na hranách.
- `below_ml` a `above_ml` počítají středy částic pod a nad půdorysem bloku. `central_ml` sleduje čtverec 100 × 100 mm pod jeho středem. `far_ml` počítá částice mimo středový čtverec 210 × 210 mm. Dělením 45 ml/mm získáme odhad hladiny u stěn. `rms_mm_s` je kvadratický průměr rychlostí částic a `retries` počet opakování kroku.
- V `summary.csv` jsou koncové časy, mezery a rychlosti. `change_mm` měří změnu mezery za interval. Ostatní měření jsou průměry za posledních 12 snímků zastávky nebo 60 snímků volného pohybu. `error_N` je síla vody po odečtení klidového vztlaku. `bottom_error_N` a `top_error_N` porovnávají velikosti sil s hydrostatikou při každé aktuální výšce. Záporná odchylka shora zvyšuje výslednou sílu vzhůru.
