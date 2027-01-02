# Fra endring til utgivelse

Bruk denne sjekklisten for klienten som skal deles. Noter resultatene i utgivelsens pull request. En sammenslåing til `main` publiserer ikke spillet.

## Før bygging

- [ ] Avklar med Allan hva som skal være med, hvilken klient det gjelder, og hva som skal fungere som før. Avtal versjonsnummer og hvem som deler utgaven.
- [ ] Flytt bare de aktuelle punktene fra «Ikke utgitt» i [endringsloggen](../CHANGELOG.md) til avtalt versjon og klient. Oppgi dato ved publisering. Oppdater versjonshenvisninger som gjelder denne utgaven.
- [ ] Bruk en ren utsjekking. Noter resultatet av `git rev-parse HEAD` og kontroller `git status -sb`. Sjekk at GitHub-testene dekker koden som skal leveres. Kjør [hurtigtestene](../README.md#hurtigtester) og relevante klienttester på nytt etter siste kodeendring.

## Prøv det spilleren får

| Klient | Kontroller |
| --- | --- |
| Mac | Kjør [kontrollen av signert DMG](Bytte-Mac.md) på den faktiske utgivelsesfilen. Før en egen prøve av installasjon, tur og oppdatering på ren Mac. |
| Windows | Følg [bygging og pakketest](Windows.md) med ny arbeidsmappe. Installer på ren test-PC. Prøv gjest, to simulerte profiler, manuell watt, pause, lagring og gjenoppretting fra kontrollpunkt. Sjekk at en kopi av en eldre testprofil beholder historikken. Prøv fysisk rulle ved sensorendringer. |
| Nett | Kjør [Chrome-testen](Utvikling.md#nettlesertest). Prøv den ferdige HTML-filen på samme testadresse som forrige versjon i en egen nettleserprofil. Sjekk gammel dagbok, to faner og nytt lagringsforsøk. |
| Begge | Bruk kun testdata. Stopp ved datatap, profilblanding eller feil som hindrer turstart. Beskriv øvrige avvik og avklar dem før deling. Skill mellom simulert, fysisk testet og ikke testet. |

## Deling og tilbakeføring

- [ ] Noter klient, versjon, commit, testmiljø, testresultater, åpne feil og ansvarlig. Beregn SHA-256 av den ferdige filen med `Get-FileHash -Algorithm SHA256 -LiteralPath <filsti>` i PowerShell. Oppgi om Windows-installasjonen er signert.
- [ ] Behold forrige fungerende pakke og kontrollsum. Kontroller innhold, kreditering og fravær av nøkler, spillerdata og testlogger. For nett deles bare spillfilen.
- [ ] Etter godkjenning kan den som publiserer merke den testede commit-en med en annotert Git-tagg. Foreslått mønster er `windows-vX.Y.Z` eller `web-vX.Y.Z`. Ikke flytt en publisert tagg. Kontroller nedlastingen mot kontrollsummen og prøv turstart.
- [ ] Ved alvorlig feil, stopp deling. Test forrige pakke mot en kopi av testdata fra den nye utgaven før tilbakeføring. Hvis lagringen er inkompatibel, behold dataene og lag en rettelse. Ikke be spillere slette profilen eller nettleserdata.

## Vedlikehold av GitHub Actions

Bruk full commit-ID i `uses` slik at en flytting av en versjonstagg ikke endrer neste bygg. Det krever egne oppdateringer. Dependabot er konfigurert i `.github/dependabot.yml` for månedlig kontroll av `github-actions` fra prosjektroten. Kontroller forslagene i en PR og behold minst mulige rettigheter.

Ved gjennomgangen i #46 samsvarte de låste ID-ene med taggene i de offisielle Git-repoene under `github.com/actions`. Det gjaldt checkout v7.0.1, setup-node v7.2.0, setup-python v7.1.0, upload-artifact v7.0.2 og download-artifact v8.0.2. Ved ny versjon kan du sammenligne referanser slik, med riktig repo og tagg.

~~~sh
git ls-remote --tags https://github.com/actions/checkout.git 'refs/tags/v7.0.1' 'refs/tags/v7.0.1^{}'
~~~

For en annotert tagg bruker du commit-ID-en fra linjen med `^{}`. Se gjennom endringene, oppdater versjonskommentaren og kjør PR-testene før fletting. Publiseringsjobber skal fortsatt bare kjøre ved en planlagt utgivelse.

## Forslag til Windows-prøve før automatisering (#38 og #40)

Start med ett manuelt utløst testbygg fra en gjennomgått commit. Avklar først utgiver, distribusjonskanal, versjon, tagg og hvem som godkjenner delingen med Allan. Ingen av forslagene under aktiverer en byggemaskin, krever kjøp eller endrer grenbeskyttelsen.

### Hva må være grønt?

Prøv først dagens PR-tester på de neste utgavene. Registrer ventetid og feil som skyldes testmiljøet. Foreslå Node, Python, nettleser og Windows-tjeneste som felles krav når de kjører stabilt. Krev C++-testen for endringer som påvirker spillet. Sjekk at jobben faktisk starter for de aktuelle filene før den blir obligatorisk. En betinget jobb som aldri starter kan ellers stanse en dokumentasjonsendring. Behold [pakket Windows-test](Windows.md) separat før deling. CI alene dekker ikke grafikk, installasjon eller fysisk rulle.

### Første byggemaskin

- Bruk en isolert Windows-maskin med tilgang til riktig motor, Visual Studio, SDK og nødvendige prosjektressurser. Bekreft rett til å bruke motor og ressurser på maskinen og til å distribuere innholdet i den ferdige pakken. Ikke legg innholdet i byggeloggen.
- Kjør bare godkjent commit på denne maskinen. Hold PR-kode og publiseringsrettigheter adskilt. Gi byggeren lesetilgang til kilde og skrivetilgang til et privat område for testpakker. Rydd arbeidsmappen mellom bygg. Signeringsnøkkelen skal ikke finnes på byggeren.
- Logg minutter for fullbygg og ombygging, toppminne, diskbehov med tom og varm buffer, størrelse, overføring og tid brukt på feilretting. Test GPU og fysisk rulle på en egen test-PC.
- Beregn månedskostnad som maskinleie eller avskrivning pluss strøm, betalte byggeminutter, lagring, trafikk, vedlikeholdstid og signering. For lagring bruker du pakkestørrelse ganger antall samtidige kopier. Unngå å telle maskintid to ganger. Sammenlign med manuell bygging ved samme antall utgivelser. Windows-målinger, antall bygg og priser mangler. Vent med innkjøp til disse er kjent.

### Fra signering til kontroll på ren PC

1. Utgiver godkjenner juridisk utgivernavn og forventet sertifikat via en separat, betrodd kanal. Utpek ansvarlige for tilgang, fornyelse og sperring. Begrens signering til godkjente filer og loggfør commit og kontrollsummer. Bruk beskyttet nøkkellager. Ingen nøkkel, passord eller sertifikatpakke i Git eller byggeartefakter.
2. Signeringsansvarlig kontrollerer innholdet, signerer egne distribuerte programmer før pakking og signerer deretter installasjonsfilen med tidsstempel. Ved manglende tidsstempel stoppes deling. Beregn SHA-256 etter siste signering.
3. En annen tester laster ned den endelige filen på en ren Windows-PC. Les signaturen før filen kjøres. Bruk faktisk filsti i PowerShell.

~~~powershell
$fil = Read-Host 'Sti til den nedlastede installasjonsfilen'
$signatur = Get-AuthenticodeSignature -LiteralPath $fil
if ($signatur.Status -ne 'Valid' -or -not $signatur.TimeStamperCertificate) {
    throw 'Stopp. Kontroller signatur og tidsstempel.'
}
$signatur.SignerCertificate.Subject
$signatur.SignerCertificate.Thumbprint
(Get-FileHash -Algorithm SHA256 -LiteralPath $fil).Hash
~~~

4. Sammenlign utgiver, sertifikat og SHA-256 med den godkjente utgaven. Stopp ved avvik. Kontroller tidsstempelet i signaturdetaljene. Prøv installasjon, oppgradering med en kopi av en eldre syntetisk profil og tilbakeføring. Registrer versjon, hash, utgiver, signaturstatus, tidsstempel og testutfall. Hold private opplysninger utenfor rapporten.

Windows-prøven og kontroll av en signert nedlasting gjenstår.
