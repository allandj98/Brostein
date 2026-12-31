# DRIV 4 for Windows

Start **DRIV-Unreal.exe**. Velg gjest eller profil, åpne **Ruter**, velg en rute og trykk **SPILL**. Velg manuelle watt for en test uten rulle. Bruk **Konto** for lokal pålogging. En gjestetur er midlertidig. En tur med manuell effekt blir lagret som test når du har en profil. Hold Shift inne under oppstart for å vise launcheren hvis du har aktivert hurtigstart.

## Innhold på PC-en

- **Spill nå** klargjør hele ruten før spillet åpnes. Dette er standardvalget. Du kan fullføre uten nett.
- **Strøm underveis** henter først vei, høyde, oversiktskart, grunnterreng og første detaljområde. Under sykling henter launcheren neste område basert på fart, pakkestørrelse og overføringshastighet. Utgangspunktet er minst 5 km. Gåsbu og Tangen bruker områdeinndeling på 2 048 m. De tre Torrox-rundene bruker 2 560 m. Gåsbu planlegger også nytt drag og returen til Vikingskipet. Ved brudd fortsetter treningen med grunnterreng. En ufullstendig veifil blokkerer start.
- **Last ned for offline bruk** beholder ruten permanent. Det samme kan gjøres for en region. Du kan velge automatisk oppdatering og senere frigjøre plass. Delte avhengigheter som trengs på andre installerte ruter beholdes.
- **Innstillinger** lar deg velge lagringssted, grense for midlertidig lagring og tjener. Standardgrensen er 1 024 MiB i tillegg til permanente og aktive ruter. Menyen i spillet har tilgang til monterte ruter. Gå tilbake til launcheren for å hente en rute som mangler.

Ghettodromen følger installasjonsfilen. Første tur der krever ingen nettilgang. Andre ruter krever en signert rutekatalog og tilhørende objekter fra den konfigurerte tjeneren eller et eget arkiv kalt DRIV-Rutepakker ved siden av DRIV-Unreal.exe. En lokal filkopi brukes kun når ingen nettadresse er valgt. Den lokale testinstallasjonen har et slikt arkiv. En ny installasjon av kun DRIV-Setup.exe har det ikke. Spilleren trenger Windows x64 med .NET Framework 4.8 og en grafikkprosessor som kan kjøre spillet. Node 26 trengs kun for [frivillige private testrom](../Online/rooms5a/README.md).

## Fra kildekode til testbygg

1. Opprett hver sin arbeidsgren fra oppdatert main. Beskriv endret område, teststrekning og gjenbrukte veier i hver pull request. Samle ferdige endringer på en felles testgren. [Rutedata](Rutedata4.md) beskriver originaldata, kontroller og kreditering.
2. Oppdater en eksisterende veifil eller modell i riktig kildemappe. Legg en delt ressurs til alle relevante ruter i Launcher/pack.py. Like filer lagres én gang per SHA-256. Geografisk oppdeling skjer i Streaming/split_hamar.py. Behold felles Oslo- og Tryvann-kode på alle berørte veier. For en ny rute-ID må du også registrere ruten i menyen, tjenesten og Unreal, legge inn bilder og bygge spillet på nytt. En bygning som er definert i C++ krever ny spillfil. Løse kartdetaljer kan oppdateres med kun ny katalog og endrede objekter.
3. Bygg Windows-klienten og tjenesten i en separat mappe som i [byggeveiledningen](Windows.md). Kjør Package.ps1 med -VersionFolder U4. Bruk den komplette U4-mappen som inndata til følgende kommando fra DRIV-UE-Kilde. Angi et nytt arbeidsområde, private testnøkler utenfor prosjektet og stigende katalognummer.

~~~powershell
.\Launcher\Build-Windows4.ps1 -FullSlot "$full\DRIV-Spill\U4" -Work $work -PrivateKey "$keys\qa.key" -PublicKey "$keys\qa.pub" -Sequence 2 -Channel beta
~~~

4. Kontroller Setup, Portable og Feed i arbeidsområdet. Kjør tjenestetestene, Test-SourceChecks.ps1, Launcher/Test-Storage.ps1 og Update/Test-Update.ps1. Installer i tom mappe. Kjør førstegangsbruk og den isolerte strømmetesten nedenfor. Start den lokale filserveren via Python-parameteren i testen. Bruk kun en separat testinstallasjon og et nytt arbeidsområde med Feed som undermappe.

