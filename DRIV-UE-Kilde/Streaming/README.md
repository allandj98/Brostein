# Strømming i Windows-klienten

Gåsbu og Tangen bruker 128 m lange terrengfelt. De tre Torrox-rundene bruker felt på 160 m. En nedlastbar gruppe består av opptil 16 sammenhengende felt. Dermed dekker én gruppe henholdsvis 2 048 eller 2 560 meter. Gruppene er separate filer i den signerte rutekatalogen. Ingen kutt gjøres i Unreal-arkivene.

## Hva som må være på plass før start

Spillmotoren trenger alltid traseen med høyder, minimap, veidekke og rutespesifikke fellesressurser. I tillegg henter startprogrammet første detaljgruppe, med løpenummer 000. De to siste feltene ved rundeskjøten ligger i grunnlaget, slik at utsikten bakover er komplett ved start.

- Hamar beholder kjørebanen, oppmerking, rundkjøringer, rekkverk, terrenget nær veien, himmel, arena og modeller av dynamiske aktører. Gruppene tilfører blant annet bygninger, trær og detaljert utsikt mot ytterkanten av Gåsbu-terrenget.
- Torrox beholder hovedveien, høyder, kyst, terreng, bygningskropper og fjernvegetasjon. Gruppene inneholder nærvegetasjon, fasadedetaljer og gateutstyr som lar seg slå av uten å bryte veien.
- Tunge grunnfiler kan fremdeles være nødvendige før start, blant annet Torrox-regionens felles høydemodell. Størrelsen står i katalogen.

Ved manglende veinett eller ugyldig grunnlag avvises turen før første tråkk. Etter start finnes hele veien lokalt, inkludert muligheten for flere drag og retur. Forsinkede detaljer gir enklere omgivelser. Når en detaljgruppe er klar, bygger Unreal maksimalt ett allerede synlig felt på nytt per bilde i tillegg til feltene som må vises fordi rytteren beveger seg. Nettbrudd gjør ingen endringer i watt, treningsklokke eller rullestyring. De innleste gruppene beholdes i minnet ut turen.

## Bygge og endre en rute

1. Rediger den aktuelle eksportøren eller kartgrunnlaget i [Gåsbu](../../DRIV-Beta/Route/Gasbu/README.md) eller [Torrox](../../DRIV-Beta/Route/HamarSpania/README.md). Behold kartkildenes kreditering og lisens. Oppdater eksport og tilhørende kontrollsummer.
2. Bygg en komplett testpakke med prosjektets vanlige Windows-prosess. Kjør kontrollen under før publisering. Katalogbyggeren i [Launcher](../Launcher/pack.py) kaller splitteren for hver av de fem kompatible rutene. Den selvstendige kommandoen under lar deg inspisere én eksport i en egen arbeidsmappe.
3. Sammenlign SHA-256 og størrelser i ny katalog med forrige utgave. En fasade som kun endrer én gruppe, krever normalt kun den nye gruppen og katalogen. Endringer i permanente husomriss kan flytte referanser til fasader i flere grupper. En endret veimodell krever nytt grunnlag. Nye rendere, nytt binærformat, endret kode for svingvalg eller hardkodede stopp krever nytt kompatibelt Unreal-bygg.
4. La begge utviklere gjennomgå endringen og test den godkjente pakken i betakanalen før stabil kanal. Klienten må verifisere signaturen til katalogen. Hold signeringsnøkkelen utenfor Git, testmiljø og spillpakke.

~~~powershell
python DRIV-UE-Kilde/Streaming/test_geometry.py -v
python DRIV-UE-Kilde/Streaming/split_hamar.py DRIV-Beta/Route/HamarSpania/hamar-gasbu.bin.gz "$work/inspect"
~~~

Kjør også den vanlige hjulsporkontrollen mot et isolert grunnlag. Legg en kopi av `hamar-gasbu.base` med navnet `hamar-gasbu.bin` i den midlertidige mappen sammen med `hamar-gasbu.csv` og `marks.json`. Bruk så `python DRIV-Beta/Route/Gasbu/validate.py "$work/inspect"`. Kontrollen bruker NumPy og Pillow. Behold den originale eksporten uendret.

## Format

Alle heltall i gruppeformatet er 32-bit little endian. De første fire bytene er `DHD1`, fulgt av startfeltets nullbaserte indeks, antall felt og type (1 for Hamar, 2 for Torrox). Hvert felt inneholder to lengder i byte, deretter de to datablokkene. Hamar bruker 40 byte per trekant og 24 byte per plante. Torrox bruker en DPL2-detaljpost med referanser til de permanente husomrissene, etterfulgt av DVG1-poster på 24 byte. Vinduet i Unreal leser detaljer fra verifiserte lokale filer på en bakgrunnstråd. Bare grunnlag og første gruppe leses ved oppstart. De opprinnelige lokale modellene kan fortsatt brukes i gamle, hele utviklerpakker.

## Isolert prøve med ekte HTTP-trafikk

Bruk en egen, tynn testinstallasjon uten hele lokale ruter og en egen mappe `$work`. Testserveren lytter bare på denne PC-en. Start i én PowerShell-økt med variabelen satt til arbeidsmappen.

~~~powershell
python DRIV-UE-Kilde/Streaming/feed_server.py "$work/Feed" --port 48704 --control "$work/feed-control.txt" --log "$work/feed-log.jsonl"
~~~

Sett `$work` til samme mappe i en annen PowerShell-økt. Sett `$install` til mappen med testkopien av DRIV-Unreal.exe. Kjør én test om gangen.

~~~powershell
$test = './DRIV-UE-Kilde/Streaming/Test-Streaming.ps1'
foreach ($case in 'Normal','Warm','Spain','Slow','Broken','Full') {
    & $test -Output $install -Work $work -Scenario $case
}
# Avslutt testserveren før denne kjøringen.
& $test -Output $install -Work $work -Scenario Offline
~~~

Normal kjører Gåsbu med nytt drag. Warm bruker samme buffer i en ny prosess. Spain kjører Torrox–Frigiliana. Slow begrenser hver detaljoverføring til 512 KiB/s. Broken kutter forbindelsen før første tråkk og kobler opp igjen etter at rytteren har passert første detaljgruppe. Full beholder Gåsbu for offline bruk. Offline gjenbruker denne lagringen. Tangen, Competa og GranVuelta gir egne kortere kontroller.

`result.json` viser blant annet tid til de første tre meterne med simulerte menyvalg og manuelle 251 W. `http.json` viser forespørsler og sendte nyttelastbyte. Katalog, signatur og transporthoder er holdt utenfor summene for rutepakker. `transfer.tsv` viser nedlasting, første bevegelse og lokal gjenbruk fra startprogrammet. I `render.tsv` betyr `loaded` at Unreal har lest en gruppe og `mesh` at et konkret felt er bygget med detaljer eller kun grunnlag. `frames` viser stasjon, bevegelse, antall bildeintervaller, samlet tid i ms, lengste intervall, antall over 50 ms og om rytteren var i et felt med enklere grafikk.

Testdriveren regner opptil 3 600 fysikksteg per bilde og lagrer skjermbilder underveis. Disse målingene beskriver den akselererte regresjonstesten. Gjør egne målinger ved vanlig kjørehastighet på målmaskinen før ytelse vurderes for utgivelse.
