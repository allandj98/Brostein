# Dagbok etter avbrutt sensorøkt på Mac (#91)

Kjør fra roten på en Mac med Swift og Python 3.

```sh
bash MacRide/Standalone/Tests/SensorRecovery.sh
```

Skriptet kompilerer SensorSession og Trainer med BROSTEIN_PACKAGED. Det bruker en egen midlertidig mappe for både hurtiglager og testdagbøker. Målingene for Tryvann ved 250 W er syntetiske. Verken spillvindu, konto, Bluetooth eller Unreal startes.

- Gjesten avslutter uten dagbok, FIT eller varsling om fullført tur.
- En profil får én fullført tur etter pause, ny tilkobling og to avslutningskall.
- En annen prosess holder en pågående tur åpen i en separat profil. Lesing underveis skal la journalen ligge. Prosessen avslutter uten normal opprydding etter tre simulerte sekunder. Neste lesing skal hente tilbake tre sekunder og 15 meter som avbrutt tur. Ny lesing skal beholde én oppføring og samme FIT-innhold.
- Den første profilens JSON og FIT skal være byteidentiske før og etter gjenopprettingen.

Skriptet fjerner hele testområdet når det avsluttes. Det verifiserer ikke om selve spillet fjerner midlertidige brofiler etter et krasj.

## Fortsatt nødvendig i pakket klient

Bruk en separat testkonto. Kontroller Bluetooth-tillatelse, avslag og nytt forsøk med fysisk FTMS-rulle og effektmåler. Koble fra under turen og bekreft pause uten ekstra distanse. Koble til igjen og sjekk at turen venter på aktiv gjenopptakelse. Avslutt og åpne dagboken på nytt. Sammenlign med gjest og manuell test som ikke skal opprette lagrede turer. Noter versjon, macOS og resultat uten enhets-ID eller spillerdata.
