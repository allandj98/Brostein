# Brostein 0.5.0 · Fellestur

Se [BETA-050.md](BETA-050.md) for den nye Windows-klienten, invitasjoner, felles start og ruter som deler vei. Instruksjonene under gjelder de tre opprinnelige testrutene i den eldre 5A-klienten.

# DRIV 5A | Private testrom i Windows

Vanlig oppstart fra DRIV-Unreal.exe gir solotur. Følg oppskriften under for å aktivere et privat rom i ett bestemt spillvindu. Et rom med én tilkoblet spiller har ingen andre ryttere. Hver ekstra rytter krever en klient som sender posisjoner. Kallenavn og romkode bekrefter ikke identitet, fysisk rulle eller konkurranseresultat.

## Snarvei til privat rom

Kjør `node start.mjs` fra undermappen med romfilene for å lage eller bli med i et privat rom. Velg samme rute i spillet. Lar du dette vinduet stå åpent, er broen tilgjengelig til du lukker spillet. Vertens rom lukkes når verten går ut. Velg 1 eller 2 for lokal test. Valg 3 og 4 er for to PC-er på et privat nett med TLS-sertifikater som beskrevet under. Vanlig oppstart krever ingen server.

## Coll de Rates

Velg rute **3** i romvinduet og velg runden med Coll de Rates i spillet. Du kan også bruke `calperates` i stedet for `tryvann` i kommandoene under. Begge deltakerne må ha en versjon med Calpe.

Fra Parcent måles 6,50 km fra 29,726 til 36,226 km i løypa. Rytterens distanseteller kan avvike litt i svingene. Segmentpanelet vises automatisk 500 meter før start og under klatringen. **K** fester panelet. Tiden, avstanden til toppen og snittwatten gjelder bare bakken.

- Logg inn, koble til rulla og kjør hele bakken uten pause eller signalbrudd. Gjester og manuelle tester kan se tidtakingen uten å komme på listen. Gjenopprettede økter, hopping, spoling og demoer gir heller ingen plassering.
- Ved vanlig oppstart vises de fire beste tidene som er registrert av ulike profiler under den samme Windows-brukeren. Andre vises anonymt med et fast rytternummer. Din tid blir med etter at du avslutter og lagrer turen på vanlig måte. Bare beste godkjente tid per profil beholdes. Listen lagres separat fra dagboken.
- I et privat rom vises de fire beste tidene med rytternes valgte kallenavn. Hver tilkoblet spiller får én plass, med sin beste tid. Rommet sjekker løpende posisjon, effekt, tidsbruk og sammenhengende tilkobling gjennom bakken. Ved avbrudd kan turen fortsatt lagres lokalt. Romlisten tømmes når verten lukker rommet. Et nytt rom starter uten tider.
- Det finnes ingen offentlig eller global rangering. Serveren kontrollerer spillets tids- og posisjonsmeldinger. Deltakerne stoler på hverandres utstyr og klienter.

## Før du starter

- Bruk en installasjon med 5A-koden i både hovedmenyen og spillet. Eldre bygg mangler denne koblingen. Velg **Tryvann**, **Kongsveien** eller Calpe-runden med **Coll de Rates** som egen rute.
- Serveren og hver bro trenger Node.js 26. Kjør `node --version` i PowerShell for å kontrollere tilgangen. Alle nødvendige moduler følger med Node.
- I eksemplene ligger `server.mjs`, `bridge.mjs`, `rates.mjs` og `protocol.mjs` i `C:\DRIV\App\DRIV-Spill\U4\Online\rooms5a`. Bytt til din egen mappe ved behov. Start spillet fra DRIV-Unreal.exe i installasjonsmappen.
- Bruk separate PowerShell-vinduer. Sett variablene bare i vinduet som er angitt. Ikke lagre dem som permanente Windows-innstillinger. Avslutt en eventuell pågående tur først.

## Lokal prøve på én PC

### 1. Åpne et privat rom

Kjør i et nytt vindu. Behold det åpent. Serveren skriver en tilfeldig romkode én gang.

