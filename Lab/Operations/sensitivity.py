"""Measure physical sensitivity separately from errors introduced by restore."""
import csv
from pathlib import Path
import sys
from compare import validate, require


def main(root):
    fields = ['gauge_m','wall_m','speed_m_s','z_m','hull_m','v_m_s','u_m_s','volume_m3']
    reference,_ = validate(root)
    with (root/'sensitivity.csv').open('w',newline='',encoding='utf-8') as stream:
        writer=csv.writer(stream)
        writer.writerow(['variant','samples','first_s','second_s',*fields])
        for variant,rate in [('half',1200),('fine',600)]:
            run,events=validate(root/variant,rate)
            pairs=[(reference[i*10],run[i*(rate//60)]) for i in range(3601)]
            maximum=[max(abs(float(x[k])-float(y[k])) for x,y in pairs) for k in fields]
            hits=[float(e['time_s']) for e in events if int(e['run'])==0]
            require(len(hits)==2 and maximum[-1]<1.e-11,'balance or event count')
            writer.writerow([variant,len(pairs),*hits,*maximum])


if __name__=='__main__':
    main(Path(sys.argv[1]))
