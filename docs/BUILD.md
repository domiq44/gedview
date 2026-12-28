# Compilation et lancement

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/gedview gedcom-test.ged
./build/gedview -l de gedcom-test.ged   # force la langue
```

Voir [Portage Windows](docs/WINDOWS.md).
