#!/bin/bash
# every round's result scored again with ONE set of weights (no search: 0 generations), so rounds compare:
# ring 3, balance 1.5, tone counted both ways. Usage: rescore.sh [key ...]; prints one line per fit, writes rescore.txt
cd /c/Users/peter/b/_build/HatsOff/fit
D="C:/Users/peter/Dropbox/MUSIC TIDEJORD/Trommesamples/Cymbal fit"
mkdir -p rescore; cp hofit-wash.exe rescore/hofit.exe   # the newest fitter: an older one ignores knobs it does not know
while IFS='|' read -r key file gap preset artic; do
  [ -z "$key" ] && continue
  [ $# -gt 0 ] && [[ " $* " != *" $key "* ]] && continue
  for r in 1 2 3 4 5 6 7 8; do
    p="r$r-$key/params.txt"; [ -f "$p" ] || continue
    o="rescore/r$r-$key"; mkdir -p "$o"
    env HOFIT_PRESET="$preset" HOFIT_ARTIC="$artic" HOFIT_START="$(cygpath -w $PWD/$p)" HOFIT_W_RING=3 HOFIT_W_BAL=1.5 HOFIT_TONAL2=1 HOFIT_W_TONALLOW=0 \
      HOFIT_DIMS="ringat:0:12000:0,sustain:-1:1:0,attack:-1:1:0" bash ../../runsac.sh rescore/hofit.exe "$D/$file" 2.0 "$gap" 8 "$(cygpath -w $PWD/$o)" 0 1 > "$o/log.txt" 2>&1
    echo "$key r$r $(grep '^BEST' "$o/log.txt" | sed 's/BEST //; s/  level offset.*//')"
  done
done <<'LIST' | tee rescore.txt
crash1|OKW Crash 1 (8 hits, 8 s apart).wav|8|Crash 18|0
crash2|OKW Crash 2 (8 hits, 8 s apart).wav|8|Crash 18|0
crash3|OKW Crash 3 (8 hits, 8 s apart).wav|8|Crash 18|0
splash|OKW Splash (8 hits, 6 s apart).wav|6|Splash 10|0
ridebow|OKW Ride bow (8 hits, 10 s apart).wav|10|Jazz Ride 20|0
ridebell|OKW Ride bell (8 hits, 10 s apart).wav|10|Ride Bell|4
china|OKW China (8 hits, 8 s apart).wav|8|China 18|0
hatclosed|OKW Hat closed (8 hits, 2.5 s apart).wav|2.5|Studio Hi-Hat 14|0
hathalf|OKW Hat half-open (8 hits, 3 s apart).wav|3|Studio Hi-Hat 14|0
hatopen|OKW Hat open (8 hits, 3 s apart).wav|3|Studio Hi-Hat 14|0
hatpedal|OKW Hat pedal (8 hits, 2.5 s apart).wav|2.5|Studio Hi-Hat 14|2
LIST
