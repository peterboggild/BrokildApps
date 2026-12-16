# Abyssal Garden VR

En drømmeagtig undervandsverden, man kan svømme rundt i: kelpskove, lysstråler fra overfladen, en sunket skude,
en hvalhale af sten, mantaer og fiskestimer. Alt er lavet af kode (ingen billeder, modeller eller lydfiler).

**Det er ikke vores værk.** Verden er Maksymilian Denduras [Abyssal Garden](https://github.com/Noniv/abyssal-garden)
(MIT-licens, se `LICENSE`), hentet 16. december 2026 (commit `a596354`). Her er den kun gjort klar til VR.

## Hvad er ændret

Kun det, VR kræver. Al ny kode er i `source/src/xr.js`, og de få rettelser i den originale kode er mærket i kommentarerne:

- **WebGPU i WebXR** (`XRGPUBinding`): scenen tegnes direkte i brillernes billede, ét øje ad gangen.
- **Et kamera pr. øje**: brillernes skæve synsfelt foldes ind i scenens kamera, så lysstrålerne og overfladen bliver
  regnet rigtigt i hvert øje.
- **Brillernes farveformat**: hvis brillerne vil have sRGB, afkodes billedet én gang til.
- **En svagere vignet** i VR, fordi hvert øje ellers får sin egen mørke kant.
- **Laveste kvalitet som standard** i en headset-browser (Quest, Pico, Wolvic).
- **Styring i VR**: venstre pind svømmer, hvor du kigger. Højre pind drejer i trin på 30° (venstre og højre) og går
  op og ned (frem og tilbage). Hold en aftrækker inde for at svømme hurtigere. Klipperne stopper dig som på skærmen.

## En prøvesten

Den første version er lige så meget en prøve som en port. Siden fortæller to ting:

- om brillernes browser overhovedet kan tegne WebGPU i VR. Den kræver `XRGPUBinding`, som Quest-browseren fik
  i version 156, og som stadig kan være eksperimentel.
- hvor hurtigt scenen kører. Når du tager brillerne af, står tallene under knappen: gennemsnitlige billeder i
  sekundet, de langsomste billeder, opløsningen pr. øje og indstillingerne.

Opløsning (andel af brillernes egen) og sigtbarhed vælges ved siden af knappen, før du går ind i VR.

## Byg

```
cd source
npm install
npm run build          # skriver ../index.html
node ../../../tools/sync-site.js   # sætter sidens delingskort ind igen
```

Testet: kun at siden bygges, og at den starter som den originale i en browser uden grafikkort (begge går ned ved
det første billede i den software-grafik, testmiljøet har). Selve VR-delen kan ikke afprøves uden en headset-browser
med WebGPU i WebXR.
