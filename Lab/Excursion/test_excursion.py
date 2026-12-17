"""Fresh short trajectories and analytical tests of window and control selection."""
from pathlib import Path
import subprocess
import sys
import tempfile

from series import back, end, fields, gravity, jobs, offsets, tables, verify, near


def trial(gap,probe,folder):
    state = folder/'start.csv.state'
    output = folder/'output.csv'
    subprocess.run([gap,folder/'start','48','lattice','prepared','30','50'],check=True)
    first = set()
    for u in offsets:
        subprocess.run([probe,state,output,str(u),'lattice'],check=True)
        rows = list(gravity.read(output,fields))
        verify(rows,u,quick=True)
        first.add(rows[0]['water_N'])
        for key in ('frame','gap_mm','offset_mm','water_N','total_ml'):
            broken = [row.copy() for row in rows]
            broken[-1][key]+=1
            try:
                verify(broken,u,quick=True)
            except ValueError:
                continue
            raise AssertionError('Accepted changed '+key)
    assert len(first)==7
    for args,code in ((['0'],3),(['100','lattice'],2),(['0','extra'],2),([],2)):
        assert subprocess.run([probe,state,output,*args]).returncode==code
    lines = state.read_text().splitlines()
    lines[-1] = '0 0 0 0'
    state.write_text('\n'.join(lines)+'\n')
    assert subprocess.run([probe,state,output,'500','lattice']).returncode==5


def windows_test():
    data = {}
    for d,r,u in jobs:
        base = r+(d=='down')
        data[d,r,u] = []
        for i in range(1,end+1):
            # The frame ending exactly at return must never enter a window.
            force = base+u/1000*(i-back if i>back else -999)
            data[d,r,u].append(dict(water_N=force,bottom_N=force+700,top_N=700,
                                    bottom_density_N=3,top_density_N=2,below_ml=1000,rms_mm_s=0))
    cases,pairs,summary = [rows for _,_,rows in tables(data)]
    assert (len(cases),len(pairs),len(summary))==(84,36,9)
    for d,r,u,ms,force,control,delta,*_ in cases:
        near(control,r*10+(d=='down'))
        near(delta,u*(ms*.06-2.5))
    for _,_,_,_,x,y,net,bottom,top,density,contact in pairs:
        near(net,x-y)
        near(net,bottom-top)
        near(net,density+contact)
        near(density,0)
    for a,ms,positive,negative,absolute,maximum,spread,low,high in summary:
        expected = a*(ms*.06-2.5)
        for value in (positive,-negative,absolute,maximum,spread/2,low/2,high/2):
            near(value,expected)


if __name__=='__main__':
    windows_test()
    with tempfile.TemporaryDirectory() as tmp:
        trial(*sys.argv[1:],Path(tmp))
