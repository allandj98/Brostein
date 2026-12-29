# Fra endring til utgivelse

Bruk denne sjekklisten for klienten som skal deles. Noter resultatene i utgivelsens pull request. En sammenslåing til `main` publiserer ikke spillet.

## Før bygging

- [ ] Avklar med Allan hva som skal være med, hvilken klient det gjelder, og hva som skal fungere som før. Avtal versjonsnummer og hvem som deler utgaven.
- [ ] Flytt bare de aktuelle punktene fra «Ikke utgitt» i [endringsloggen](../CHANGELOG.md) til avtalt versjon og klient. Oppgi dato ved publisering. Oppdater versjonshenvisninger som gjelder denne utgaven.
- [ ] Bruk en ren utsjekking. Noter resultatet av `git rev-parse HEAD` og kontroller `git status -sb`. Sjekk at GitHub-testene dekker koden som skal leveres. Kjør [hurtigtestene](../README.md#hurtigtester) og relevante klienttester på nytt etter siste kodeendring.

## Prøv det spilleren får

| Klient | Kontroller |
| --- | --- |
| Windows | Følg [bygging og pakketest](Windows.md) med ny arbeidsmappe. Installer på ren test-PC. Prøv gjest, to simulerte profiler, manuell watt, pause, lagring og gjenoppretting fra kontrollpunkt. Sjekk at en kopi av en eldre testprofil beholder historikken. Prøv fysisk rulle ved sensorendringer. |
| Nett | Kjør [Chrome-testen](Utvikling.md#nettlesertest). Prøv den ferdige HTML-filen på samme testadresse som forrige versjon i en egen nettleserprofil. Sjekk gammel dagbok, to faner og nytt lagringsforsøk. |
| Begge | Bruk kun testdata. Stopp ved datatap, profilblanding eller feil som hindrer turstart. Beskriv øvrige avvik og avklar dem før deling. Skill mellom simulert, fysisk testet og ikke testet. |

## Deling og tilbakeføring

- [ ] Noter klient, versjon, commit, testmiljø, testresultater, åpne feil og ansvarlig. Beregn SHA-256 av den ferdige filen med `Get-FileHash -Algorithm SHA256 -LiteralPath <filsti>` i PowerShell. Oppgi om Windows-installasjonen er signert.
- [ ] Behold forrige fungerende pakke og kontrollsum. Kontroller innhold, kreditering og fravær av nøkler, spillerdata og testlogger. For nett deles bare spillfilen.
- [ ] Etter godkjenning kan den som publiserer merke den testede commit-en med en annotert Git-tagg. Foreslått mønster er `windows-vX.Y.Z` eller `web-vX.Y.Z`. Ikke flytt en publisert tagg. Kontroller nedlastingen mot kontrollsummen og prøv turstart.
- [ ] Ved alvorlig feil, stopp deling. Test forrige pakke mot en kopi av testdata fra den nye utgaven før tilbakeføring. Hvis lagringen er inkompatibel, behold dataene og lag en rettelse. Ikke be spillere slette profilen eller nettleserdata.
