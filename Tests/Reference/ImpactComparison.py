"""Porovnání nárazu ve stejných 10ms intervalech bez posunu nebo filtru."""
import argparse
import math
from pathlib import Path

from SurfaceChecks import IMPACT, arrival, experiment, grid_density, integral, series, wall_interval


def timeline(rows, k, measured=False):
    """Impuls po 10 ms a maximum ze všech podkroků v pevném okně čidla."""
    lo, hi = IMPACT[{3: "P1", 4: "P7"}[k]]
    edges = range(round(100*lo)+1, round(100*hi)+1)
    if measured:
        bins = [integral(rows, k, (i-1)/100, i/100) for i in edges]
        peak = max(r[k] for r in rows if lo <= r[0] <= hi)
    else:
        if len(rows[0]) not in (24,27,28) or any(len(r)!=len(rows[0]) for r in rows):
            raise ValueError("Chybí hodnoty impulsu nebo maxima z podkroků")
        bins = [wall_interval(rows, k, (i-1)/100, i/100)[0] for i in edges]
        peak = wall_interval(rows, k, lo, hi)[1]
    return bins, peak


def crossings(bins, first):
    """Konce prvních intervalů s 10, 50 a 90 % podepsaného impulsu v ms."""
    total = math.fsum(bins)
    if total <= 0:
        raise ValueError("V intervalu chybí kladný impuls")
    out = []
    running = 0.
    for i, amount in enumerate(bins, 1):
        running += amount
        while len(out) < 3 and running >= total*(.1, .5, .9)[len(out)]:
            out.append(round(1000*first)+10*i)
    return out


def half_wet(rows, k):
    """První uložený okamžik se smáčením alespoň poloviny čidla."""
    return next((round(1000*r[0]) for r in rows if r[k+11] >= .5), "–")


def describe(rows, k, reference, measured=False):
    bins, peak = timeline(rows, k, measured)
    start = IMPACT[{3: "P1", 4: "P7"}[k]][0]
    times = crossings(bins, start)
    # První výrazné zatížení a čas maxima na společné časové mřížce.
    # Absolutní práh je stejný pro měření i všechny simulace.
    threshold = .1*max(reference)
    ends = [round(1000*start)+10*i for i in range(1, len(bins)+1)]
    onset = next((t for t, value in zip(ends, bins) if value >= threshold), "–")
    strongest = ends[bins.index(max(bins))]
    rms = 100*math.sqrt(math.fsum((a-b)**2 for a, b in zip(bins, reference, strict=True))/len(bins))
    return (f"{math.fsum(bins):.2f} | {peak:.0f} | {100*max(bins):.0f} | "
            f"{onset} / {strongest} | {times[0]} / {times[1]} / {times[2]} | {rms:.1f}").replace(".", ",")


def check_initial(name, before, after, previous, current):
    """Jiná délka poslední buňky nádrže mění objem při stejné hladině."""
    for row in (before,after):
        if (len(row)>=27 and row[24:27]!=[-1.,0.,0.]) or (len(row)==28 and row[27]!=0):
            raise ValueError(f'Při startu má být prostor nad čidlem prázdný v {name}')
    # Prvních 24 polí je společných i se staršími záznamy bez řezu.
    before,after=before[:24],after[:24]
    grids=[grid_density(base/name) for base in (previous,current)]
    if grids[0]==grids[1]:
        if before!=after:
            raise ValueError(f"Neshodný počáteční stav v {name}")
        return
    if before[:5]+before[6:]!=after[:5]+after[6:]:
        raise ValueError(f"Změna mimo počáteční objem v {name}")
    for (x,y,z),row in zip(grids,(before,after)):
        volume=.55*(math.floor(3.22*x+.5)/x-2)
        if row[2]!=.55 or not math.isclose(row[5],volume,rel_tol=1.e-12):
            raise ValueError(f"Počáteční objem neodpovídá síti v {name}")
    print(f"{name} · buňky na metr X/Y/Z {grids[0]} → {grids[1]}, "
          f"objem {before[5]:.7f} → {after[5]:.7f} m³\n")