~~~powershell
$setup = Start-Process "$work\Setup\DRIV-Setup.exe" -ArgumentList "--silent --dir `"$work\Test`"" -Wait -PassThru
if ($setup.ExitCode) { throw 'Installation failed' }
$app = "$work\Test\App"
.\Launcher\Test-FirstRide.ps1 -Output $app -Work "$work\First" -Reopen
foreach ($scenario in 'Normal','Warm','Broken','Slow','Spain','Full','Offline','Tangen','Competa','GranVuelta') {
    .\Streaming\Test-Streaming.ps1 -Output $app -Work $work -Scenario $scenario -Python (Get-Command python).Source
}
~~~

5. Gjennomgå endringene i [privat administrasjon](../DRIV-UE-Kilde/Cloud/README.md). Test tilgang med fiktive identiteter. Følg deretter [utgivelsesveiledningen](../DRIV-UE-Kilde/Update/README.md) for separat godkjenning, signering og overføring til beta og senere stabil kanal. Behold gamle objekter og forrige fungerende bygg. En Git-commit distribuerer ingen spillfiler.

## Kontroller i Windows-prøven

Målt i Unreal med manuell effekt, egne testprofiler, 1 440 × 810 og lokal HTTP. MB betyr én million byte og omfatter kun overførte ruteobjekter. Tid til 3 m inkluderer automatisert menybruk. Fysikksimuleringen ble akselerert. Varme og korte tester stopper etter første del av turen.

| Prøve | Før start | Under tur | Til 3 m | Resultat |
| --- | ---: | ---: | ---: | --- |
| Gåsbu med to drag | 47,99 MB | 13,39 MB | 31,62 s | 16 av 16 områder, 45,97 km, 807 hm, retur til Vikingskipet |
| Samme rute ved ny start | 0 | 0 | 17,43 s | Lokalt gjenbruk |
| Brudd etter start | 47,99 MB | 3,38 MB | 21,45 s | 14 forenklede terrengfelt, pause, ny tilkobling |
| Begrenset til 512 KiB/s etter start | 47,99 MB | 3,38 MB | 36,20 s | 5 nye forespørsler |
| Last ned hele Gåsbu | 61,38 MB | 0 | 34,61 s | Permanent lagret |
| Etter omstart uten server | 0 | 0 | 25,51 s | Hele runden med retur |
| Nerja og Frigiliana | 36,45 MB | 1,96 MB | 25,83 s | Alle 12 områder og overgang til ny runde |

- Installatøren var 508 314 112 byte. Spillets 117 filer utgjorde 623 067 141 byte. Startkartet var 28 781 byte. Førstegangstesten med profil nådde turstart ved 17,64 s og åpnet den lagrede turen etter omstart.
- På Gåsbu med to drag brukte spillprosessen opptil 2 307,6 MiB. Av 3 010 målte bilder tok 127 over 50 ms. Maksimum var 657 ms. Testen tar skjermbilder og kjører mange fysikksteg per bilde. Det trengs en vanlig sanntidstest for å skille lasting fra andre årsaker til rykk.
- Alle 19 ruter ble pakket og verifisert. Fem ble startet med strømming. Normaltesten sjekket at de komplette terrengfilene var fraværende og målte 15 HTTP-forespørsler etter første tråkk. Kontroller også result.json, http.json og render.tsv i hver privat testmappe.
- Tryvann ble kjørt ved 350 W opp og ned forbi landemerkene. Kongsveien, fem Gåsbu-drag, Ghost, pause, gjenoppretting, øktbygger, treningsmaler, ERG/SIM, FIT, dagbok og gruppefunksjon ble testet med simulert utstyr. 24 frittstående C++-tester besto med MSVC.
- Oppgradering fra 0.4.0.0 til 0.4.1.0 ble bekreftet i en separat prøveinstallasjon. Feil signatur, avbrudd, ugyldig innhold, lite plass, aktivt spill og tilbakeføring ble kontrollert i isolerte tester. Grunninstallasjonen er 0.4.0.0.
- Lokal profil og skylagring ble prøvd med to fiktive identiteter og to simulerte enheter. Ingen data fra en virkelig spiller ble brukt i testene. E-postinnlogging, migrasjonen og serverreglene i en virkelig Supabase-instans gjenstår. Det samme gjelder test på ren Windows-maskin, fysisk rulle og styre, ekstern kapasitet og Windows-utgiversignatur. Bruk egne produksjonsnøkler før eventuell deling.

Ved feil på en senere versjon kan du starte DRIV-Unreal.exe med --rollback etter at turen er avsluttet. Ved behov for å gå helt tilbake til utgaven før oppdatering 4 på den opprinnelige PC-en, lukk spillet og kopier de opprinnelige DRIV-Unreal.exe, Start-DRIV.cmd, Start-Fellestur.cmd og DRIV-Setup.exe fra DRIV-Reserve\ForU4 til spillmappen. Behold den tidligere spillmappen og profilene.
