"""Check both separation settings and all recorded central sections."""
from series import audit, build, minima, peaks, runs
from Lab.Hold.player.check import check

check(build/'OdPocatku.html', audit(runs), minima+peaks)
