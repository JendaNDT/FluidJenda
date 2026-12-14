#!/usr/bin/env python3
"""FluidJenda, návrh 1.0, revize efdc7a4. Nezávislé srovnání v 1D.

Python 3 + NumPy. Příkaz „python3 porovnani.py“ vypíše souhrn ve formátu CSV.
Volba „--prubeh“ vypíše časové řady v bodě x = 4 m. Desetinná tečka, SI
s výjimkou sloupců označených mm nebo ms. Bez souborových a síťových vstupů.

Pokus podle kapitol 35, 37 a 38 dokumentu docs/FluidJenda.md z projektu
https://github.com/JendaNDT/FluidJenda/tree/efdc7a4ea93e28cfb8b1513e04c8434efc2ef258
Vodorovné dno, jednotková šířka, výchozí hloubka vlevo 1 m, vpravo sucho.
Varianta B je experiment výhradně pro tento kanál. Nepoužívat bez úprav
na proměnném dně ani jako rozhodovací pomůcku při skutečné povodni.
"""
import argparse
import csv
import sys
import numpy as np

G, END, GAUGE, CFL = 9.81, 2.0, 4.0, 0.45
C = np.sqrt(G)  # c = sqrt(g*h0), h0 = 1 m
GRIDS = (160, 320, 640, 1280)
THRESHOLDS = (0.02, 0.10, 0.20)


def ritter(x, t):
    """Analytická hloubka, x měřeno od původní přepážky."""
    if t == 0:
        return np.where(np.asarray(x) < 0, 1.0, 0.0)
    return np.clip((2*C - np.asarray(x)/t)/(3*C), 0.0, 1.0)**2


def arrival(depth):
    """Čas dosažení prahu v bodě GAUGE > 0, pro 0 < depth < 4/9 m."""
    if not 0 < depth < 4/9:
        raise ValueError("Práh mimo obor řešení.")
    return GAUGE / (C*(2 - 3*np.sqrt(depth)))


def check(h, q):
    if not (np.isfinite(h).all() and np.isfinite(q).all() and h.min() >= 0):
        raise ArithmeticError("Záporná hloubka nebo neplatný stav.")


def velocity(h, q):
    return np.divide(q, h, out=np.zeros_like(q), where=h > 1e-10)


def base(h, q, dx, remaining):
    """Varianta A. Stejné pořadí operací jako v kapitole 38."""
    u = velocity(h, q)
    a = np.abs(u) + np.sqrt(G*h)
    dt = min(remaining, CFL*dx/a.max())
    s = np.maximum(a[1:], a[:-1])

    def flux(f, w):
        return (f[1:]+f[:-1]-s*np.diff(w))/2

    fh = np.r_[0., flux(q, h), 0.]
    p = G*h*h/2
    fq = np.r_[p[0], flux(q*u+p, q), p[-1]]
    return h - dt/dx*np.diff(fh), q - dt/dx*np.diff(fq), dt, 1


def half_slope(w):
    """Polovina omezeného přírůstku minmod od středu buňky k hraně."""
    d = np.diff(w)
    left, right = d[:-1], d[1:]
    same = np.sign(left) == np.sign(right)
    delta = np.where(same, np.sign(left)*np.minimum(abs(left), abs(right)), 0.)
    return np.r_[0., 0.5*delta, 0.]


def muscl_flux(h, q):
    """Rekonstrukce h a u s minmodem, na každé hraně jeden Rusanovův tok."""
    u = velocity(h, q)
    dh, du = half_slope(h), half_slope(u)
    hl, hr = (h+dh)[:-1], (h-dh)[1:]
    ul, ur = (u+du)[:-1], (u-du)[1:]
    ql, qr = hl*ul, hr*ur
    check(hl, ql)
    check(hr, qr)
    a = np.maximum(abs(ul)+np.sqrt(G*hl), abs(ur)+np.sqrt(G*hr))
    max_speed = max(a.max(), (abs(u)+np.sqrt(G*h)).max())
    fh = np.r_[0., (ql+qr-a*(hr-hl))/2, 0.]
    fl, fr = ql*ul+G*hl*hl/2, qr*ur+G*hr*hr/2
    fq = np.r_[G*h[0]**2/2, (fl+fr-a*(qr-ql))/2, G*h[-1]**2/2]
    return np.diff(fh), np.diff(fq), max_speed


