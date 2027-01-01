# Brostein – server i Fellestur

Åpne Brostein og velg **Fellestur**. Verten velger **Start server**. En gjest som allerede er koblet til en annen server, skal bare velge **Ryttere på nett** eller skrive inn en kode.

- **Kun denne PC-en** gir en lokal test. Ingen andre maskiner kan bli med.
- **Privat nett** betyr at Tailscale Serve har bekreftet en privat videresending. Test at enhetene faktisk har kontakt før økten.
- Kryss av for **Vis meg på nett** før du lager en synlig tur. Alle som har tilgang til denne serveren kan deretter velge turen og **Bli med**. Hvis valget er av, krever turen kode.
- En gjest kan bli med uten å vise navnet sitt i listen. Alle i selve rommet ser visningsnavnene. Navnene er selvvalgte. Listen viser opptil ti synlige navn per tur og teller også gjester som har skjult navnet. Soloturer står aldri på listen.
- Velg **Til spillet** for å sykle. Minimering beholder serveren. Lukker du vertsvinduet eller stopper serveren, avsluttes rommene på den. Serveren lagrer ingen rom på disk.
- Koden og oppføringen utløper etter 30 minutter. Windows henter listen hvert tiende sekund mens den er åpen. Oppdater manuelt med **Oppdater**. En gyldig gjenoppkobling til en pågående tur følger fortsatt samme regler som tidligere.

## Første tur på to maskiner

Installer Tailscale og logg inn med hver deres konto. Bruk **Oppsett** mens serveren er av. Begrens delingen til gjestens enhet og TCP 443 i Tailscale før du deler vertsmaskinen. Kontroller også at ingen brede regler fortsatt gir annen tilgang. Bruk et nøytralt maskinnavn som brostein i Tailscale. Aktiver MagicDNS og HTTPS-sertifikater. Hele sertifikatnavnet blir offentlig i sertifikatloggen.

Velg riktig gjestemaskin og bekreft tilgangen i Brostein. Dette oppsettet gjelder én invitert enhet. Windows lagrer gjestevalget utenfor den signerte spillmappen. Ved oppstart kontrolleres enhets-ID og Tailscale-adressene. Videresending med TLS bruker Tailscale Serve og PROXY v2. Ingen eksisterende Serve-innstilling, brannmur eller rutertillatelse blir endret. Ekstern tilgang kan aldri bekreftes av en lokal romtest alene.

**Kopier Mac-oppsett** gir kun vertsnavn og port som JSON. Del privat til den som bygger Mac-appen. Se [veiledningen for Mac](../../../MacRide/Standalone/RideTogether.md). I Mac-appen heter listen **Finn turer**. Andre Windows-klienter kan kobles til via [Use-Room.ps1](Use-Room.ps1). En separat privat server kan fortsatt settes opp for flere gjester med [den opprinnelige veiledningen](README.md). Hold faktisk konfigurasjon og tilgangsdata utenfor Git.

## Bygg og test

For et lokalt vertsbygg, angi parameteren `-ServerRuntime` med full sti til en klarert, signert Node.js 24 eller 26 for Windows x64 i Build-Windows4.ps1 eller Build-Client.ps1. Kontroller distribusjonsrettigheter og lisensfiler før eventuell distribusjon. Serverfilene tas med i det signerte manifestet. Ikke legg kjørbare filer eller nøkler i Git.

Test-Client.ps1 tester klienten, romprotokollen og kontrollen av vertens levetid. Nettverksprøvene går på lokal sløyfe med testdata. Test også start, stopp og ny start, opptatt port, minimering og lukking, skjult og synlig vert, samt tilkobling fra en annen maskin før ekstern bruk.
