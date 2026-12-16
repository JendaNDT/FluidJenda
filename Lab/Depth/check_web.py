"""Check both depths, including displacement relative to the release point."""
from series import audit, build, runs
from web import extra
from Lab.Hold.player.check import check

check(build/'Hloubka.html', audit(runs), extra)
