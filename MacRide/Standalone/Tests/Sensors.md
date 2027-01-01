# Sensorprøve på alle pakkede ruter

Bygg på nytt med Cook.sh slik at den pakkede spillfilen får den oppdaterte sensorbroen. Kompiler deretter [sensorprøven](../README.md#test-sensorbroen-i-den-pakkede-appen) og bruk `"$testdir/sensors" "/sti/til/Brostein.app" --all`.

Standardprøven bruker Tryvann. Med `--all` kjører den to korte økter per rutevalg, 134 i full 0.5.1-katalog, i den virkelige spillprosessen uten grafikk. Gjesten får eksplisitt brudd. For den simulerte profilen slutter sensoren å sende målinger slik at siste måling utløper. Begge skal stå i ro ved ny tilkobling. En lagret tur i en annen testprofil skal være uendret etter hver prøve.

Kjør også `clang++ -std=c++20 MacRide/Bridge/check.cpp -o "$testdir/bridge" && "$testdir/bridge"`. Testen erstatter målefilen mellom åpning og lesing. Den åpne filen skal fortsatt gi gyldig effekt selv når den gamle katalogoppføringen er fjernet. Flere harde lenker skal fortsatt avvises.

Disse prøvene bruker ikke fysisk utstyr, Bluetooth-tillatelser eller en ekte innlogging.

## KICKR og Zwift Click med to knapper

Bruk en separat pakke med nettstedsinnlogging hvis turen skal lagres. Logg inn
før start. Velg KICKR som wattkilde og velg samme rulle under **Velg FTMS-rulle**.
Start i **Kun måling**. Vekk Click med et knappetrykk og velg **Velg gir**.
Sjekk at pluss og minus registreres én gang hver uten å endre belastningen.

Når rytteren er klar, test med lav belastning. I **Naturlig** skal ↑ og +
øke gir, ↓ og − senke gir. Klikk i spillbildet for tastaturfokus.
I **ERG** endrer de samme knappene målet med 5 W per trykk. Mål og målt
watt kan være forskjellige. Hvis rulla ikke bekrefter FTMS-støtte for en
modus, skal den ikke kunne velges.

Kontroller watt, NP og gir eller ERG-mål. NP beregnes fra motorens arbeid
og aktive tid i hele 30-sekunders vinduer med ett sekund mellom vinduene.
Pause eller signalbrudd avbryter pågående vindu. Fullførte vinduer beholdes
ut turen. Avslutt, sjekk dagbok og FIT, og start en ny tur med tom NP.
