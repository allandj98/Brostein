# Endringslogg for DRIV

[Utgivelsesrutinen](docs/Utgivelse.md) beskriver hvordan vi kontrollerer en versjon før den deles. Endringer i kildekoden kan komme før den nedlastbare utgaven.

## Ikke utgitt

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
