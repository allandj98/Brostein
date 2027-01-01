# Brostein 0.5.1 på Apple Silicon

Dette er kildekoden til en privat utviklingsutgave for macOS 14 eller nyere.
Den pakkede klienten bruker samme to Unreal-verdener og de samme 67 rutevalgene
som Windows. Bruk en ny utsjekk av denne grenen. Unngå å blande inn spillfiler fra
19-ruterspiloten. Det ferdige spillet trenger verken Xcode eller en lokal romserver
når utgiver har konfigurert en tilgjengelig privat tjeneste og fullført distribusjonen.

## Utviklertest uten maskinvare

Kjør i roten av repoet på en Mac med Xcode, Node og Python 3.11 eller nyere.

```sh
bash MacRide/Standalone/Tests/Together.sh
```

Skriptet bygger C++-sensorprøven og Swift-klientene. Det kjører et eget Node-rom
på lokal sløyfe med tilfeldig port. Kontrollene omfatter fellestur med to klienter,
FTMS-svar, gir, tidsavbrudd, manglende sensorer, to syntetiske dagbøker, avbrutt
lagring og en uavhengig Python-leser for FIT og den private sikkerhetskopien.
Ingen virkelig konto, enhet eller opplasting inngår.

## Bygg og prøv hele pakken

Bruk Unreal Engine 5.9, en ny utmappe utenfor Git, PowerShell 7 og
[pakkeverktøyene for DMG](README.md#bygg-på-utviklermaskinen). Kontroller ledig plass
før bygging. Bygget skriver kun til en ny mappe og erstatter ingen installert app.

```sh
bash MacRide/Standalone/Tests/Verify051.sh "/Users/Shared/Epic Games/UE_5.9" "/absolutt/ny/testmappe"
```

Dette kjører først den isolerte testen, bygger begge spillverdener, pakker hele
katalogen uten nettavhengighet og kontrollerer signaturen. Deretter prøves
kompakt levering med et lokalt speil, reparasjon, oppdatering og tilbakeføring av
rutedata. Til slutt prøves 67 manuelle starter og 134 korte sensorturer med
simulerte målinger uten lyd eller grafikk. Dette er starttester. Tid, beståtte
rutevalg og alle avvik må føres i testprotokollen.

Skriptet bruker ad hoc-signering og lager private byggfiler. En reell overføring
til en annen Mac krever riktig signering av innebygd kode og appen, Apple-notarisering
og festet billett. Kontroller Gatekeeper på en ren Mac uten utviklerverktøy. Ikke
deaktiver sikkerhetskontroller. Verifiser separat at gammel app, lokal dagbok,
ruter og aktiv tur beholdes under oppdatering. Testen av rutedata verifiserer
ikke automatisk utskifting av selve appen. Det finnes ingen ny distribusjonskanal
for spillfilen her.

## Valg for utgiver før signering

- Sett `BROSTEIN_ROOM_HOST` og `BROSTEIN_ROOM_PORT` lik den godkjente
  [private romtjenesten](../../Online/rooms5a/BETA-051.md). Uten dette brukes
  bare 127.0.0.1 på port 45670. Utenfor lokal sløyfe kreves TLS med gyldig
  sertifikat for verten. Brukere skal bare skrive romkoden.
- Uten kontokonfigurasjon kan brukeren velge gjest. Sett enten
  `BROSTEIN_WEBSITE_CLIENT` for eksisterende nettstedsinnlogging eller
  `BROSTEIN_TEST_ACCOUNT` for et godkjent isolert testmiljø. Variabelen peker
  på en privat JSON-fil utenfor repoet. Filen skal bare inneholde `url` med
  HTTPS-opprinnelse og `publishable` med prosjektets offentlige klient-ID.
  Legg aldri inn hemmelige nøkler, tilgangstegn eller kontodata. Den valgte
  filen bygges inn i den signerte appen. I en eldre pilot som bygges på nytt,
  må nettstedsfilen legges i `Contents/Resources/WebsiteClient.json` før signering.
- Kun testkonfigurasjonen aktiverer venne-, rapport- og sikkerhetskopifunksjonene.
  Miljøet må ha samme kontotilgang som nettsiden og de eksisterende
  [private RPC-ene](../../DRIV-UE-Kilde/Cloud/README.md) med `002_together.sql`.
  Denne byggeprosessen installerer ingen SQL. Den oppretter ingen kontoer.
  Tidligere installasjoner endres ikke.
- `Vis venner` henter bekreftede kontoer og respekterer valgene for nettstatus,
  rute, private invitasjoner og uoffisielle segmenttider. Bare verten kan
  tilby en gyldig kode. Selvvalgt romnavn er ingen bekreftet identitet.
  Klienten viser vennelister for Gressbanen–Tryvann og Coll de Rates. Den
  sender ingen segmentresultater eller offisielle rekordkrav.
- En innlogget rulleøkt lagres lokalt med egen UUID. Åpne treningsdagboken og
  velg **Vis FIT** for å finne filen. Etter avbrudd leser samme konto sin journal
  og gjenoppretter en deløkt. Verken gjest eller manuell test gir en lagret økt.
  Nett kreves for innlogging, men en påbegynt økt kan fortsette lokalt.
- **Legg neste rulleøkt i min private synkroniseringskø** krever en fullstendig
  Unreal-kvittering med tilhørende tidsserie. Velg deretter **Synkroniser kø**
  når nettet er tilbake. Den samme økt-ID-en brukes ved gjentakelse. En avbrutt
  økt, delvis tidsserie eller uoverensstemmelse sendes aldri. Kun `.stream`
  og `.tour` sikkerhetskopieres, i denne rekkefølgen, med innsetting uten
  overskriving. Det er ingen automatisk nedlasting av historikk til Mac,
  Strava-overføring eller synkronisering av utstyrs-ID-er.
- **Rapporter feil** viser de fire feltene før en eventuell aktiv innsending.
  Romkode, navn, enhetsidentifikatorer, nøkler og fritekst er utelatt.

## Fysisk prøve med to hjemmenett

1. Bruk godkjente testkontoer i signerte klienter. Velg wattkilde og deretter
   kontrollerbar rulle, puls, kadens og gir hver for seg. Start med lav belastning.
   Bekreft reaksjonen fysisk. En kvittert FTMS-kommando beviser ikke motstand.
2. Opprett Tryvann på Windows. Skriv koden på Mac. Kontroller riktige rytter-
   og rutenavn, velg **Klar** begge steder og sjekk samtidig nedtelling.
3. Kjør minst 60 minutter. Prøv Naturlig med 100 % og gir 12 i motbakke og
   nedover, begge girknapper, tastatur, mus og ERG. Kontroller lokale målwatt.
   Velg **Hold sammen** på begge sider og kontroller at pausede ryttere står.
   Slå modusen av. Assistert distanse skal fortsatt være tydelig merket.
4. Bryt forbindelsen til romtjenesten for én klient i 30 sekunder. Bekreft
   lokal fremdrift uten dragsug, én rytter etter retur og ingen ekstra distanse.
   Test sensorutfall separat, med kontrollert stopp og manuell gjenopptakelse.
5. Avslutt, sjekk at motstanden er frigitt, og åpne én FIT per konto i en
   uavhengig leser. Sammenlign tid, distanse, høyde og målinger. Først når
   disse punktene er verifisert kan prøven mellom plattformene godkjennes.
