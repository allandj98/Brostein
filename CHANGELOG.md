# Endringslogg for Brostein

[Utgivelsesrutinen](docs/Utgivelse.md) beskriver hvordan vi kontrollerer en versjon før den deles. Endringer i kildekoden kan komme før den nedlastbare utgaven.

## Ikke utgitt

### [Lukket beta 0.5.0](docs/Lukket-beta-050.md)

- Windows får installasjon med og uten separat spillnedlasting, signert filkontroll, gjenopptakelse og reparasjon. Utvikling, beta og stabil utgave har separate oppdateringskanaler.
- Velg egen wattmåler, kadens, puls, kontrollerbar rulle og girkontroller. Manuell watt er en test og gir ingen offisiell rekord.
- Private Windows-rom støtter invitasjon, felles start, syklister på delte veistrekninger og lokal fortsettelse ved nettbrudd.
- Windows beholder den gjennomsiktige visningen og lykta fra 0.4.9.4. Minikartet starter avslått. Du kan velge automatisk grafikk.
- Den pakkede Mac-klienten kan bygges med alle 67 rutevalg. Velg land og område, lagre kart uten nett og begrens lagringsplassen. På Mac kan du koble til eget pulsbelte og egen kadenssensor.
- GitHub tester Windows-komponentene, private rom, Swift-klienten og rutene. Ferdige spillpakker må også prøves på hver plattform.

### Windows

- Spillet kan hente tilbake en avbrutt tur når bare kontrollpunktet er igjen. Hvis én tur gir feil, fortsetter gjenopprettingen med de andre. [#18](https://github.com/allandj98/DRIV/pull/18)
- Når menyen har for mange kommandoer på vent, får du beskjed om å prøve igjen. Turstart og retur til menyen har reservert plass i køen. [#20](https://github.com/allandj98/DRIV/pull/20)
- Et startpunkt utenfor ruta gir start på 0 meter i alle tre verdener. Gyldige startpunkter beholdes. [#27](https://github.com/allandj98/DRIV/pull/27)

### Nettspill

- Flere åpne faner kan lagre turer uten å overskrive hverandres historikk. Du kan prøve igjen hvis lagringen mislykkes. [#19](https://github.com/allandj98/DRIV/pull/19)
- Dagboken husker hvilken rute du syklet, selv om den flyttes eller fjernes fra menyen. [#23](https://github.com/allandj98/DRIV/pull/23)

### Utvikling og test

- Automatiske tester dekker blant annet en hel tur i Chrome og feil i generert Windows-kildekode. Se [testkommandoene](README.md#hurtigtester) og [Windows-veiledningen](docs/Windows.md).
- Vi har lagt til [måleverktøy for Windows](docs/Ytelse.md) og [lokale flerromstester](Online/server/README.md#flere-samtidige-rom). Fellesturer er fortsatt slått av i Windows.

## 0.2.3 – utgangspunkt for fase 1

[Beta 0.2.3](https://github.com/allandj98/DRIV/pull/17) innførte blant annet Sørkedalen, Tryvannstårnet, Kopparen og tre sykkeltyper.