def candidate(h, q, dx, remaining):
    """Varianta B. Dvoustupňová metoda SSPRK2 s kontrolou CFL v obou stupních."""
    f, r, a = muscl_flux(h, q)
    # Dvouprocentní rezerva omezuje počet opakování druhého stupně.
    dt = min(remaining, 0.98*CFL*dx/a)
    for attempt in range(1, 13):
        v, w = h-dt/dx*f, q-dt/dx*r
        check(v, w)
        f2, r2, a2 = muscl_flux(v, w)
        if dt*a2/dx <= CFL*(1+1e-12):
            v2, w2 = v-dt/dx*f2, w-dt/dx*r2
            check(v2, w2)
            return (h+v2)/2, (q+w2)/2, dt, 1+attempt
        # Malá rezerva omezuje počet opakování. První tok je neměnný.
        dt = 0.99*CFL*dx/a2
    raise ArithmeticError("Nepodařilo se dodržet CFL ve druhém stupni.")


def run(n, method, end=END):
    dx = 80/n
    x = (np.arange(n)+0.5)*dx - 40
    h = np.where(x < 0, 1., 0.)
    q = np.zeros(n)
    t, calls, worst_balance = 0., 0, 0.
    gauge = [(0., 0., 0.)]
    step = {"A": base, "B": candidate}[method]
    while t < end:
        h, q, dt, evaluations = step(h, q, dx, end-t)
        check(h, q)
        if not (dt > 0 and t+dt > t):
            raise ArithmeticError("Neplatný časový krok.")
        t += dt
        calls += evaluations
        worst_balance = max(worst_balance, abs(dx*h.sum()-40))
        # Měrka zůstává na stejném místě ve všech sítích. Zde není žádná zeď.
        gauge.append((t, np.interp(GAUGE, x, h), np.interp(GAUGE, x, q)))
    return x, h, np.array(gauge), calls, worst_balance


def crossing(gauge, depth):
    """První rostoucí průchod s lineární interpolací mezi časovými kroky."""
    t, h, _ = gauge.T
    hits = np.flatnonzero((h[:-1] < depth) & (h[1:] >= depth))
    if not len(hits):
        raise ArithmeticError("Do konce pokusu práh nenastal.")
    i = hits[0]
    return t[i] + (depth-h[i])*(t[i+1]-t[i])/(h[i+1]-h[i])


def summary(n, method):
    x, h, gauge, calls, balance = run(n, method)
    err = abs(h-ritter(x, END))
    depth, flow = gauge[-1, 1:]
    row = dict(varianta=method, bunky=n, dx_m=80/n, kroky=len(gauge)-1,
               vyhodnoceni_toku=calls, mae_mm=1000*err.mean(), max_mm=1000*err.max(),
               odchylka_objemu_konec_m3=abs((80/n)*h.sum()-40),
               max_odchylka_objemu_m3=balance,
               h_4m_2s_mm=1000*depth, u_4m_2s_m_per_s=flow/depth,
               h_4m_1_8s_mm=1000*np.interp(1.8, gauge[:, 0], gauge[:, 1]))
    for d in THRESHOLDS:
        mm = int(round(1000*d))
        t = crossing(gauge, d)
        row[f"t_{mm}mm_s"] = t
        row[f"ritter_{mm}mm_s"] = arrival(d)
        row[f"chyba_{mm}mm_ms"] = 1000*(t-arrival(d))
    return row


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--prubeh", action="store_true", help="Časy kroků a údaje měrky.")
    args = parser.parse_args()
    out = csv.writer(sys.stdout, lineterminator="\n")
    if args.prubeh:
        out.writerow(["varianta", "bunky", "t_s", "h_m", "q_m2_s", "ritter_m"])
        for n in GRIDS:
            for m in "AB":
                for t, h, q in run(n, m)[2]:
                    out.writerow([m, n, t, h, q, ritter(GAUGE, t)])
    else:
        rows = [summary(n, m) for n in GRIDS for m in "AB"]
        out.writerow(rows[0].keys())
        out.writerows(r.values() for r in rows)


if __name__ == "__main__":
    main()
