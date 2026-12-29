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
| 5 · P2 · [#43](https://github.com/allandj98/DRIV/issues/43) | Normal avslutning rydder midlertidige øktfiler. Om data blir igjen etter krasj er uavklart. | Test avbrudd i isolert miljø. Beskytt kontrollpunktene som trengs for å redde turer. |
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

Kildegjennomgangen er supplert med lokale tester på Node 24 og 26 og simulert sensorbro på Python 3.11 og 3.14. [Windows-testen](../DRIV-UE-Kilde/Service/Test-Standalone.ps1) dekker blant annet profilskille, utlogging, gjesteopprydding og FIT med simulerte data. Testen bruker en egen eksportmappe.

Produksjon, eksternt nettsted, faktiske tilgangsregler hos kontoleverandøren, sikkerhetskopier og distribuert installasjonsfil er ikke undersøkt. Pakket spill og fysisk rulle gjenstår i [#33](https://github.com/allandj98/DRIV/issues/33). Rapporten er en teknisk vurdering og gir ingen juridisk konklusjon.
