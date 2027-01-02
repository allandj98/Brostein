# Brostein 0.5.2 · privat fellestur

## Finn noen å sykle med

Velg **Gå online** og åpne **Ryttere på nett** på Windows, eller velg **Gå online** i feltet for fellestur på Mac. Begge må bruke samme private server. Du kan se listen uten å vise ditt eget navn. Velg rytter eller tur og trykk **Bli med**. Spillet kontrollerer rutens versjon før start. Romkoden fungerer fortsatt når en tur er skjult.

- Med **Vis meg på nett** deler du visningsnavnet ditt i listen når verten har åpnet rommet for dette. Som vert åpner du samtidig turen for alle med tilgang til serveren. Listen viser opptil ti delte navn per rom. Antallet i rommet inkluderer også skjulte deltakere.
- Velg **Del posisjon** i tillegg hvis andre på serveren skal se hvor på ruten du er og hvor mange watt du tråkker. Kilometer viser posisjon langs traséen. På returen kan tallet synke. Lagring av øktdistanse påvirkes ikke.
- Vekt er valgfritt. Fyller du inn vekt, beregner klienten W/kg og sender forholdstallet til dem i rommet. Velger du også å dele posisjon og watt, vises W/kg i listen. Watt og W/kg sammen kan røpe omtrent hvor mye du veier. La feltet stå tomt for å skjule W/kg.
- Windows oppdaterer listen hvert tiende sekund. Bruk **Oppdater** for å hente nye målinger på begge plattformer. Når en kode utløper eller verten kobler fra, forsvinner turen ved neste oppdatering.

## Fra Tryvann til fellesstart

1. Åpne **Fellestur**. Velg et visningsnavn og sjekk hvilke data som deles. Bruk ulike navn i rommet. Navnene er selvvalgte. Lokal fremheving av navn gir ingen bekreftelse på hvem som sykler.
2. Verten velger **Tryvann** og **Opprett fellestur**. Kopier koden på åtte tegn og gi den privat til medrytteren. Velg **Til spillet**.
3. Gjesten skriver inn koden og velger **Bli med med kode**. Koden finner riktig rute. Klienten sjekker ruteversjonen før den åpner spillet. Et nytt kart kan kreve nedlasting.
4. Begge velger utstyr og åpner ruten. Romvinduet viser hvem som er klar og hvem som venter på utstyr. Nedtellingen starter når verten og minst én medrytter har kontakt og alle i rommet er klare.
5. Begge må slå på **Hold sammen** for å få hjelp med farten. På Windows kan du åpne det minimerte fellesturvinduet og endre valget underveis. Pause, null watt eller motsatt retning avbryter hjelpen. Assistert distanse skal holdes utenfor konkurranser.
6. Verten kan velge **Lukk rommet**. Ved kontaktbrudd etter start kan begge sykle videre lokalt. Opprett en ny kode hvis rommet er stengt eller tjenesten er startet på nytt.

Vil du sykle uten å dele opplysninger, velg **Sykle alene** i startprogrammet. I et privat rom deler du navn, tilkobling, rute, posisjon, retning, fart, watt og kadens med deltakerne. Windows kan i tillegg dele land. Gi aldri romkoder, treningsdata eller tilgangsnøkler i feilrapporter.

**Eldre rom** på Windows beholder den tidligere invitasjonen med serveradresse. [0.5.0-tjenesten](BETA-050.md) kjører separat og mangler kortkoder.

## Utviklerprøve på én maskin

Krever Node 24. Ingen avhengigheter eller eksterne tjenester trengs. Kjør fra denne mappen. Bare testprogrammet åpner rom, og standardadressen er lokal.

~~~powershell
node together.mjs
~~~

Bygg Windows-klienten i en tom testmappe med `Build-Client.ps1 -Output <mappe>`. For to samtidige spill må installasjonene ha ulike testmapper og profiler. Startprogrammet leser bare rute-ID og lokal UDP-port fra valgfilen. Den bruker samme rutekatalog som soloturene. Ved uttrykkelig aktivert vennedeling kan startprogrammet i tillegg utveksle en kortkode over egne anonyme rør. Gruppevinduet krever fortsatt et eget klikk for å bli med.

Kjør testene separat. Sett `BROSTEIN_ROOM_DATA` til mappen med alle stasjonsfilene for å ta med geometritesten for Norge og Frankrike.

~~~powershell
node --test rooms.test.mjs rates.test.mjs crossroads.test.mjs together.test.mjs
.\Test-Client.ps1
node load-together.mjs 120
~~~

Windows-testen bygger to egne broer og bruker simulerte målinger. Nettbruddet gjelder bare gjestens lokale testforbindelse. For 30 sekunders avbrudd, kjør `node test-together-client.mjs <sti-til-GroupTest.exe> --outage-30` med testprogrammet fra samme bygg. Belastningstesten lager 20 TCP-klienter og måler tur-retur-tid, mottatte svar, frakoblinger, prosessortid og minne for tjeneste og testgenerator i samme prosess. Målingene sier ingenting om grafikk eller forsinkelsen mellom to hjem.