def compare(archive, previous, current, files):
    raw = experiment(archive)
    pairs = []
    for name in files:
        if Path(name).name != name or not name.startswith("marin-"):
            raise ValueError(f"Očekávám název souboru marin-*.csv, dostal jsem {name}")
        before, after = (series(base/name, 2) for base in (previous, current))
        check_initial(name, before[0], after[0], previous, current)
        pairs.append((name, before, after))

    for k, key in [(3, "P1"), (4, "P7")]:
        ref = timeline(raw, k, True)[0]
        print(f"## {key}\n")
        print(f"Práh zatížení je {10*max(ref):.2f} Pa.\n".replace(".", ",", 1))
        print("| Případ | Impuls (Pa·s) | Špička (Pa) | Max. 10 ms (Pa) | Práh / maximum (ms) | 10 / 50 / 90 % (ms) | RMS (Pa) |")
        print("|---|---:|---:|---:|---:|---:|---:|")
        print(f"| Měření | {describe(raw, k, ref, True)} |")
        for name, old, new in pairs:
            print(f"| {name} před | {describe(old, k, ref)} |")
            print(f"| {name} po | {describe(new, k, ref)} |")
        print()
    print("## První vzestup hladiny H2 nad 1 cm\n")
    print("| Případ | Před (ms) | Po (ms) | Měření (ms) |")
    print("|---|---:|---:|---:|")
    for name, old, new in pairs:
        print(f"| {name} | {1000*arrival(old,1):.0f} | {1000*arrival(new,1):.0f} | {1000*arrival(raw,1):.0f} |")

    print("\n## První smáčení poloviny plochy sondy ve výpočtu\n")
    print("| Případ | P1 před / po (ms) | P7 před / po (ms) |")
    print("|---|---:|---:|")
    for name, old, new in pairs:
        print(f"| {name} | {half_wet(old,3)} / {half_wet(new,3)} | {half_wet(old,4)} / {half_wet(new,4)} |")

    print("\n## P7 před 1,20 s a po něm\n")
    print("| Případ | 0,90–1,20 s (Pa·s) | 1,20–1,40 s (Pa·s) |")
    print("|---|---:|---:|")
    def split(title, rows, measured=False):
        bins=timeline(rows,4,measured)[0]
        cut=round(100*(1.20-IMPACT['P7'][0]))
        values=f"{math.fsum(bins[:cut]):.2f} | {math.fsum(bins[cut:]):.2f}"
        print(f"| {title} | {values.replace('.', ',')} |")
    split("Měření",raw,True)
    for name,old,new in pairs:
        split(name+" před",old)
        split(name+" po",new)


    deposited=[(name,new) for name,_,new in pairs if len(new[0])==28]
    if deposited:
        print("\n## P7 po změně · rozklad impulsu 0,90–1,40 s\n")
        print("Všechny hodnoty jsou v Pa·s. Poslední sloupec ukazuje samostatný odečet "
              "tlaku bez vážení smáčením. Do součtu se nepřičítá.\n")
        print("| Případ | Kontakt | Film | Vzduch | Kapky | Celkem | Bez vážení |")
        print("|---|---:|---:|---:|---:|---:|---:|")
        lo,hi=IMPACT["P7"]
        for name,sim in deposited:
            if any(row[27]<0 for row in sim):
                raise ValueError(f"Záporný impuls kapek v {name}")
            total,raw_wall,gas,film,drops=(math.fsum(r[k] for r in sim if lo<r[0]<=hi)
                                          for k in (9,17,19,21,27))
            contact=total-gas-film-drops
            values=(f"{contact:.3f} | {film:.3f} | {gas:.3f} | {drops:.6f} | "
                    f"{total:.3f} | {raw_wall:.3f}")
            print(f"| {name} | {values.replace('.', ',')} |")

if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("archive", type=Path, help="Archiv měření SPHERIC 2")
    cli.add_argument("previous", type=Path, help="Složka starších výpočtů")
    cli.add_argument("current", type=Path, help="Složka nových výpočtů")
    cli.add_argument("files", nargs="+", help="Shodné názvy souborů v obou složkách")
    args = cli.parse_args()
    compare(args.archive, args.previous, args.current, args.files)
