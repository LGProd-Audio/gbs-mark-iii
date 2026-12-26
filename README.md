# Bandive Great British Spring Mark III — v1.1.0

![Bandive GBS Mark III Interface](screenshot.png)

## 🇫🇷 Français

Émulation logicielle open-source (VST3, Audio Unit et Application autonome macOS Universal Binary) de la réverbération à ressorts analogique britannique **Bandive Great British Spring (GBS) Mark III**, distribuée sous licence **GNU GPLv3**.

### À propos de la machine d'origine
Produite en Angleterre au **début des années 1980 (vers 1981–1982)** par la société britannique **Bandive Ltd.**, la **Great British Spring Mark III** est une réverbération électromécanique stéréo devenue culte en studio pour son grain organique et sa largeur stéréo naturelle. Reconnaissable à son châssis cylindrique en PVC noir de 4 pieds (~1,22 m) sérigraphié d'ondes sinusoïdales blanches, elle renferme deux réservoirs parallèles de trois ressorts longs Accutronics pilotés par une électronique discrète à amplificateurs opérationnels NE5532 et connecteurs XLR symétriques.

### Téléchargement & Installation macOS (`GBS-Mark-III-v1.1.0-macOS.pkg`)
Téléchargez l'installeur depuis la section [**Releases**](https://github.com). Compatible nativement avec les processeurs **Apple Silicon (`arm64`)** et **Intel (`x86_64`)** (macOS 11.0 ou supérieur) :
* **Plugin VST3** : `/Library/Audio/Plug-Ins/VST3/GBS Mark III.vst3`
* **Plugin Audio Unit (AU)** : `/Library/Audio/Plug-Ins/Components/GBS Mark III.component` (Logic Pro, GarageBand, etc.)
* **Application autonome** : `/Applications/GBS Mark III.app`

> **Note Gatekeeper macOS :** Lors de la première ouverture de l'installeur `.pkg`, faites **Clic droit > Ouvrir** pour autoriser son exécution.

### Modélisation physique et électronique
* **Étage d'entrée & Transformateurs XLR** : Modélisation par *Wave Digital Filters (WDF)* de l'étage d'attaque **NE5532**, hystérésis magnétique dépendante de la fréquence et dérive thermique dynamique avec **suréchantillonnage 4x** sans repliement spectral.
* **Double réservoir à ressorts Accutronics (True Stereo)** : Deux canaux indépendants de 3 ressorts longs avec double chaîne de dispersion (60 filtres All-Pass transversaux + 16 filtres de torsion par ressort), micro-modulation thermo-mécanique et tolérance matérielle inter-canaux (+3,5 %).
* **Acoustique du châssis & Plancher de bruit** : Résonateur acoustique interne accordé sur le tube PVC de 4 pieds (~140 Hz), diaphonie inter-canaux (2 %) et réglage **Analog Noise** calibré jusqu'à `-65 dB` avec composante secteur `50 Hz`.
* **Fonction Spring Crash [C1]** : Simulation physique d'un choc mécanique sur le boîtier déclenchable à la souris, par automation ou via la note **MIDI C1 (Note 36)** avec sensibilité à la vélocité.

### Compilation depuis les sources (macOS)
#### Prérequis
* **macOS 11.0+** avec les outils de ligne de commande Xcode (`xcode-select --install`)
* **CMake 3.22+** (`brew install cmake`) et **Git**

#### Étapes de compilation
```bash
# 1. Cloner le dépôt et télécharger le framework JUCE (v8.0.4)
git clone https://github.com
cd gbs-mark-iii
git clone --depth 1 --branch 8.0.4 https://github.com

# 2. Configurer et compiler les binaires Universal Binary (arm64 + x86_64)
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j\$(sysctl -n hw.ncpu)

# 3. Installer l'application autonome et signer les binaires localement
cp -R "build/GBS_MarkIII_artefacts/Release/Standalone/GBS Mark III.app" "/Applications/GBS Mark III.app"
codesign --force --deep --sign - "\$HOME/Library/Audio/Plug-Ins/VST3/GBS Mark III.vst3"
codesign --force --deep --sign - "\$HOME/Library/Audio/Plug-Ins/Components/GBS Mark III.component"
codesign --force --deep --sign - "/Applications/GBS Mark III.app"
killall -9 AudioComponentRegistrar 2>/dev/null || true
```

