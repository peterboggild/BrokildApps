#!/bin/bash
# round 3: MID bell added; starts from round 2, waits for round 2 to finish
cd /c/Users/peter/b/_build/HatsOff/fit
OUT=/c/Users/peter/AppData/Local/Temp/claude/2c2fd645929b3523/969a20ad-1501-42cc-840a-7040d7a6d70a/tasks/bez36w4xm.output
until grep -q "BATCH DONE" "$OUT" 2>/dev/null; do sleep 20; done
D="C:/Users/peter/Dropbox/MUSIC TIDEJORD/Trommesamples/Cymbal fit"
while IFS='|' read -r key file gap preset artic; do
  [ -z "$key" ] && continue
  mkdir -p "r3-$key"; cp ../bench2/Release/hofit.exe "r3-$key/"
  grep -v '^score\|^washlo\|^mid\|^damp\|^ringat' "r2-$key/params.txt" > "r3-$key/start.txt"; printf 'washlo=600\nmid=450\nmidgain=6\ndamp=0.45\nringat=2000\n' >> "r3-$key/start.txt"
  env HOFIT_PRESET="$preset" HOFIT_ARTIC="$artic" HOFIT_START="$(cygpath -w $PWD/r3-$key/start.txt)" HOFIT_TOPVEL1=1 HOFIT_POLISH=25 HOFIT_SIGMA=0.10 \
    bash ../../runsac.sh "r3-$key/hofit.exe" "$D/$file" 2.0 "$gap" 8 "$(cygpath -w $PWD/r3-$key)" 35 21 > "r3-$key/log.txt" 2>&1
  echo "$key $(grep '^BEST' r3-$key/hofit_out.txt)"
done <<'LIST'
crash1|OKW Crash 1 (8 hits, 8 s apart).wav|8|Crash 18|0
china|OKW China (8 hits, 8 s apart).wav|8|China 18|0
china2|OKW China 2 (8 hits, 8 s apart).wav|8|China 18|0
LIST
echo BATCH DONE
