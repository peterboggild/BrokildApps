#!/bin/bash
# round 1 for every sound: name | file | spacing | start preset | articulation | start params (optional)
cd /c/Users/peter/b/_build/HatsOff/fit
D="C:/Users/peter/Dropbox/MUSIC TIDEJORD/Trommesamples/Cymbal fit"
while IFS='|' read -r key file gap preset artic start; do
  [ -z "$key" ] && continue
  mkdir -p "r1-$key"; cp ../bench/Release/hofit.exe "r1-$key/"
  extra=""; [ -n "$start" ] && extra="$start"
  st=""; [ -n "$extra" ] && st="HOFIT_START=$(cygpath -w $PWD/$extra)"
  env HOFIT_PRESET="$preset" HOFIT_ARTIC="$artic" $st HOFIT_TOPVEL1=1 HOFIT_POLISH=25 HOFIT_SIGMA=0.15 \
    bash ../../runsac.sh "r1-$key/hofit.exe" "$D/$file" 2.0 "$gap" 8 "$(cygpath -w $PWD/r1-$key)" 35 21 > "r1-$key/log.txt" 2>&1
  echo "$key $(grep '^BEST' r1-$key/hofit_out.txt)"
done <<'LIST'
crash2|OKW Crash 2 (8 hits, 8 s apart).wav|8|Crash 18|0|c1c/params.txt
crash3|OKW Crash 3 (8 hits, 8 s apart).wav|8|Crash 18|0|c1c/params.txt
china|OKW China (8 hits, 8 s apart).wav|8|China 18|0|
china2|OKW China 2 (8 hits, 8 s apart).wav|8|China 18|0|
splash|OKW Splash (8 hits, 6 s apart).wav|6|Splash 10|0|
ridebow|OKW Ride bow (8 hits, 10 s apart).wav|10|Jazz Ride 20|0|
ridebell|OKW Ride bell (8 hits, 10 s apart).wav|10|Ride Bell|4|
hatclosed|OKW Hat closed (8 hits, 2.5 s apart).wav|2.5|Studio Hi-Hat 14|0|
hatpedal|OKW Hat pedal (8 hits, 2.5 s apart).wav|2.5|Studio Hi-Hat 14|2|
hatopen|OKW Hat open (8 hits, 3 s apart).wav|3|Studio Hi-Hat 14|0|
hathalf|OKW Hat half-open (8 hits, 3 s apart).wav|3|Studio Hi-Hat 14|0|
LIST
echo BATCH DONE
