# Oppdatere Brostein på Mac og Windows

Installer den første signerte versjonen med oppdateringsstøtte fra nettstedet. Mac-appen sjekker ved oppstart og deretter etter Sparkles tidsplan. Brostein-menyen har «Se etter oppdateringer …» og en bryter for automatisk nedlasting. En automatisk nedlastet oppdatering installeres ved avslutning. Etter turen kan du også velge «Start på nytt og oppdater». Installér i Programmer, ikke start fra et montert diskbilde.

## Mac · stabil kanal

Bygg med BROSTEIN_SPARKLE_ARCHIVE satt til absolutt sti til [Sparkle 2.11.2](https://github.com/sparkle-project/Sparkle/releases/download/2.11.2/Sparkle-2.11.2.tar.xz). updates.py kontrollerer den låste SHA-256 før utpakking. Kjør python3 MacRide/Standalone/Tests/check_updates.py "$BROSTEIN_SPARKLE_ARCHIVE" for en lokal prøve med en midlertidig nøkkel.

Bruk Developer ID, Apple-notarisering og samme Sparkle-konto no.driv.mac.brostein.stable i nøkkelringen på signerings-Mac-en. Opprett nøkkelen bare første gang med Sparkles generate_keys --account no.driv.mac.brostein.stable. Ta vare på nøkkelen i sikker sikkerhetskopi utenfor Git og Dropbox. Ved neste bygg, sammenlign offentlig nøkkel med SUPublicEDKey i forrige offentlige app før signering. Ikke lag en ny nøkkel for hver utgave. Den offentlige nøkkelen settes i den lokale signeringskopien. Hold den private nøkkelen på signeringsmaskinen.

1. Øk CFBundleVersion for hver ny utgave, og oppdater synlig versjon, verifikasjon og ZIP-navn samtidig. Kontroller tilhørende tagg i den genererte appcast.xml. Distribusjonsfunksjonen får sparkle satt til den kontrollerte SDK-mappen. Den lager appcast.xml først etter at endelig notarisert ZIP er ferdig.
2. Test ZIP-en på en annen Mac. Kontroller faktisk oppgradering fra forrige versjon, eksisterende historikk, nøkkelring og omstart uten nett. Gjør en separat test med oppdatering under en tur.
3. Etter godkjenning, publiser ZIP-en og SHA256SUMS.txt i den versjonsmerkede GitHub-utgivelsen mac-<versjon>-<kort commit>. Last ned igjen og kontroller mot lokalt signert fil. Behold gamle versjoner.
4. Last opp den signerte appcast.xml uendret i den faste GitHub-utgivelsen brostein-mac-stable. Ved første publisering må også kanalutkastet publiseres. Kontroller filen fra den offentlige lenken og test menyen i installert app. Nettstedets førstegangslenke kan så oppdateres. Ikke publiser testbygg på stabil kanal. Ved feil, distribuer et rettet bygg med høyere byggnummer.

## Windows · stabil kanal

Bruk [Windows-oppskriften](../../DRIV-UE-Kilde/Update/README.md) med Build-Windows4.ps1 -Channel stable. Behold tillitsnøkkelen i den installerte oppstarteren. Publiser godkjente objekter med SHA-256-filnavn i brostein-windows-stable før stable.json.sig og stable.json. Kjør Test-Update.ps1 med testnøkler og bekreft faktisk installasjon på ren Windows-maskin. Kontroller lokal oppstart uten nett og tilbakeføring. Oppgradering av selve den ytre Windows-oppstarteren eller tillitsnøkkelen krever fortsatt nytt installasjonsprogram.

Kun godkjente utgivelser oppdaterer spillerne. En push, PR eller endring i Lovable publiserer ingen oppdatering.
