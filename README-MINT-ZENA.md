# Nemo SMPL for Linux Mint 22.3 Zena

Unofficial edition for Linux Mint 22.3 Zena amd64, maintained by driocan and
based on Nemo 6.6.3 and Nemo SMPL 1.4.106.

Edizione non ufficiale per Linux Mint 22.3 Zena amd64, mantenuta da driocan e
basata su Nemo 6.6.3 e Nemo SMPL 1.4.106.

**Stable Debian version / Versione Debian stabile** `6.6.3+zena.smpl1.4.106+driocan1`

## English

### Save the previous version

The packages replace the distribution's Nemo packages. Before installing,
record the installed versions and save the matching DEBs in a separate
directory. Use a fresh backup directory and keep it until you have tested
the upgrade.

```sh
backup="$HOME/nemo-before-zena-1.4.106"
(
    set -e
    mkdir "$backup"
    cd "$backup"
    for package in nemo nemo-data libnemo-extension1 gir1.2-nemo-3.0 libnemo-extension-dev nemo-dbg; do
        if [ "$(dpkg-query -W -f='${db:Status-Status}' "$package" 2>/dev/null)" = installed ]; then
            dpkg-query -W -f='${Package}\t${Version}\n' "$package"
        fi
    done > installed-versions.tsv
    while read -r package version; do
        apt-get download "$package=$version"
    done < installed-versions.tsv
)
```

If APT cannot download a recorded version, obtain its exact DEB from the
original repository or release before proceeding. For example, the RC1
packages came from its GitHub Actions artifact.

### Verify, simulate and install

Download all six DEBs and `SHA256SUMS` from the [stable release][release]
into a new directory. Open a terminal in that directory and run the checks
below. The command includes the runtime packages and updates any matching
optional packages already installed. `nemo-dbg` supplies debug symbols.

```sh
(
    set -e
    sha256sum -c SHA256SUMS
    version='6.6.3+zena.smpl1.4.106+driocan1'
    set -- "./nemo_${version}_amd64.deb" "./nemo-data_${version}_all.deb" \
        "./libnemo-extension1_${version}_amd64.deb"
    for package in gir1.2-nemo-3.0 libnemo-extension-dev nemo-dbg; do
        if [ "$(dpkg-query -W -f='${db:Status-Status}' "$package" 2>/dev/null)" = installed ]; then
            set -- "$@" "./${package}_${version}_amd64.deb"
        fi
    done
    sudo apt-get -s --no-remove install "$@"
)
```

Review the simulation. To install, repeat the block with `-s` removed. Log
out of Cinnamon and back in, then run `nemo --version`. Check desktop icon
placement and Preview Pane resizing in that session.

### Roll back

From the backup directory, simulate the downgrade as a single transaction.
If the proposed changes match your backup, run the same command without
`-s`, then log out of Cinnamon and back in.

```sh
cd "$HOME/nemo-before-zena-1.4.106" &&
    sudo apt-get -s --allow-downgrades --no-remove install ./*.deb
```

If an optional package was added after the backup and requires the new Nemo
version, remove that optional package before restoring. Use
`installed-versions.tsv` to check the package versions after rollback.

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

## Italiano

### Salvare la versione precedente

I pacchetti sostituiscono Nemo della distribuzione. Prima di installarli,
registrare le versioni presenti e salvare i DEB corrispondenti in una nuova
directory. Conservare la copia finché il collaudo è concluso.

```sh
backup="$HOME/nemo-before-zena-1.4.106"
(
    set -e
    mkdir "$backup"
    cd "$backup"
    for package in nemo nemo-data libnemo-extension1 gir1.2-nemo-3.0 libnemo-extension-dev nemo-dbg; do
        if [ "$(dpkg-query -W -f='${db:Status-Status}' "$package" 2>/dev/null)" = installed ]; then
            dpkg-query -W -f='${Package}\t${Version}\n' "$package"
        fi
    done > installed-versions.tsv
    while read -r package version; do
        apt-get download "$package=$version"
    done < installed-versions.tsv
)
```

Se APT non trova una versione registrata, procurarsi il DEB esatto dal
repository o dal rilascio di origine prima di procedere. I pacchetti della
RC1, ad esempio, provengono dal relativo artefatto di GitHub Actions.

### Verificare, simulare e installare

Scaricare i sei DEB e `SHA256SUMS` dalla [release stabile][release] in una
nuova directory. Aprire il terminale in quella directory ed eseguire il blocco
seguente. Il comando include i pacchetti necessari e aggiorna quelli opzionali
già installati. `nemo-dbg` contiene i simboli di debug.

```sh
(
    set -e
    sha256sum -c SHA256SUMS
    version='6.6.3+zena.smpl1.4.106+driocan1'
    set -- "./nemo_${version}_amd64.deb" "./nemo-data_${version}_all.deb" \
        "./libnemo-extension1_${version}_amd64.deb"
    for package in gir1.2-nemo-3.0 libnemo-extension-dev nemo-dbg; do
        if [ "$(dpkg-query -W -f='${db:Status-Status}' "$package" 2>/dev/null)" = installed ]; then
            set -- "$@" "./${package}_${version}_amd64.deb"
        fi
    done
    sudo apt-get -s --no-remove install "$@"
)
```

Controllare l'esito della simulazione. Per installare, ripetere il blocco
togliendo `-s`. Uscire dalla sessione Cinnamon, rientrare ed eseguire
`nemo --version`. Verificare la posizione delle icone del desktop e il
ridimensionamento del pannello Anteprima nella stessa sessione.

### Ripristinare la versione precedente

Dalla directory di backup, simulare il ripristino in un'unica operazione.
Se le modifiche proposte corrispondono al backup, ripetere il comando senza
`-s`, quindi uscire dalla sessione Cinnamon e rientrare.

```sh
cd "$HOME/nemo-before-zena-1.4.106" &&
    sudo apt-get -s --allow-downgrades --no-remove install ./*.deb
```

Se un pacchetto opzionale aggiunto dopo il backup richiede la versione più
recente di Nemo, rimuoverlo prima del ripristino. Usare
`installed-versions.tsv` per controllare le versioni dopo il ripristino.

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

## Credits / Riconoscimenti

Based on the work of the [Nemo developers at Linux Mint][nemo] and the
[Nemo SMPL developers][smpl]. Their original copyright and license notices
are preserved. See the [project license files][copying] and the
[Debian copyright notices][copyright].

Basato sul lavoro degli [sviluppatori di Nemo di Linux Mint][nemo] e degli
[sviluppatori di Nemo SMPL][smpl]. Le licenze e le attribuzioni originali
sono preservate. Consultare i [file di licenza del progetto][copying] e le
[attribuzioni dei pacchetti Debian][copyright].

[release]: https://github.com/driocan/nemo-smpl-mint-zena/releases/tag/6.6.3%2Bzena.smpl1.4.106%2Bdriocan1
[nemo]: https://github.com/linuxmint/nemo
[smpl]: https://github.com/smpl-os/nemo-smpl
[copying]: COPYING
[copyright]: debian/copyright