~~~powershell
Set-Location -LiteralPath 'C:\DRIV\App\DRIV-Spill\U4\Online\rooms5a'
node .\server.mjs --route tryvann --port 45670
~~~

### 2. Start broen til spiller A

Åpne et annet PowerShell-vindu. Skriv inn koden fra serveren når du får spørsmål. Broen skal skrive «Klar for tryvann». Hold vinduet åpent mens du sykler.

~~~powershell
Set-Location -LiteralPath 'C:\DRIV\App\DRIV-Spill\U4\Online\rooms5a'
$env:DRIV_ROOM_CODE = Read-Host 'Romkode'
node .\bridge.mjs --route tryvann --port 45670 --udp 45671 --name RytterA
~~~

### 3. Start spillet for spiller A

Åpne et tredje PowerShell-vindu. Variablene i dette vinduet velger rute og den lokale UDP-porten for denne spillprosessen. Romkoden hører bare hjemme i brovinduet.

~~~powershell
$spillmappe = 'C:\DRIV\App'
Set-Location -LiteralPath $spillmappe
$env:DRIV_5A_ROUTE = 'tryvann'
$env:DRIV_5A_UDP = '45671'
& .\DRIV-Unreal.exe
~~~

Velg gjest og manuell watt ved lokal test. Velg **Norge → Tryvann** i spillet og start en tur. Forhåndsvisning og gjenoppretting av en avbrutt økt kobles ikke til rommet. Broen viser «Tilkoblet. Deltakere i rommet: 1» når serveren har fått gyldige posisjoner. Rommet venter ikke på en annen spiller før det gir startsignal. Bruk pause ved behov.

### 4. Prøv med en annen klient

For en lokal test med to separate spillinstanser trenger du én ekstra bro og en egen spillprosess. Bruk egne gjesteøkter, hold en eventuell fysisk rulle utenfor testen og vurder tilgjengelig minne. Ikke åpne samme lagrede økt i to vinduer. Bruk to PC-er dersom startprogrammet bare tillater én prosess eller maskinen ikke tåler to spill samtidig.

Start bro B i et nytt PowerShell-vindu med samme romkode.

~~~powershell
Set-Location -LiteralPath 'C:\DRIV\App\DRIV-Spill\U4\Online\rooms5a'
$env:DRIV_ROOM_CODE = Read-Host 'Romkode'
node .\bridge.mjs --route tryvann --port 45670 --udp 45672 --name RytterB
~~~

Start spill B fra et eget vindu.

~~~powershell
$spillmappe = 'C:\DRIV\App'
Set-Location -LiteralPath $spillmappe
$env:DRIV_5A_ROUTE = 'tryvann'
$env:DRIV_5A_UDP = '45672'
& .\DRIV-Unreal.exe
~~~

Velg samme rute på nytt. Når begge sender data, skal begge broer vise to deltakere. Sykle i nærheten av hverandre for å se den andre på veien. Velg landeveis- eller grussykkel for å prøve dragsug. Temposykkel har ikke dragsug.

For Kongsveien erstatter du `tryvann` med `kongsveien` i alle kommandoer og velger **Norge → Kongsveien** i spillet. En tur på en annen rute, også en lengre rute som passerer Tryvann, kobles ikke til dette rommet.

## To PC-er på privat nett

Standardinnstillingen 127.0.0.1 er bare for én maskin. For lokalnett trenger dere en felles server, to broer, samme versjon av 5A og samme rute. Begge PC-ene må kunne nå serverens private IPv4-adresse på valgt TCP-port. Verken serveren eller broen endrer brannmurinnstillinger. UDP-porten er alltid lokal og kan derfor være 45671 på begge maskiner.

Privat nett krever TLS. Verten må ha et serversertifikat som dekker adressen i IP-feltet i sertifikatets SAN og en tilhørende privat nøkkel. Begge klienter må ha riktig CA-sertifikat. Hold privatnøkkelen på vertens PC. Eksemplene forutsetter at sertifikatfilene finnes fra før. Bytt eksempeladressen og stiene før bruk.

Verten kjører følgende i stedet for trinn 1.

