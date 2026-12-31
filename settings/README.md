# Nettadresser og offentlige nedlastinger

Rediger [site.json](site.json) i en egen gren. For et vanlig domenebytte endrer du bare `website`. Bruk den godkjente HTTPS-adressen uten skråstrek til slutt. Kjør fra roten av DRIV.

~~~sh
node scripts/site-urls.mjs --write
git diff
node scripts/check.mjs
~~~

Sjekk inn innstillingene og endringene i Windows-kilde og dokumentasjon i samme PR. Uten `--write` sjekker skriptet bare om filene stemmer. GitHub kjører kontrollen via `scripts/check.mjs`. Nettadressene bygges inn i Windows-programmene, så spilleren trenger ingen konfigurasjonsfil eller Node. Oppdateringen krever et nytt Windows-bygg. Den endrer ingen installerte klienter, GitHub-utgivelser, DNS-poster eller Lovable-innstillinger.

| Innstilling | Bruk |
| --- | --- |
| `website` | Forside, kontoknapp i Windows, nettspill, nedlastingskontroll og normalt også Windows-innlogging |
| `paths` | Stier for konto, nettspill, kontroller og innløsing av Windows-kode. Endre bare sammen med nettstedets ruter. |
| `claimOrigin` | Valgfritt separat HTTPS-opphav for Windows-koder. Utelat feltet når API-et ligger på samme adresse som nettstedet. Bruk bare en kontrollert tjeneste som støtter samme API. Ingen automatisk videresending eller forsøk mot andre verter. |
| `downloads` | Offentlige Mac- og Windows-tagger, filstørrelser og SHA-256. Oppdater fra verifiserte utgivelser. Kontroller versjonstekst og krav manuelt ved ny utgave. Hold lokale Brostein-piloter utenfor. |

## Nye felles innstillinger

Legg nye offentlige verdier på øverste nivå i `settings/site.json`. Bruk prefikset `brostein_`, små bokstaver, tall og understrek. Et eksempel er `"brostein_route_preview_seconds": 30`. Gi hver verdi et navn som forklarer hva den styrer og hvilken enhet den bruker.

Koble verdien til funksjonen eller byggeskriptet som skal bruke den, og test det i samme PR. Adressegeneratoren lar disse feltene stå urørt. Den gjør dem ikke automatisk tilgjengelige i spillet. Behold eksisterende feltnavn og lagringsnøkler. Legg aldri inn hemmeligheter eller spillerdata.

## Før hvert av de to byttene

1. Avklar den neste adressen i Lovable. Vent med `brostein.cc` til domenet faktisk er koblet til. Kontroller HTTPS, konto, e-postretur til kontosiden, nettspill og nedlastinger. Sjekk også tillatte returadresser for innlogging og eventuell `DRIV_WEB_ORIGIN` på den separate serveren.
2. Bekreft at den gamle adressen fortsatt kontrolleres av utgiver. Gamle Windows-bygg sender POST direkte til den gamle adressen og følger ikke HTTP-videresending. Behold det gamle endepunktet med samme svar, eller oppdater klientene før flytting. Ikke send koder til en adresse som er frigitt. Prøv gammel og ny klient med testkonto før byttet.
3. Avklar eksport eller flytting av lokal nettspillhistorikk før det gamle opphavet tas ned. Nettleserlagring følger opphavet. Test to syntetiske profiler og gjest ved hvert bytte. Ikke be spillere tømme nettleserdata.
4. Kontroller den separate [nettstedskoden](https://github.com/allandj98/driv-allan), inkludert README og forhåndsvisningslenker. Der bruker konto og spillramme allerede nettleserens aktive opphav. Kontroller den publiserte versjonen separat. Kjør `python Downloads/verify_site.py` når den aktuelle utgaven skal sjekkes mot nettet.
5. Behold tidligere adresse og bygg til prøvene består. Ved tilbakeføring gjenoppretter du tidligere innstillinger, kjører generatoren og tester igjen. En Git-endring alene reverserer ikke hosting eller DNS.

## Verdier som skal være stabile

`ProfileScope` i Windows-tjenesten og skyklienten er en fast lagrings-ID for huskede profiler. Den historiske URL-teksten må beholdes uendret selv etter domenebytte. Den brukes ikke til nettverk. Testen av en eldre profil bruker bare syntetiske data.

Mac-innlogging bruker en separat Lovable Cloud-tjeneste. Windows-skyklienten har egen `cloud.json`. Et nytt offentlig domenenavn endrer ingen av disse. Hold nøkler, tokens, lokale filstier og spilleropplysninger utenfor denne mappen. Publiseringsjobber beholder sine egne utgivelsesmål.

### Kontroll av installerte Windows-utgaver

Behold `driv-allan.lovable.app` på samme prosjekt. La både `/konto` og `/api/driv/claim` svare direkte også når en ny adresse legges til. Ikke frigi vertsnavnet eller gjør en annen adresse til automatisk omdirigeringsmål. Hvis dette ikke kan garanteres, utsett flyttingen til alle eldre klienter er erstattet.

Kjør `node scripts/check-legacy-login.mjs` før og etter hver endring. Den bruker den faste adressen fra installerte klienter, sjekker kontosiden og sender tom JSON uten kode. Stopp ved feil. En grønn kontroll viser bare at siden og avvisning av ugyldige forespørsler virker.

Før bytte må en tester på Windows åpne kontoknappen fra en tidligere installert utgave, logge inn med testkonto, koble til med ny engangskode og gjenåpne samme profil med en tidligere testtur etter omstart. Gjenta med kode fra ny adresse mot gammel klient og med nytt bygg. Bruk samme kontotjeneste. Ikke logg kode eller profil-ID. Ved avvik gjenopprettes direkte tilgang på gammel adresse før flere koder brukes.
