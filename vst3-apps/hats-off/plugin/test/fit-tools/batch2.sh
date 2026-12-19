#!/bin/bash
# round 2: RING AT, WASH FROM, DECAY to 20 s, the worst-band, grain and 300-1000 Hz tone checks
cd /c/Users/peter/b/_build/HatsOff/fit
D="C:/Users/peter/Dropbox/MUSIC TIDEJORD/Trommesamples/Cymbal fit"
while IFS='|' read -r key file gap preset artic; do
  [ -z "$key" ] && continue
  cp ../bench2/Release/hofit.exe "r2-$key/"
  env HOFIT_PRESET="$preset" HOFIT_ARTIC="$artic" HOFIT_START="$(cygpath -w $PWD/r2-$key/start.txt)" HOFIT_TOPVEL1=1 HOFIT_POLISH=25 HOFIT_SIGMA=0.12 \
    bash ../../runsac.sh "r2-$key/hofit.exe" "$D/$file" 2.0 "$gap" 8 "$(cygpath -w $PWD/r2-$key)" 35 21 > "r2-$key/log.txt" 2>&1
  echo "$key $(grep '^BEST' r2-$key/hofit_out.txt)"
done <<'LIST'
crash1|OKW Crash 1 (8 hits, 8 s apart).wav|8|Crash 18|0
china|OKW China (8 hits, 8 s apart).wav|8|China 18|0
china2|OKW China 2 (8 hits, 8 s apart).wav|8|China 18|0
LIST
echo BATCH DONE