## Drift i et godkjent, lukket testmiljø

Denne versjonen oppretter ingen ekstern tjeneste. For to hjem, bruk
[serveroppsettet for 2–20 private enheter](private/README.md). Det kontrollerer
TLS, avgrenser tilgangen og lager én felles innstillingsfil. Oppskriften
nedenfor er for manuell drift på et separat tilgangsbegrenset testnett.

1. Bruk en egen testmaskin på et godkjent, adgangsbegrenset nett med DNS-navn og gyldig TLS-sertifikat. Hold sertifikatnøkkelen utenfor Git. Begrens trafikken til testdeltakerne. Romkoder gir tilgang til ett rom og erstatter ikke tilgangskontroll til testnettet.
2. Kopier `together.mjs`, `server.mjs`, `protocol.mjs`, `courses.mjs`, `roads.mjs` og `rates.mjs` fra samme revisjon. Bruk én Node-prosess. Last eventuelt inn samsvarende stasjonsfiler for projeksjon på tvers av kompatible ruter. Bruk den private adressen til testmaskinen i stedet for eksempelet under.
3. Start tjenesten under en egen konto med lesetilgang til testfilene. Kontroller sertifikatkjeden og behold ordinære kontroller på begge plattformer.

~~~sh
node together.mjs --host 10.10.0.12 --port 45670 \
  --cert /run/brostein/fullchain.pem --key /run/brostein/key.pem \
  --data /srv/brostein/DrivData
~~~

4. Sett `BROSTEIN_ROOM_HOST` til DNS-navnet og `BROSTEIN_ROOM_PORT` til samme TCP-port i teststartprogrammet på Windows. Bruk samme endepunkt i den pakkede Mac-appens signerte romkatalog. Ingen spiller skal måtte angi en adresse. Ukryptert TCP er begrenset til `127.0.0.1`. Ikke eksponer en spillers PC for internett.
5. Test først med to isolerte profiler. Kontroller tilkobling, kodeutløp, versjonsavvisning, oppstart, 30 sekunders avbrudd og gjenoppkobling etter kodeutløp. Test deretter minst én time på fysiske ruller fra separate nett. Sammenlign hver persons FIT-fil med egne målinger.

## Protokoll og levetid

- En klient kan be om `browse` med `metrics: true`. Bare deltakere som selv har satt både `visible` og `metrics` til `true` ved `join`, får målinger i `stats`. Hver måling oppgir indeks i `names`, posisjon i meter som `m`, effekt som `w` og eventuelt `ratio` i W/kg. Tjenesten viser bare målinger som er høyst 600 ms gamle ved forespørselen, etter start og på rommets egen trasé. En eldre klient kan fortsatt bruke `browse` og `pick` uten å dele flere data. En eldre server kan svare uten `stats`.

- UTF-8 med ett JSON-objekt per linje. Hver kontrollforespørsel bruker en ny forbindelse. `create` tar rute-ID, stasjonsversjon og en tilfeldig nøkkel på 24 byte skrevet som 48 små heksadesimale tegn. `resolve` tar koden. Begge svarer med `route`, `version`, `code` og `expires` i millisekunder siden Unix-epoken. `close` krever koden og vertens nøkkel.
- En ny kode gjelder i 30 minutter. Etter åtte feil på et minutt begrenses nye forsøk fra samme adresse. Tidligere deltakere kan gjenoppta med samme nøkkel etter kodeutløp. Avbrutte plasser beholdes i opptil ti minutter. Rom lever i maksimalt tolv timer. Tjenesten holder bare tilstanden i minnet.
- `join` på spillforbindelsen bruker kode, rute, versjon, visningsnavn og øktnøkkel. Send `waiting` mens utstyr og spill klargjøres. Ved sykling sendes stasjon i meter, fart i m/s, retning, kadens og watt i `p` omtrent fem ganger per sekund med `ready` og `hold`. Klienten får inntil åtte nærmeste medryttere. En utdatert måling fjernes fra posisjonslisten etter 600 ms. La kontakter og romkoder være utenfor logger.
- Startsignalet er `delay=0`. Verdien `999000` betyr vent på deltakere eller utstyr. Et senere innslipp på samme rute kan plassere den nye rytteren tre meter bak verten. En gjenopprettet forbindelse får ingen ny plassering. Ved nettbrudd opprettes ingen ekstra distanse på serveren.
- Tjenesten er for privat testing. Den utsteder ingen kontobevis og lagrer ingen offisielle segmentrekorder. Ruteversjonen i `courses.mjs` må endres ved nye stasjonskoordinater. Utgivelsesløpet må også kontrollere at kartfilene og spillbygget faktisk samsvarer med denne versjonen.
