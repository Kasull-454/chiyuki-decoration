# MyGOterial

*Material, ma con i pulsanti MyGo.* Una decorazione delle finestre per KWin (KDE Plasma 6), fork di
[material-decoration](https://github.com/guiodic/material-decoration): tiene il menu integrato
nella barra del titolo, la ricerca nei menu e il ripristino delle finestre, e cambia pulsanti e
barra del titolo.

> [!WARNING]
> **AI slop, per uso personale.** Il codice l'ha scritto quasi tutto un modello di intelligenza
> artificiale, seguendo le mie indicazioni. La decorazione è fatta per il mio PC (Fedora Atomic,
> KDE Plasma 6) e non ha garanzie: niente supporto, niente roadmap, può cambiare o sparire.
> Non è il progetto originale: per problemi di Material vai su quello, non su questo.
> Se la usi, fallo a tuo rischio.

## Cosa cambia rispetto a Material

- **Pulsanti MyGo.** Chiudi, ingrandisci, ripristina, riduci e tieni sopra seguono la specifica dei
  pulsanti di finestra Chiyuki (la stessa di [SiC-tty](https://github.com/Kasull-454/SiC-tty)):
  glifi su griglia 16×16, tratto 1,35 con estremi arrotondati. Gli altri pulsanti di KWin
  (tieni sotto, su tutti i desktop, arrotola, aiuto, menu dell'app, escludi dalla cattura) sono
  disegnati con lo stesso stile.
- **Glifi Chiyuki** (facoltativo). Lo stile di icone *Chiyuki (Maui)* usa i glifi del tema CSD
  Maui Chiyuki (griglia 24×24, tratto 2,4), disegnati con lo stesso linguaggio anche per gli altri
  pulsanti. Vengono dalla prima versione di questo fork, conservata nel ramo
  [`archive/chiyuki-klassy`](https://github.com/Kasull-454/chiyuki-decoration/tree/archive/chiyuki-klassy)
  insieme alle sue regolazioni in pixel stile Klassy, non più mantenute.
- **Icone dal tema** (facoltativo, come in Klassy). Al posto dei glifi MyGo i pulsanti possono
  usare le icone del tema di sistema (`window-close`, `window-maximize`, `window-pin`… nella
  versione `-symbolic` se c'è), alla stessa dimensione e con il colore del testo; un'opzione
  ricolora anche le icone a colori. Se il tema non ha l'icona di un pulsante, resta il glifo MyGo.
- **Quattro taglie.** S (80%), M (100%), L (125%), XL (150%). A M un pulsante è 28×26 px con
  icona da 16 px, raggio 6 e 2 px di spazio tra i pulsanti; le misure sono arrotondate ai pixel
  fisici dello schermo.
- **Barra del titolo da 44 px**, che cresce solo per caratteri grandi o in modalità tablet. Lo
  spazio sopra, a destra e sotto il pulsante Chiudi è identico.
- **Look Breeze NG** (facoltativo). La barra del titolo può prendere l'aspetto scelto in
  [Breeze NG](https://github.com/Morzilla/breeze-ng) — Soft (opaco), Glass (vetro con bordo illuminato) o
  Aurora (vetro con le luci del colore d'accento) — leggendolo da `breezengrc`, così si unisce al
  corpo della finestra disegnato dallo stile Breeze NG. Con Material restano le opacità classiche.
- **Niente tiling.** Per affiancare le finestre uso direttamente
  [MouseTiler](https://github.com/rxappdev/MouseTiler), quindi ho tolto tutto quello che Material
  faceva con le tile: il popup di affiancamento (pressione lunga o passaggio del mouse su
  Ingrandisci), il riaggancio delle tile di KWin quando una finestra si riapre e gli angoli
  squadrati per le finestre agganciate. Il ripristino riapre le finestre fluttuanti, alla loro
  dimensione normale. La pressione lunga resta su Riduci (riduci le altre finestre) e Chiudi
  (riduci nel vassoio).
- **Menu integrato** con evidenziazione arrotondata al passaggio del mouse.

Tutto il resto (menu integrato e ricerca, mnemonici con Alt, ripristino della posizione delle
finestre, eccezioni per finestra, ombre) è quello di Material: vedi
[`UPSTREAM-README.md`](UPSTREAM-README.md) e [`WINDOW_RESTORATION.md`](WINDOW_RESTORATION.md).

## Requisiti

- KDE Plasma 6.8 o successivo (KDecoration 3), Qt 6, KDE Frameworks 6.
- Lo script KWin di Material (`material-tiling`), installato insieme alla decorazione: serve al
  ripristino della posizione delle finestre. È identico a quello di Material, quindi le due
  decorazioni possono convivere.
- Facoltativo: **Breeze NG** per il look omonimo.

## Installazione

Solo dai sorgenti. Si installa in `~/.local` accanto a Material, con plugin e configurazione
separati (`kdecoration_mygoterialrc`). Su Fedora Atomic conviene compilare in una distrobox con le
stesse versioni di Plasma dell'host.

Dipendenze di build su Fedora:

```bash
sudo dnf install cmake gcc-c++ extra-cmake-modules kdecoration-devel kf6-ki18n-devel kf6-kconfig-devel kf6-kconfigwidgets-devel kf6-kcoreaddons-devel kf6-kguiaddons-devel kf6-kiconthemes-devel kf6-kwindowsystem-devel kf6-kwidgetsaddons-devel kf6-kcmutils-devel qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qttools-devel
```

Compilazione e installazione:

```bash
cmake -B build -DCMAKE_INSTALL_PREFIX=$HOME/.local -DKDE_INSTALL_USE_QT_SYS_PATHS=OFF -DKDE_INSTALL_LIBDIR=lib64 -DKDE_INSTALL_QTPLUGINDIR=lib64/qt6/plugins -DKDE_INSTALL_PLUGINDIR=lib64/qt6/plugins -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build build -j$(nproc) && cmake --install build
```

`~/.local/lib64/qt6/plugins` deve essere nel `QT_PLUGIN_PATH` della sessione. Poi esci e rientra,
e scegli **MyGOterial** in *Impostazioni di sistema → Colori e temi → Decorazioni delle finestre*.
Ricorda di aggiungere il pulsante del menu applicazione da *Configura i pulsanti della barra del
titolo…* se vuoi il menu integrato.

KWin tiene in memoria il plugin: dopo ogni reinstallazione serve un nuovo accesso.

## Test

```bash
cmake -S . -B build-tests -DBUILD_TESTING=ON && cmake --build build-tests -j$(nproc) && (cd build-tests && QT_QPA_PLATFORM=offscreen ctest)
```

Lo script KWin ha un test a parte in Node: `node tests/TilingScriptTest.js`.

## Crediti e licenza

Basato su [material-decoration](https://github.com/guiodic/material-decoration) di guiodic, a sua
volta dal design originale di zzag, con il menu integrato di Zren e il porting a Qt 6 di nicman23.

Licenza [GPL-2.0-or-later](LICENSE), come l'originale.
