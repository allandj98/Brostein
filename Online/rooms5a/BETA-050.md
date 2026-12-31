# Brostein 0.5.0 · Privat fellestur

## Bli med på Windows

1. Åpne Brostein og velg **Fellestur**. Vanlig start gir fortsatt solotur.
2. Bruk **Lim inn invitasjon** eller skriv inn vert, port og romkode. Bekreft at du kjenner verten før du kobler til.
3. Velg en rute i samme område og et visningsnavn. Hvis du vil vise land og watt per kilo, oppgi landskode og samme vekt som i spillprofilen.
4. Skriv eventuelt inn vennenes visningsnavn, skilt med komma. Grønn tekst fremhever dem blant rytterne i nærheten. Vinduet for fellestur viser hvilke av disse navnene som er aktive i rommet.
5. Trykk **Bli med på turen**, koble til utstyret eller velg manuell test og start den valgte ruten. La det minimerte vinduet for fellestur være åpent.
6. **Kopier invitasjon** legger vert, port, rute og privat romkode på utklippstavlen. Del den kun med dem som skal sykle. Invitasjonen limes inn i Brostein.

Spilleren trenger ingen lokal Node-installasjon for å bli med via den medfølgende Windows-klienten. Den eldre, separate **Start-Fellestur.cmd** er et verktøy for lokal testing med Node og har bare tre rutevalg.

## Hva deltakerne ser

- Rommet viser det valgte visningsnavnet, strekning, fart, retning, kadens og watt. Deling av land og W/kg er valgfritt. Vennelisten og den oppgitte vekten behandles lokalt. Andre kan utlede omtrentlig vekt fra watt og W/kg.
- En plass blir først synlig når spillklienten leverer en posisjon. En tom vei fylles aldri med kunstige deltakere. Rommet beholder ingen treningshistorikk.
- Visningsnavn er selvvalgte, og koden gir adgang til rommet. Vennemarkeringene gjelder bare dette rommet og denne økten. Det finnes ingen verifisert venneliste på tvers av kontoer i denne utgaven.
- Rommet tar opptil 100 deltakere. Du ser de åtte nærmeste på samme rute eller felles vei. Ryttere innenfor 180 meter vises i 3D. Dragsug gjelder bare bak syklister i samme retning og slås av ved bortfall av ferske data, pause og temposykkel.
- Starten kan vente på flere aktive spillere og teller så ned samtidig. Ved brudd etter start fortsetter turen lokalt. Klienten prøver automatisk å koble til igjen. Hvis verten ikke er tilgjengelig før start, kan du avslutte og starte en solotur.

## Drift av et lukket testrom

Én Node 24-prosess betjener ett privat rom. Bruk forskjellige porter og koder for uavhengige rom. Kjør fra mappen med romfilene. For en lokal prøve med to deltakere kan verten kjøre

~~~powershell
node server.mjs --route tryvann --port 45670 --wait 2 --countdown 5
~~~

Standardadressen er 127.0.0.1. På ulike nettverk må verten ha en tilgjengelig TCP-port og et gyldig TLS-sertifikat for adressen spillerne bruker. Windows-klienten bruker systemets sertifikatlager. Sertifikatets private nøkkel skal kun finnes på verten. Dette eksemplet forutsetter at verten allerede er satt opp.

~~~powershell
node server.mjs --host 0.0.0.0 --port 45670 --route calperates --wait 2 --countdown 10 --cert C:\TLS\fullchain.pem --key C:\TLS\private.pem --data C:\Brostein\Service\DRIV-Beta\Content\DrivData
~~~

Bruk det virkelige vertsnavnet i invitasjonen. Adressen 0.0.0.0 er bare for lytting på serveren. Serveren genererer romkoden ved oppstart. For å beholde koden ved en planlagt omstart kan verten angi DRIV_ROOM_CODE i prosessmiljøet. Ikke legg koden i Git eller delte logger.

**Rutegrunnlag.** Alle 50 hovedruter og 17 varianter har egne avstandsgrenser i courses.mjs. Områdefeltet avgrenser hvilke ruter som kan dele rom. Ulike ruter bruker kjørelinjene i den lokale datamappen, med egne stasjonsverdier for Tryvann. Uten riktige data kan ryttere på ulike ruter forsvinne fra hverandres vei. Velg samme rute når dere vil holde sammen hele turen. Egendefinerte ruter, fri Oslo-navigasjon og bytte til en annen rute via en målportal støttes ikke i et aktivt rom. En målportal kan videreføre den lokale turen.

**Før ekstern beta.** Ingen offentlig tjeneste følger med kildekoden. Prøv DNS, brannmur, sertifikatkjede, forbindelsesbrudd og forsinkelse med to fysiske PC-er. Velg driftsansvarlig, kapasitet, adgangskontroll og overvåking før bredere bruk. Ikke eksponer utviklerens maskin som offentlig tjeneste. Mac-integrasjonen og kontobaserte invitasjoner må testes separat.

## Automatiske kontroller

Kjør i rommappen med Node 24. På Windows bygger den siste testen to egne klientbroer og bruker syntetiske UDP-målinger i et midlertidig testrom. Angi BROSTEIN_ROOM_DATA til en fullstendig datamappe for å inkludere geografitesten fra Norge og Frankrike.

~~~powershell
$env:BROSTEIN_ROOM_DATA = 'C:\Brostein\Service\DRIV-Beta\Content\DrivData'
node --test rooms.test.mjs rates.test.mjs crossroads.test.mjs
.\Test-Client.ps1
~~~