~~~powershell
Set-Location -LiteralPath 'C:\DRIV\App\DRIV-Spill\U4\Online\rooms5a'
node .\server.mjs --route tryvann --port 45670 --host 192.168.1.20 --cert 'C:\DRIV-TLS\server.pem' --key 'C:\DRIV-TLS\server-key.pem'
~~~

Hver spiller, også verten dersom verten sykler selv, kjører følgende i stedet for trinn 2. Bruk forskjellige kallenavn. Dette krever kun det offentlige CA-sertifikatet på hver klient.

~~~powershell
Set-Location -LiteralPath 'C:\DRIV\App\DRIV-Spill\U4\Online\rooms5a'
$env:DRIV_ROOM_CODE = Read-Host 'Romkode'
$navn = Read-Host 'Kallenavn'
node .\bridge.mjs --route tryvann --port 45670 --udp 45671 --name $navn --host 192.168.1.20 --ca 'C:\DRIV-TLS\ca.pem'
~~~

Deretter bruker begge trinn 3 på hver sin PC. Bruk samme serveradresse og TCP-port på begge broer. Oppbevar romkoden privat. Den lokale automatiske testen verifiserer ikke TLS på to fysiske PC-er.

## Feilsøking og avslutning

- Hvis broen står på «Klar», kontroller at du faktisk startet **DRIV-Unreal.exe fra PowerShell-vinduet i trinn 3**, at spillruten samsvarer og at `--udp` er lik `DRIV_5A_UDP`. Valg av feil rute gir solotur.
- Hvis spilleren venter ved start, kontroller at både server og bro er åpne, og at romkode, rute, versjon og porter stemmer. Felles TCP-port er 45670 i eksemplene. Hver samtidig spillinstans på samme PC trenger egen UDP-port mellom 1024 og 65535.
- Ved nettbrudd under sykling faller feltet bort. Broen forsøker å koble til igjen så lenge spillet fortsetter å sende. Etter omstart av serveren er rommet tomt. For å beholde koden ved omstart, angi den i servervinduet med `$env:DRIV_ROOM_CODE = Read-Host 'Romkode'` før serverkommandoen. Koden må være 8–32 store bokstaver eller sifre.
- Avslutt turen og spillet normalt. Stopp broer og server med Ctrl+C. Lukk PowerShell-vinduene for å fjerne variablene. Neste vanlige oppstart av DRIV-Unreal.exe skjer da uten tilkobling til rommet.

## Teknisk kontroll

Menyen bruker `DRIV_5A_ROUTE` og `DRIV_5A_UDP` ved turstart. Den legger selv til `-DrivGroupPort` og `-DrivPrivate5A`. Én server håndterer én ruteversjon med opptil 100 plasser. Tryvann går til tårnet ved 6 012 m. Kongsveien bruker rundeposisjoner fra 0 til 8 964 m. Calpe-runden med Coll de Rates bruker 0 til 74 374 m.

Spillet sender `D2|route|m|speed|dir|rpm|w` omtrent fem ganger per sekund. Calpe-runden med Coll de Rates bruker D3 med ett ekstra felt for millisekunder i bakken eller -1 ved kjøring utenfor rangeringen. Broen sender kallenavn, posisjon i meter, fart, retning, kadens og watt. Ruteversjonen i `protocol.mjs` skal følge spillets løypegeometri. Serveren lagrer ingen tur på disk. Den returnerer opptil åtte nærmeste andre ryttere. Etter 1,5 sekunder uten gyldig posisjon vises ikke rytteren lenger. Samme bro får beholde sin plass i opptil 30 sekunder ved kort brudd.

Kjør denne kontrollen fra mappen med 5A-filene.

~~~powershell
node --test .\rooms.test.mjs .\rates.test.mjs
~~~

Bare testfilene lager syntetiske datapunkter i egne, midlertidige rom. De dekker tidtaking og rangering for Coll de Rates, rutegrenser, feil romkode og versjon, rundeskille, gamle posisjoner, gjenopptakelse, to separate UDP-broer, omstart av serveren og 100 lokale klientforbindelser ved 5 Hz. Dette er en protokolltest. Unreal, fysisk rulle og to PC-er må prøves separat.
