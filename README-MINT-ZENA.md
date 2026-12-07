# Nemo SMPL — Linux Mint Zena Custom Edition

An independent community edition maintained by driocan, based on Nemo 6.6.3
and Nemo SMPL 1.4.106.

## English

### Preview and folder sizes

- Open the Preview Pane with **Alt+F3**. For a seekable local video, Nemo
  generates a poster at 40% of its duration in the background. If seeking
  is unavailable, Nemo uses a cached thumbnail when present. The normal
  GStreamer preview remains available during generation.
- MP3 previews show embedded album art when present. Nemo can use a cached
  cover or display the audio file icon as a fallback.
- Executable `.txt` files identified as text open in the text preview,
  including uppercase extensions. Scripts, launchers, AppImages and archives
  display their file-type icons. Archive browsing and native document previews
  remain available for supported formats.
- Nemo restores the Preview Pane and its last chosen width in file-manager
  windows. A smaller window can constrain the displayed width temporarily.
- Nemo calculates sizes of visible subdirectories of local folders in the
  background, excluding the filesystem root and the `/dev`, `/proc` and
  `/sys` trees. One scan is shared by views of the same directory. Space can
  request or refresh the total for selected folders.
- The Zena edition includes the desktop icon container layout fix.

### Build and test on Zena

Use Linux Mint 22.3 Zena with Cinnamon on amd64, or Ubuntu 24.04 Noble amd64
with the matching signed Zena packages. The Debian recipe uses GStreamer and
`ffmpeg` for multimedia and builds with optional ProjectM support
disabled. The Debian build keeps optimization at `-O2` and disables link-time
optimization so the linker can intercept calls used by the regression tests.

Install the build dependencies from `debian/control`. Run the build as a
regular user from the checkout on a supported local filesystem such as
ext4. The release tests use a second filesystem, normally `/dev/shm`, for
cross-filesystem exercises.

```sh
sudo apt install build-essential fakeroot
sudo apt-get build-dep .
dpkg-buildpackage -b -uc -us -j3
```

The build runs the entire registered Meson suite through the release gate and
writes the DEBs to the parent directory. To rerun the gate separately on amd64:

```sh
python3 test/run-release-regressions.py --all obj-x86_64-linux-gnu
```

The packages replace the distribution's Nemo packages. Install `nemo`,
`nemo-data` and `libnemo-extension1` from the same build. Use the matching
`gir1.2-nemo-3.0` and `libnemo-extension-dev` if installed. After an upgrade,
log out and back in to reload Nemo and its desktop process. Verify desktop
icon placement and Preview Pane resizing in a real Cinnamon session.

## Italiano

### Anteprima e dimensioni delle cartelle

- Aprire il pannello Anteprima con **Alt+F3**. Per un video locale che consente
  lo spostamento lungo la riproduzione, Nemo genera in background un
  fotogramma al 40% della durata. Se il video non consente di raggiungere
  quel punto, Nemo usa la miniatura dalla cache quando disponibile.
  L'anteprima GStreamer resta disponibile durante la generazione.
- L'anteprima degli MP3 mostra la copertina incorporata, se presente. In
  alternativa Nemo può usare una copertina dalla cache o mostrare l'icona
  del file audio.
- I file eseguibili `.txt` riconosciuti come testo si aprono nell'anteprima
  testuale, anche con estensione maiuscola. Script, launcher, AppImage e
  archivi mostrano le rispettive icone. La navigazione negli archivi e
  l'anteprima nativa dei documenti restano disponibili per i formati supportati.
- Nemo ripristina il pannello Anteprima e l'ultima larghezza selezionata
  nelle finestre del gestore file. Una finestra più stretta può limitare
  temporaneamente la larghezza visualizzata.
- Nemo calcola in background le dimensioni delle sottocartelle visibili
  nelle posizioni locali, escludendo la radice del filesystem e gli alberi
  `/dev`, `/proc` e `/sys`. Le viste della stessa cartella condividono il
  calcolo. La barra spaziatrice può richiedere o aggiornare il totale per
  le cartelle selezionate.
- L'edizione Zena include la correzione della struttura del contenitore
  delle icone del desktop.

### Compilazione e test per Zena

Usare Linux Mint 22.3 Zena con Cinnamon su amd64 oppure Ubuntu 24.04 Noble
amd64 con i pacchetti Zena firmati. La configurazione Debian usa GStreamer e
`ffmpeg` per i contenuti multimediali e compila con il supporto
opzionale a ProjectM disabilitato. La build Debian mantiene l'ottimizzazione
`-O2` e disabilita l'ottimizzazione al linking per permettere al linker di
intercettare le chiamate usate dai test di regressione.

Installare le dipendenze di compilazione da `debian/control`. Compilare
come utente normale dalla directory del progetto su un filesystem locale
supportato, ad esempio ext4. I test di rilascio usano un secondo filesystem,
di norma `/dev/shm`, per le prove tra filesystem distinti.

```sh
sudo apt install build-essential fakeroot
sudo apt-get build-dep .
dpkg-buildpackage -b -uc -us -j3
```

La compilazione esegue tutti i test Meson registrati attraverso il controllo
di rilascio e genera i DEB nella directory superiore. Per ripetere il controllo
separatamente su amd64:

```sh
python3 test/run-release-regressions.py --all obj-x86_64-linux-gnu
```

I pacchetti sostituiscono Nemo della distribuzione. Installare `nemo`,
`nemo-data` e `libnemo-extension1` della stessa build. Se installati, usare
anche `gir1.2-nemo-3.0` e `libnemo-extension-dev` corrispondenti. Dopo un
aggiornamento, uscire dalla sessione e rientrare per riavviare Nemo e il
processo del desktop. Verificare in una sessione Cinnamon reale la posizione
delle icone del desktop e il ridimensionamento del pannello Anteprima.

## Credits / Riconoscimenti

Based on the work of the Nemo developers at Linux Mint and the
[Nemo SMPL developers](https://github.com/smpl-os/nemo-smpl).
Original copyright notices and licenses apply.
