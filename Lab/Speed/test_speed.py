"""Independent pressure conversion, time-window alignment and CLI checks."""
from pathlib import Path
import subprocess
import sys
import tempfile

from series import durations, jobs, near, tables


def synthetic():
    data = {}
    for d,r,u,t in jobs:
        back = {150:18,300:36,600:72}[t]
        data[d,r,u,t] = []
        for i in range(1,back+301):
            delta = u/2500*(i-back if i>back else -999)
            data[d,r,u,t].append(dict(water_N=r+delta,bottom_N=100+delta,top_N=100-r,rms_mm_s=0))
    cases,pairs,summary = [rows for _,_,rows in tables(data)]
    assert (len(cases),len(pairs),len(summary))==(108,36,9)
    for d,r,t,u,ms,force,change,p,dp,top,speed in cases:
        expected = u/2.5*(ms*.06-2.5)
        near(change,expected)
        near(force,r*10+expected)
        near(dp*.0225,expected)
    for t,peak,ms,gap,low,high,pressure,delta,error in summary:
        near(peak,{150:25,300:12.5,600:6.25}[t])
        near(gap,2*(ms*.06-2.5))
        near(pressure*.0225,gap)
        near(delta,gap/2)


def options(gap,probe,folder):
    state = folder/'start.csv.state'
    output = folder/'out.csv'
    subprocess.run([gap,folder/'start','48','lattice','prepared','30','50'],check=True)
    for ms in durations:
        # Valid timings proceed to input validation and reject the short state.
        assert subprocess.run([probe,state,output,'2500',str(ms)]).returncode==3
    for ms in ('0','-150','200','300ms','600.0'):
        assert subprocess.run([probe,state,output,'2500',ms]).returncode==2


if __name__=='__main__':
    synthetic()
    with tempfile.TemporaryDirectory() as tmp:
        options(*sys.argv[1:],Path(tmp))
