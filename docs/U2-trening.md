# Trening i DRIV for Windows

## Velg en økt

Åpne **Trening** etter innlogging. Velg **Soner** for å kontrollere FTP og egne wattsoner. **Styre og rulle** åpner innstillingene for kontrollere og motstand. Velg en økt fra listen og trykk **Velg økt og rute**. Da går du til det vanlige rutevalget. Hvis du vil sykle uten program, velger du **Trening** og så **Fri sykling**.

Biblioteket har 40 maler i 12 kategorier. 39 bruker prosent av FTP, inkludert en kort funksjonstest. **5 × 5 min · 420 W** er en egen mal med absolutte wattmål. Den varer 72 minutter med 20 minutter progressiv oppvarming, fem femminuttersdrag, fire treminutters pauser og 15 minutter nedkjøring.

**4 × bakke · Gåsbu** skal brukes sammen med Gåsbu-ruta. De ni trinnene er innkjøringen fra Vikingskipet, fire stigninger, tre aktive pauser ned til neste start og returen til mål. I kopierte økter følger start, topp, nedkjøring og mål portene på ruten som velges. Tilgjengelige porter og returforløp avhenger av rutekoden.

Bruk hjulet eller piltastene for å bla. Enter velger økta. Trykk på filterknappene flere ganger for å veksle mellom nivåer. Varighet, intensitetsfaktor, antall drag, belastning og favoritter kan kombineres med en treningsform. **Tøm filtre** viser hele biblioteket. Stjernen ved forhåndsvisningen merker en favoritt. Historikken inneholder de siste tolv ulike programmene som treningsmotoren har meldt fullført med rulle. Manuelle tester telles ikke i denne listen.

## Bygg et program

1. Velg **Ny økt** for å starte med én oppvarming, eller **Kopier og rediger** på en mal. De ferdige malene beholdes.
2. Klikk på navnet eller **Beskrivelse**, skriv inn teksten og trykk Enter. Redigereren støtter navn på opptil 64 tegn og beskrivelse på opptil 220 tegn.
3. Marker et trinn i lista eller i wattgrafen. De seks knappene i panelet til høyre setter inn et nytt trinn rett etter markeringen. Du kan dra og slippe rader, også via grafen. **Kopier** dupliserer ett trinn.
4. Trykk på knappen under **Styring** for å veksle mellom sekunder, meter og de fire ruteportene. Bruk **Fast mål** for én effekt. Separate mål for start og slutt gir en lineær rampe. Velg **Område** for øvre og nedre grense. ERG bruker da midtpunktet. Velg SIM om du vil holde deg innenfor området selv. Du kan veksle mellom prosent av FTP og watt, samt legge inn ønsket kadens i omdreininger per minutt.
5. Trinn som skal gjentas sammen må stå etter hverandre med samme serienummer. **Gjenta serie** kopierer sammenhengende arbeidsdrag, pauser og frie trinn og setter inn en seriepause på fem minutter. Rediger seriepausen etter behov. Oppvarming og nedkjøring følger ikke med i kopien.
6. **Lagre økt** lagrer til **Egne økter**. Der kan du velge **Rediger** eller **Kopier**. En innlogget profil kan lagre opptil 256 egne økter på opptil 256 trinn hver. Gjester har bare øktene i minnet frem til utlogging.

## Les forhåndsvisningen

Grafen bruker profilens sonefarger. Hold pekeren over et trinn for å se varighet eller segment, effekt, eventuell kadens og ERG eller SIM. Fri sykling har ingen wattstyring. På en slik del bruker grafen 65 prosent av FTP for å anslå energibruken.

Tid er eksakt for tidsbaserte programmer. For distanse og segmenter bruker forhåndsvisningen omtrentlige tider. Det tilsvarer 30 km/t på en distanse og 18, 20, 9 og 24 minutter henholdsvis til bakken, opp, ned og til mål. Under selve gjennomføringen avgjør faktisk avstand og rutepasseringer når trinnet er ferdig.

Anslått mekanisk arbeid beregnes fra effekt og varighet. Kalorier bruker 24 prosent virkningsgrad. Intensitetsfaktoren brukes også til å angi vanskelighetsgrad. Forhåndsvisningen beregner et anslag fra tidsvektet fjerdepotens av relativ effekt, med integral over lineære ramper. TSS estimeres som 100 ganger varigheten i timer ganger intensitetsfaktoren i andre. Liveverdiene bygger på målt effekt med eget tidsvindu, så særlig korte spurter og pauser kan gi andre resultater.

## Kilder og samordning

- `DRIV-Beta/Source/DrivOslo/U2Plan.h` inneholder trinn, program, katalog, estimater og profilarkiv. `U2::Selected()` er valgt økt. Treningsmotoren tar en kopi ved start og kaller `U2::Completed` ved fullført program med rulle. Behold én felles header i den sammenslåtte Unreal-modulen.
- `DRIV-UE-Kilde/Hub/U2Workout.inl` inneholder den midlertidige redigeringskopien, filtrering, lagring og håndtering av klikk. `U2WorkoutDraw.inl` tegner via det samme Slate-grensesnittet som rutevelgeren. `HubUI.inl`, `HubInput.inl` og `HubMain.inl` inneholder koblingene for brukerbytte, navigasjon, tekstfelt, tegning og dra-og-slipp. `DrivHub.cpp` inkluderer modellene.
- Profilens `workouts-v1.json` inneholder egne økter, favoritter og historikk. En eksisterende fil med ukjent versjon eller ugyldige trinn blir skrivebeskyttet. Ved lagring skrives først en midlertidig fil i samme mappe.
- `U2::ToJson` og `U2::FromJson` er grensesnittet for fremtidige adaptere. Versjon 1 inneholder ID, navn, beskrivelse, kategori og en ordnet liste med ti heltall per trinn. De er type, enhet, lengde, startmål, sluttmål, kadens, serie, prosentflagg, områdeflagg og ERG-flagg. Repetisjoner utvides før validering. `Encode` og `Decode` bruker én linje med Base64-kodet JSON i kontrollpunktet for pågående økt. Direkte import fra ZWO, MRC, ERG og skytjenester er ikke med i denne versjonen.

## Katalogtest

En separat test kompilerte den faktiske modellen, estimatene og katalogen i C++ med enkle erstatninger for Unreal-beholdere. Den kontrollerte 40 unike maler, 12 kategorier, 542 trinn og FTP-skalering i 39 maler. Kontrollene omfattet eksakte tider og mål for 5 × 5, Gåsbu-portene, en 24-sekunders funksjonstest, tre serier med 30/15, pyramide, rampetest, tolkning av wattområder og avvisning av ugyldige trinn. En time ved 250 W og FTP 250 ga 100 TSS og 896 kcal. Testen omfatter ikke Slate, fysisk utstyr eller lesing og skriving av profilfiler. Det samlede Unreal-bygget må prøves separat.
