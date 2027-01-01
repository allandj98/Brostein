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

## Kontosynk, turbilder og eksport på Mac

På en pakke med nettstedsinnlogging er synkronisering av nye fullførte
Bluetooth-turer aktiv som standard. Valget huskes per konto. Den lokale
dagboken beholder turens ID. Ved avslutning eller neste innlogging sendes
samme ID, meter og sekunder til driv_record_browser_ride med brukerens
innlogging. Både ny registrering og allerede registrert ID gir en lokal
kvittering. Deløkter, gjester og manuelle tester sendes aldri. En tur må
ha minst ett sekund og runde til minst én meter. Eksisterende turer kan
legges til med **Treningsdagbok → Synkroniser turer**. Nettsiden registrerer
synktidspunktet. Den opprinnelige starttiden beholdes lokalt.

**Lagre turbilder på Mac-en** bruker gjeldende bilde fra spillmotoren under
aktiv sykling. Skrivebord, andre vinduer og det separate Mac-panelet blir
ikke med. Første bilder tas etter 15 og 90 sekunder, deretter ved fem
minutter og med større mellomrom på lange turer. Maksimalt 19 bilder per
tur. Bildene ligger sammen med turen i en egen mappe per tur-ID og konto.
**Bilder** viser turen som et galleri med manuell lagring av valgte bilder.
**Eksporter** kopierer FIT og alle JPEG-bilder til en ny mappe. **Åpne
Strava** åpner bare den manuelle opplastingssiden. Bilder kan legges til
ved redigering av aktiviteten i Strava.

Kjør sensorprøven med `--photos` for å rendere Tryvann uten synlig vindu
og teste JPEG, FIT og profilskille med simulerte 250 W. Kjør Together.sh
for å teste kvitteringer, samme tur-ID ved nye forsøk og simulerte
Click-trykk helt frem til FTMS-kommandoen. Ingen av testene sender til
nettstedet, Strava eller en fysisk rulle.

**Lysere HUD** endrer bare bakgrunnen til Mac-panelet under turen. I ERG
senker **Lett** målet til høyst 70 W. Verifiser både minus og pluss før tur.
En Bluetooth-tilkobling alene bekrefter ikke at knappene sender.
