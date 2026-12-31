# Sensorprøve på 19 ruter (#91)

Bygg på nytt med Cook.sh slik at den pakkede spillfilen får den oppdaterte sensorbroen. Kompiler deretter [sensorprøven](../README.md#test-sensorbroen-i-den-pakkede-appen) og bruk `"$testdir/sensors" "/sti/til/Brostein.app" --all`.

Standardprøven bruker Tryvann. Med `--all` kjører den 38 korte økter i den virkelige spillprosessen uten grafikk. Gjesten får eksplisitt brudd. For den simulerte profilen slutter sensoren å sende målinger slik at siste måling utløper. Begge skal stå i ro ved ny tilkobling. En lagret tur i en annen testprofil skal være uendret etter hver prøve.

Kjør også `clang++ -std=c++20 MacRide/Bridge/check.cpp -o "$testdir/bridge" && "$testdir/bridge"`. Testen erstatter målefilen mellom åpning og lesing. Den åpne filen skal fortsatt gi gyldig effekt selv når den gamle katalogoppføringen er fjernet. Flere harde lenker skal fortsatt avvises.

Disse prøvene bruker ikke fysisk utstyr, Bluetooth-tillatelser eller en ekte innlogging.
