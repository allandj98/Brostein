# Sikkerhet og personvern i DRIV

Gjennomgangen i [#34](https://github.com/allandj98/DRIV/issues/34) gjelder [kildekoden ved 784db11](https://github.com/allandj98/DRIV/tree/784db11) etter Windows-beta 0.2.3. Før bredere distribusjon bør teamet først avklare **hva som slettes når en spiller fjerner kontoen**, og **hvem som signerer Windows-pakken**.

Oppfølgingen ligger i [fase 2](https://github.com/allandj98/DRIV/milestone/1). Vent med endringer i spillkoden til Allan har svart. Bruk bare syntetiske testdata. Ikke legg inn legitimasjon, enhets-ID-er, ekte turfiler eller usladdede logger i saker og pull requests.

## Beslutninger vi trenger fra Allan

1. Skal spilleren kunne slette enkeltturer, hele historikken og profilen hver for seg? Hva skal skje på andre enheter og i sikkerhetskopier?
2. Skal treningsdata forbli lokale eller følge kontoen mellom enheter?
3. Hvilken informasjon får spilleren på nettstedet i dag, og hvem besvarer spørsmål om egne data?
4. Hvem skal gi ut Windows-spillet, og hvordan skal spillerne motta det?

## Prioriterte funn

Prioritet bygger på mulig konsekvens og hvor ofte situasjonen kan oppstå. Sannsynligheten er en kvalitativ vurdering. Gjennomgangen påviste ingen hendelse med bekreftet datatap eller uautorisert tilgang.

| Funn | Observasjon og vurdering | Neste steg |
| --- | --- | --- |
| 1 · P1 · [#39](https://github.com/allandj98/DRIV/issues/39) | Utlogging beholder den lokale dagboken. Kontosummer har ingen synlig utløpsfrist i serverkoden. Ved kontofjerning kan kopier bli liggende. | Avtal sletting per lagringssted og test med to profiler. |
| 2 · P1 · [#40](https://github.com/allandj98/DRIV/issues/40) | Byggeskriptet rapporterer usignert installasjonsfil. Dette gjelder hver pakke fra dette steget. Eventuell senere signering er ukjent. | Avklar utgiver og verifiser signaturen på endelig nedlasting sammen med [#38](https://github.com/allandj98/DRIV/issues/38). |
| 3 · P2 · [#41](https://github.com/allandj98/DRIV/issues/41) | Dagboken kan inneholde puls, vekt og fritekst. Delte Windows-brukere kan gi flere personer tilgang til samme lokale data. | Vurder dataminimering, oppbevaring, tilgang og gjenoppretting før valg av kryptering. |
| 4 · P2 · [#42](https://github.com/allandj98/DRIV/issues/42) | Nettprofilen blir liggende mellom besøk i samme nettleser. Grensen på 50 turer gir ingen tidsfrist. | Avklar sletting per profil og test med flere faner. |
| 5 · P2 · [#43](https://github.com/allandj98/DRIV/issues/43) | Normal avslutning rydder midlertidige øktfiler. Etter tvungen stopp kan gjestedata og menytilstand bli liggende. | Se avbruddstesten nedenfor og kontroller den pakkede menyen i #33. |
| 6 · P2 · [#44](https://github.com/allandj98/DRIV/issues/44) | Ved FIT-eksport lagres en separat kopi. På en delt PC kan den bli liggende etter gjestens utlogging. | Forklar dette ved eksport og kontroller oppførselen på Windows. |
| 7 · P2 · [#45](https://github.com/allandj98/DRIV/issues/45) | Opplysningene i repoet er spredt. Vi vet ikke hva nettstedet forteller spilleren. | Sammenhold eksisterende informasjon med faktisk drift og avklar ansvar før publisering. |
| 8 · P3 · [#46](https://github.com/allandj98/DRIV/issues/46) | GitHub Actions bruker versjonstagger som kan endre innhold mellom kjøringer. | Vurder låsing til verifiserte commit-ID-er og test oppdateringsrutinen. |
| 9 · P3 · [#47](https://github.com/allandj98/DRIV/issues/47) | Ved deling av konsollutskrifter eller testlogger kan enhetsnavn og lokale filstier følge med. | Avtal hva som skal utelates, og kontroller delbare rapporter med syntetiske data. |

## Hvor data finnes og hvor lenge de beholdes

### Windows i standalone-modus

[Innloggingen](../DRIV-UE-Kilde/Service/Standalone.cs) sender en kode over HTTPS til en separat kontotjeneste og mottar profil-ID og kallenavn. Når spilleren velger å huske profilen, beskytter Windows profilidentiteten med DPAPI for gjeldende Windows-bruker. Utlogging fjerner den huskede identiteten. Den lokale profilmappen beholdes. Vi fant ingen opplasting av dagboken i denne innloggingsflyten. Se [Microsofts beskrivelse av DPAPI](https://learn.microsoft.com/en-us/windows/desktop/api/dpapi/nf-dpapi-cryptprotectdata).

| Data | Lagring og opprydding |
| --- | --- |
| Profil og trening | [Dagbokarkivet](../DRIV-Start/DagbokLager.cs) lagrer blant annet dato, rute, distanse, varighet, høydemeter, vekt og sykkel. [Måleserien](../DRIV-Beta/Source/DrivOslo/DrivRideStream.h) kan inneholde watt, tråkkfrekvens og puls. [Statistikktjenesten](../DRIV-UE-Kilde/Service/Stats.cs) lagrer også opplevd anstrengelse og notater. Ingen automatisk tidsfrist eller samlet sletting fra klienten er påvist. |
| Gjestedata | Tjenesten forsøker å fjerne merkede gjestemapper ved utlogging og avslutning. Den prøver igjen ved neste klargjøring av profilområdet. |
| FIT-eksport | [Eksporten](../DRIV-Start/Fit.cs) kan inneholde puls og andre målinger. Windows-tjenesten lagrer filen i Nedlastinger. Brukeren må selv fjerne eksporterte kopier. |
| Midlertidige data | [Menyen](../DRIV-UE-Kilde/Hub/HubUI.inl) og [tjenesten](../DRIV-UE-Kilde/Service/Backend.cs) utveksler kommandoer og tilstand lokalt. Tjenesten rydder ved normal avslutning under bestemte vilkår. Testlogger følger en egen rutine. |

### Nettspill

[Nettklienten](../Web/DRIV-Nett.html) starter uten profil når HTML-filen åpnes direkte. Uten profil skriver den ikke til profillageret. Ved innbygging godtar den initialisering fra foreldrevinduet på samme opphav. En profil har egen nøkkel i nettleseren med vekt, wattvalg, sykkel, underlag og inntil 50 turer med dato, rute, tid, distanse, stigning og gjennomsnittseffekt. Vi fant ikke puls i denne turposten.

Ved fullført lagring kan foreldrevinduet få en tilfeldig tur-ID, meter og sekunder. Videre bruk på nettstedet er ukjent. [Nettleserlagringen](https://developer.mozilla.org/en-US/docs/Web/API/Window/localStorage) kan overleve omstart. Sletting av nettsteddata i nettleseren kan berøre flere profiler på samme opphav. Vi fant ingen egen funksjon for å slette én profils historikk.

### Separat server for fellesturer

Fellesturer er deaktivert i Windows 0.2.3. Følgende gjelder [den separate serveren](../Online/server/README.md) dersom funksjonene tas i bruk.

- [Påmeldinger](../Online/server/rides.mjs) har navn og turspesifikk identifikator i SQLite. Avmelding fjerner deltakerens rad. Avlysning eller opprydding seks timer etter turstart fjerner turen og tilhørende påmeldinger. [Serveren](../Online/server/server.mjs) rydder ved oppstart og hvert 30. sekund.
- Posisjon, retning, fart, tråkkfrekvens og watt deles med andre deltakere i rommet. Aktive målinger holdes i minnet. Etter seks sekunder uten signal fjernes rytteren ved neste opprydding. I åpne rom frigjøres plassen etter 90 sekunders inaktivitet ved opprydding. Posisjonsmeldingen har ikke puls.
- Kontosummer for antall turer, meter og sekunder ligger separat under en avledet konto-ID. Sletting av et arrangement fjerner ikke disse summene. Rutiner for sletting ved kontofjerning og for sikkerhetskopier må bekreftes med driftsansvarlig.
- [Tilgangskoden](../Online/server/access.mjs) skiller mellom gjest og kontotilgang. I kontomodus har enhetsøkter en frist på 75 minutter, eldre koblinger 12 timer og engangskoder tre minutter. Disse fristene gjelder denne serveren. Den eksterne Windows-kontotjenestens regler må avklares separat.

## Logger, avhengigheter og distribusjon

[Sensorbroen](../DRIV-Beta/Bridge/kickr.py) kan skrive enhetsnavn til konsollen. Windows-tjenesten skriver detaljert feildiagnostikk i testmodus. Lagringstid hos drift og eventuell mottaker av supportlogger er ukjent.

[Arbeidsflytene](../.github/workflows) har lesetilgang til innhold. [Dependabot](../.github/dependabot.yml) er satt opp månedlig for Actions og Python. Direkte versjoner er angitt for [Bleak](../DRIV-Beta/Bridge/requirements.txt), [Playwright](../Web/requirements.txt) og [NumPy](../DRIV-Beta/requirements.txt). Dette er en konfigurasjonsgjennomgang. Alle indirekte avhengigheter er ikke kontrollert mot sårbarhetsregistre.

[Installasjonsbygget](../DRIV-UE-Kilde/Installer/Build.ps1) beregner SHA-256 og oppgir at filen er usignert. Kontrollsummen alene identifiserer ikke utgiveren. Se [Microsofts veiledning for verifisering av signatur](https://learn.microsoft.com/en-us/windows/desktop/SecCrypto/using-signtool-to-verify-a-file-signature).

## Grunnlag og begrensninger

Kildegjennomgangen er supplert med lokale tester på Node 26 og simulert sensorbro på Python 3.11 og 3.14. [Windows-testen](../DRIV-UE-Kilde/Service/Test-Standalone.ps1) dekker blant annet profilskille, utlogging, gjesteopprydding og FIT med simulerte data. Testen bruker en egen eksportmappe.

**Windows ved avbrudd (#43)**

- Ved normal avslutning skal gjestemappen forsvinne. Testen kontrollerer også at begge FIT-eksportene er uendret (#44).
- Mens gjesten er aktiv skal en annen prosess få delingsfeil på profillåsen. Tjenesten må ha denne låsen før den kan rydde gjestemapper.
- Ved tvungen stopp av testtjenesten overlever den merkede gjestemappen med et syntetisk kontrollpunkt. Den fjernes ved neste vellykkede opprydding under lås. Umerkede mapper, lagret profil og profilens eget kontrollpunkt skal være uendret. Gjenoppretting testes separat.
- En midlertidig menykopi kan også bli liggende etter avbrudd. Testverktøyet fjerner selv kopien ved omstart. Dette dokumenterer ingen automatisk utløpsfrist i spillet. Kontroller meny og tjeneste hver for seg i pakket Windows-klient under #33.

Produksjon, eksternt nettsted, faktiske tilgangsregler hos kontoleverandøren, sikkerhetskopier og distribuert installasjonsfil er ikke undersøkt. Pakket spill og fysisk rulle gjenstår i [#33](https://github.com/allandj98/DRIV/issues/33). Rapporten er en teknisk vurdering og gir ingen juridisk konklusjon.

## Forslag til test før vi tilbyr sletting

Dette er et forslag til Allan. Ingen sletting er innført. Avtal først om spilleren kan fjerne enkeltturer, historikk, profil og konto hver for seg. For hvert valg må utgiver angi hvilke kopier som omfattes, hvem som utfører slettingen, frist for aktive data og når siste sikkerhetskopi utløper.

Bruk en isolert Windows-bruker, en ny nettleserprofil og en lokal testtjeneste. Opprett profil A og B med ulike turer og innstillinger. Lagre en kontrollsum av Bs turer og ta en testkopi før hvert forsøk. Bruk aldri produksjonskontoer. Avbryt ved endringer i feil profil.

| Sak | Forsøk og godkjenningskrav |
| --- | --- |
| #39 | Logg A ut og inn. Dagboken skal være intakt. Prøv deretter hver avtalt slettehandling separat. Åpne på nytt, koble til en tidligere frakoblet testklient og prøv gjenoppretting fra testkopi i et eget miljø. Kontroller lokale turer og kontosummer hver for seg. Slettede data skal ikke dukke opp igjen ved synkronisering. Sammenlign B med kontrollsummen. |
| #41 | Åpne en kopi av en eldre profil. Kontroller antall turer, måleserier og notater før og etter eventuell migrering. Prøv delt Windows-bruker, separat bruker og gjenoppretting uten opprinnelig nøkkel. Behold originalen ved feil. Avklar om puls, vekt og notater trengs, hvor lenge og hvem som kan gjenopprette dem. |
| #42 | Åpne A i to faner. La den ene ha en uferdig lagring. Avbryt sletting i den andre og sjekk at alt er bevart. Bekreft deretter sletting og gjenta lagringen fra den gamle fanen. Åpne begge på nytt. Kontroller at gamle turer er borte og at en ny tur kan lagres én gang. Sjekk B, gjest og innstillinger separat. |
| #43 | Avbryt meny og tjeneste hver for seg før og etter et kontrollpunkt. Start på nytt og prøv å hente turen. Sammenlign midlertidige filer med en normal avslutning. Bevar aktive økter og gjenopprettbare turer. Registrer bare filtype og antall. |
| #44 | Eksporter en syntetisk gjestetur med puls til Nedlastinger. Noter kontrollsummen. Logg ut og start på nytt. Sjekk at gjestedagboken er borte og at eksporten er uendret. Prøv også avbrutt eksport og to like filnavn. |

### Forslag til spillertekst

For #42 forutsetter teksten at innstillingene beholdes og at sletting bare gjelder denne nettleseren.

> Slett alle turene til denne profilen i denne nettleseren? Innstillingene dine og andre profiler blir beholdt. Du kan ikke angre.

Vis profilnavn ved bekreftelsen. Bruk knappene «Avbryt» og «Slett turene».

For #44 bør gjesten se dette før eksport fra Windows.

> FIT-filen lagres i Nedlastinger og kan inneholde pulsdata. Den blir liggende etter at du logger ut. På en delt PC bør du flytte eller slette filen etter bruk.

Før publisering i #45 må utgiver sammenligne teksten med nettstedet, faktisk drift, leverandører og rutinene for sikkerhetskopier. Oppgi kontaktpunkt og avklar behov for juridisk gjennomgang. Bruk dokumentasjonen ovenfor som grunnlag for Windows og nett. Kartlegg Mac separat før offentlig nedlasting.

## Fra testlogg til supportsak (#47)

Bruk en egen testbruker og syntetiske profiler. Gi bare testeren tilgang til den lokale testmappen. En supportsak skal beskrive hva spilleren gjorde, hva som skjedde, klientversjon, rute og om signalet var simulert. Gjenskap feilen med testdata før deling.

| Kilde | Behandling |
| --- | --- |
| [Windows-tjenesten](../DRIV-UE-Kilde/Service/Backend.cs) | Testmodus kan skrive `service-error.txt`, `actions.log` og `ports.txt`. Hold disse lokale. En feilmelding i vanlig spill er ikke en tillatelse til å dele menyens tilstandsfil. |
| Sensorbro og Unreal | Konsoll, krasjrapporter og skjermbilder kan vise enhetsnavn, identifikatorer, målinger og lokale stier. Beskriv heller signaltype, tap og gjenoppkobling. Ikke kopier råutskriften. |
| [Windows-målinger](Ytelse.md#del-bare-måltall) | Bruk `--share` på den isolerte serien. Les gjennom kun den ferdige tabellen. Ved feil blir det ingen delbar rapport. Ikke videresend standardfeil eller lokal konfigurasjon. |

Ta aldri med navn, e-post, koder, tokens, kontonøkler, lokale stier, enhets-ID-er, fritekst fra dagboken eller rå turdata. Ikke last opp testmappen som CI-vedlegg. Fjern testkopiene når gjennomgangen er ferdig, også etter en avbrutt prøve. Avgrens oppryddingen til den egne testmappen. Bevar kontrollpunkter, eksport, gjeldende økter og andre profiler. Lagring hos ekstern support må avklares separat i #45.

Kjør `python -m unittest discover -s scripts -p test_ride_report.py` fra roten. Den syntetiske serien skal vise markørene i lokal konfigurasjon og utelate dem fra delt tekst. En ugyldig serie skal heller ikke vise testens mappenavn i feilen. Prøven gjelder rapportverktøyet. Den filtrerer ikke andre filer.
