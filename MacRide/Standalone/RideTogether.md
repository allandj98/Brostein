# Brostein 0.5.2 på Apple Silicon

Dette er kildekoden til en privat utviklingsutgave for macOS 14 eller nyere.
Den pakkede klienten bruker samme to Unreal-verdener og de samme 67 rutevalgene
som Windows. Bruk en ny utsjekk av denne grenen. Unngå å blande inn spillfiler fra
19-ruterspiloten. Det ferdige spillet trenger verken Xcode eller en lokal romserver
på spillmaskinen. Spilleren kan velge server etter installasjon.

## Serverinnstillinger på Mac

Velg **Fellestur → Serverinnstillinger** før du oppretter eller blir med i et rom.
Skriv DNS-navn og port (443 eller 1024–65535), eller velg **Importer endpoint.json**
fra en betrodd vert. Bare feltene `host` og `port` er tillatt. Kontroller adressen
før du velger **Test forbindelse**. Testen kontrollerer TLS med macOS og sender
ingen turdata. Test en faktisk romkode for å kontrollere spillprotokollen.
**Lagre** gjelder for denne Mac-brukeren, også etter omstart. **Tilbakestill**
fjerner eget valg og går tilbake til eventuell innebygd TLS-server. En pakke
med lokal utviklingsadresse starter uten valgt server. Sykle alene er alltid
tilgjengelig uten romtjeneste. Endringer i vertsnavn og port krever ingen ny signatur.

## Start her på en Mac

Åpne Terminal og skriv `bash ` med mellomrom. Dra filen
`MacRide/Standalone/CheckMac.command` inn i vinduet og trykk Retur.
Sjekken kan kjøres med bare macOS. Den installerer ingenting og viser hvilke
verktøy og versjoner du mangler. Hvis Unreal ligger et annet sted, dra også
inn mappen `UE_5.9` som eget argument før du trykker Retur.

**Bare på byggemaskinen** kan du bruke utviklingsbygget fra
`Tests/Verify051.sh` nedenfor uten Developer ID. Etter bestått test ligger
appen i `build/release/Brostein.app` under den nye testmappen. Uten
romoppsett tester du lokalt. En annen Mac trenger et separat distribuert
bygg. La Gatekeeper være på.

**Til en annen Mac** bruker utgiver en ren Git-utsjekk av godkjent kode på
Apple Silicon. Sørg for at grunnkravene over er på plass før bygging.
Ved separat signering kan byggemaskinen kjøre Verify051.sh uten servervariabler
og overføre signeringsgrunnlaget privat til signeringsmaskinen. Ikke distribuer
utviklingspakken. Eksemplet under gjelder samlet bygging og signering med et
forhåndsvalgt DNS-navn og port. Velg kontooppsett før bygging
for lokal dagbok. Uten det er bare gjest tilgjengelig. Bruk en Developer ID
Application-identitet og en eksisterende notarytool-profil i Nøkkelring.
Kommandoen under bygger og tester på nytt, signerer en kopi, sender
appen til **Apple for notarisering** og kontrollerer en ny utpakking med
Gatekeeper. Kjør den først når innsending til Apple er godkjent. Bytt
eksempelverdiene, og kjør fra repoets rot.

```sh
export BROSTEIN_ROOM_HOST="fyll-inn-privat-vertsnavn"
export BROSTEIN_ROOM_PORT=45670
python3 -B MacRide/Standalone/private_release.py \
  "/Users/Shared/Epic Games/UE_5.9" "$HOME/Brostein-test-052" \
  --identity "Developer ID Application: Navn (TEAMID1234)" \
  --profile "Brostein" --submit-to-apple
```

Bruk bare `Delivery/Brostein-0.5.2.0-Mac-arm64.zip` fra den nye testmappen
til overføring. Bekreft med `shasum -a 256 -c SHA256SUMS.txt` i
`Delivery`. Ingen publisering eller overføring til ryttere skjer automatisk.
Test deretter på en ren Mac og kontroller den faktiske romforbindelsen.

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
rutedata. På Tryvann prøves den pakkede spillmotoren med to simulerte
romsvar og grafikk uten synlig vindu. Testen skal holde rytteren i ro og så
plassere den på 123 meter. I tillegg prøves 67 manuelle starter og 134 korte
sensorturer med simulerte målinger uten lyd eller grafikk. Tid, beståtte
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
  og gjenoppretter en deløkt. Gjesteturer lagres ikke.
- **Manuelle tester** i dagboken viser bare den innloggede profilens lokale
  testsammendrag. De har egen filtype og går ikke til rullerekorder, FIT eller
  synkronisering. Kjør Tryvann ved 251 W, start appen på nytt og kontroller
  at testen finnes her og at listen over rulleøkter er uendret. Logg ut og
  kontroller at en gjest ikke kan se eller lagre testene.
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

## Finn turer på den private serveren

Velg **Fellestur → Finn turer**. Du ser rute, antall ryttere, navnene de
har valgt å vise og om turen er i gang. Velg **Bli med** og deretter **Klar**
når wattkilden er valgt. **Oppdater** henter listen på nytt. En stengt tur
forsvinner når du prøver å bli med. Ved ulik kartversjon må kartet oppdateres.

**Vis meg på nett** er avslått som standard for hver fellestur. Slår du det på
før du oppretter en tur, kan alle med tilgang til den private serveren bli med
fra listen mens invitasjonen er gyldig. Som gjest velger du om navnet ditt skal
vises i listen. Antallet omfatter alle tilkoblede ryttere. I selve rommet ser
deltakerne hverandres visningsnavn. Romkode fungerer fortsatt for skjulte turer.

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