---

## 🇬🇧 English

Open-source component-level and physical modeling emulation (VST3, Audio Unit, and Standalone macOS Universal Binary) of the vintage British **Bandive Great British Spring (GBS) Mark III** stereo spring reverb, released under the **GNU GPLv3** license.

### About the Original Hardware
Manufactured in England in the **early 1980s (circa 1981–1982)** by the British company **Bandive Ltd.**, the **Great British Spring Mark III** is an electromechanical true-stereo spring reverb unit prized in recording studios for its organic metallic texture and wide stereo image. Instantly recognizable by its 4-foot (~1.22 m) black PVC cylindrical housing screen-printed with white sine waves, the unit houses two parallel three-spring Accutronics tanks driven by NE5532 op-amp circuitry with balanced XLR I/O.

### Download & macOS Installation (`GBS-Mark-III-v1.1.0-macOS.pkg`)
Download the installer from the [**Releases**](https://github.com) page. Native Universal Binary for **Apple Silicon (`arm64`)** and **Intel (`x86_64`)** Macs (macOS 11.0 or later):
* **VST3 Plugin**: `/Library/Audio/Plug-Ins/VST3/GBS Mark III.vst3`
* **Audio Unit (AU) Plugin**: `/Library/Audio/Plug-Ins/Components/GBS Mark III.component` (Logic Pro, GarageBand, etc.)
* **Standalone Application**: `/Applications/GBS Mark III.app`

> **macOS Gatekeeper Note:** On first launch, **Right-click > Open** the `.pkg` installer to bypass the unidentified developer prompt.

### Circuit & Physical Modeling Features
* **Input Stage & XLR Transformers**: *Wave Digital Filter (WDF)* modeling of the **NE5532** driver stage, frequency-dependent magnetic core hysteresis, and thermal bias drift running at **4x oversampling** for alias-free saturation.
* **Dual Accutronics Spring Tanks (True Stereo)**: Two independent channels of 3 long springs featuring coupled transverse (60 All-Pass filters) and torsional (16 All-Pass filters) dispersion chains, subtle thermo-mechanical flutter, and +3.5% channel component tolerance offset.
* **PVC Tube Acoustics & Noise Floor**: Internal acoustic resonator tuned to the 4-foot PVC enclosure (~140 Hz), mechanical crosstalk (2%), and a calibrated **Analog Noise** control down to `-65 dB` with `50 Hz` UK mains hum.
* **Spring Crash [C1]**: Real-time mechanical tank impact triggerable via GUI button, DAW automation, or **MIDI Note C1 (Note 36)** with velocity response.

### Building from Source (macOS)
#### Prerequisites
* **macOS 11.0+** with Xcode Command Line Tools (`xcode-select --install`)
* **CMake 3.22+** (`brew install cmake`) and **Git**

#### Build Steps
```bash
# 1. Clone the repository and fetch JUCE (v8.0.4)
git clone https://github.com
cd gbs-mark-iii
git clone --depth 1 --branch 8.0.4 https://github.com

# 2. Configure and build Universal Binaries (arm64 + x86_64)
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j\$(sysctl -n hw.ncpu)

# 3. Copy the Standalone app and ad-hoc sign all targets
cp -R "build/GBS_MarkIII_artefacts/Release/Standalone/GBS Mark III.app" "/Applications/GBS Mark III.app"
codesign --force --deep --sign - "\$HOME/Library/Audio/Plug-Ins/VST3/GBS Mark III.vst3"
codesign --force --deep --sign - "\$HOME/Library/Audio/Plug-Ins/Components/GBS Mark III.component"
codesign --force --deep --sign - "/Applications/GBS Mark III.app"
killall -9 AudioComponentRegistrar 2>/dev/null || true
```

## Licence / License
Distribué sous licence **GNU General Public License v3.0 (GPLv3)** — voir le fichier [LICENSE](LICENSE).
