# Gjennomgang av instrukser etter fase 1

Grunnlaget er [hovedgrenen ved a46a93e](https://github.com/allandj98/DRIV/tree/a46a93e), [AGENTS.md](../AGENTS.md), [README](../README.md), [PR-malen](../.github/pull_request_template.md) og oppgaveteksten i [PR #22](https://github.com/allandj98/DRIV/pull/22). Vurderingen gjelder delte instrukser. Lokale samtaler og arbeid som ikke er delt, er ukjent.

| Prioritet | Funn | Tiltak |
| --- | --- | --- |
| Høy | En ren arbeidsmappe sier lite om andre utvikleres arbeid. Oppdraget i #22 nevner 3D-grener som kan finnes bare lokalt. | Sjekk delte grener og åpne PR-er. Spør om overlapp ved større oppgaver. Oppgi manglende grunnlag før integrasjon. |
| Høy | README beskriver dagens nettspill som én HTML-fil. #22 beskriver et mulig bygg med flere filer og en spillbar lenke. | Identifiser faktisk inngang og leveranse per oppgave. Kontroller en eventuell spillelenke i nettleser før den rapporteres. Behold dagens instruks for enkeltfilen så lenge den gjelder. |
| Middels | AGENTS.md beskriver klientene, men manglet direkte henvisning til Chrome-testen og sammenligningen av de tre verdenene. | Knytt testene til relevante endringer. Oppgi hvilke klienter som faktisk ble kjørt i PR-en. |
| Middels | README hadde bare et eksempel på analyse. Et stort oppdrag kan blande vurdering, implementering og publisering. | Bruk [oppgavemalene](Oppgaver.md) og beskriv én spillerhandling som kan prøves først. |

## Etterprøving

- **Gjennomgang**. En forespørsel om hvorfor dagboken viser feil navn skal kunne besvares med funn og teststeg uten filendringer.
- **Nettspill**. Ved endring av lagring må turen kunne åpnes igjen. Oppgi nettleser og skjermstørrelse. En Chrome-test på Mac dokumenterer ikke Safari eller Windows.
- **Delt turkode**. Kontroller de tre kopiene og byggeskriptene. Skill frittstående tester fra prøving i pakket spill.
- **Større grafikkoppdrag**. Bekreft hvilken utgave som finnes før du starter. Hvis en annen utvikler har motoren lokalt, avtal en selvstendig deloppgave som kan integreres senere.

Dette er en dokumentgjennomgang. Prøv malene i neste større oppgave og juster dem dersom Allan mangler informasjon for å vurdere resultatet.
