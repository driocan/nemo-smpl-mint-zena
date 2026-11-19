# Nemo SMPL — Linux Mint Zena Custom Edition

An unofficial customization of Nemo SMPL for Linux Mint Zena,
maintained by the GitHub user driocan.

Based on Nemo 6.6.3 and Nemo SMPL 1.4.104.

## English

### Improvements

- Automatic calculation of folder sizes.
- Fix for desktop icon container structure layout and related crashes.
- File icons displayed instead of text or hexadecimal previews
  for executable files, shell scripts, AppImages and launchers.
- Debian build configuration adapted for Linux Mint Zena.

### Build configuration

Optional ProjectM support has been disabled because the required
development dependency was unavailable in the target build environment.

### Compatibility

Developed and tested on Linux Mint Zena with Cinnamon.

Compatibility with other Linux Mint versions and distributions
has not yet been verified.

### Building from source

Follow the original project's instructions for installing build
dependencies. Then, from the project root:

    DEB_BUILD_OPTIONS=nocheck dpkg-buildpackage -Pnocheck -b -uc -us -j2

The resulting Debian packages are created in the parent directory.

Back up your existing Nemo installation before replacing system packages.

### Credits

Based on the work of the Nemo developers at Linux Mint and the
Nemo SMPL developers.

Upstream Nemo SMPL:
https://github.com/smpl-os/nemo-smpl

This is an independent community edition, not an official Linux Mint
or Nemo SMPL release.

Original copyright notices and license files are preserved.

---

## Italiano

### Miglioramenti

- Calcolo automatico delle dimensioni delle cartelle.
- Correzione di un problema nella struttura interna del contenitore
  delle icone del desktop, responsabile di arresti anomali.
- Visualizzazione delle icone invece delle anteprime testuali
  o esadecimali per eseguibili, script shell, AppImage e launcher.
- Adattamento della configurazione di compilazione Debian
  per Linux Mint Zena.

### Configurazione di compilazione

Il supporto opzionale a ProjectM è stato disabilitato perché
la dipendenza di sviluppo richiesta non era disponibile
nell'ambiente di compilazione utilizzato.

### Compatibilità

Sviluppato e provato su Linux Mint Zena con Cinnamon.

La compatibilità con altre versioni di Mint e altre distribuzioni
non è ancora stata verificata.

### Compilazione dai sorgenti

Installare le dipendenze seguendo la documentazione originale,
quindi eseguire dalla directory principale del progetto:

    DEB_BUILD_OPTIONS=nocheck dpkg-buildpackage -Pnocheck -b -uc -us -j2

I pacchetti Debian vengono generati nella directory superiore.

Prima di sostituire pacchetti di sistema, conservare una copia
di sicurezza dell'installazione Nemo funzionante.

### Riconoscimenti

Questo progetto deriva dal lavoro degli sviluppatori di Nemo
di Linux Mint e degli sviluppatori di Nemo SMPL.

Progetto originale:
https://github.com/smpl-os/nemo-smpl

Questa è una versione comunitaria indipendente, non una release
ufficiale di Linux Mint o Nemo SMPL.

Tutti gli avvisi di copyright e i file delle licenze originali
vengono conservati.
