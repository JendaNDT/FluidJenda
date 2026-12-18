"""Audit both runs independently, then compare the same measured seconds."""
from pathlib import Path
import sys
from view import rows, require, load


def audit(folder):
    meta=rows(folder/'runs.csv')
    require([(r['run'],r['factor'],r['hz']) for r in meta]==
            [('0','1','1200'),('1','2','1200'),('2','1','2400')],'experiment list')
    return [load(folder,m) for m in meta]


if __name__=='__main__':
    for a,b in zip(audit(Path(sys.argv[1])),audit(Path(sys.argv[2]))):
        for k,tol in [('landed_ml',1.001),('flying_ml',1.001),('foam_cm2',.5)]:
            error=max(abs(x[k]-y[k]) for x,y in zip(a['frames'],b['frames']))
            print(a['meta']['run'],k,error)
            require(error<=tol,'platform delta')
