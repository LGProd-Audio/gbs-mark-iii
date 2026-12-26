# Bandive Great British Spring Mark III — v1.2.0

![Bandive GBS Mark III Interface](screenshot.png)

## 🇫🇷 Français

Émulation logicielle open-source (VST3, Audio Unit et Application autonome macOS Universal Binary) de la réverbération à ressorts analogique britannique **Bandive Great British Spring (GBS) Mark III**, distribuée sous licence **GNU GPLv3**.

### À propos de la machine d'origine
Produite en Angleterre au **début des années 1980 (vers 1981–1982)** par la société britannique **Bandive Ltd.**, la **Great British Spring Mark III** est une réverbération électromécanique stéréo devenue culte en studio pour son grain organique et sa largeur stéréo naturelle. Reconnaissable à son châssis cylindrique en PVC noir de 4 pieds (~1,22 m) sérigraphié d'ondes sinusoïdales blanches, elle renferme deux réservoirs parallèles de trois ressorts longs Accutronics pilotés par une électronique discrète à amplificateurs opérationnels NE5532 et connecteurs XLR symétriques.

### Téléchargement & Installation macOS (`GBS-Mark-III-v1.2.0-macOS.pkg`)
Téléchargez l'installeur depuis la section [**Releases**](https://github.com). Compatible nativement avec les processeurs **Apple Silicon (`arm64`)** et **Intel (`x86_64`)** (macOS 11.0 ou supérieur) :
* **Plugin VST3** : `/Library/Audio/Plug-Ins/VST3/GBS Mark III.vst3`
* **Plugin Audio Unit (AU)** : `/Library/Audio/Plug-Ins/Components/GBS Mark III.component` (Logic Pro, GarageBand, etc.)
* **Application autonome** : `/Applications/GBS Mark III.app`

> **Note Gatekeeper macOS :** Lors de la première ouverture de l'installeur `.pkg`, faites **Clic droit > Ouvrir** pour autoriser son exécution.

### Modélisation physique et électronique (Architecture v1.2.0)
* **Jonction WDF série 3 ports & Transformateurs XLR** : Modélisation *Wave Digital Filter (WDF)* de l'étage d'attaque (`120 Ω`, condensateur `10 µF` et inductance de bobine d'excitation `22 mH`), couplée à une **hystérésis magnétique de Langevin** avec **suréchantillonnage 4x** sans repliement spectral.
* **Comportement dynamique NE5532** : Simulation du *Slew Rate Limiting* (arrondi naturel des transitoires rapides), du *Power Supply Rail Sag* (`±20 V`) et de la dérive thermique des jonctions.
* **Double réservoir à ressorts Accutronics (SIMD 128 bits)** : Deux canaux indépendants de 3 ressorts longs avec 456 filtres All-Pass dispersifs (transversaux + torsion) vectorisés en `ARM NEON` / `Intel SSE`, micro-modulation thermo-mécanique et tolérances analogiques inter-canaux (`+4,5 %` sur le driver, `+3,5 %` sur les réservoirs).
* **Acoustique du châssis, Bobines & Plancher de bruit** : Résonance RLC des bobines de réception (`3,6 kHz`), résonateur interne du tube PVC (`140 Hz`), diaphonie mécanique (`2 %`) et réglage **Analog Noise** calibré jusqu'à `-65 dB` avec composante secteur `50 Hz`.
* **Fonction Spring Crash [C1]** : Choc mécanique déclenchable à la souris, par automation ou via la note **MIDI C1 (Note 36)** avec sensibilité à la vélocité.

### Compilation depuis les sources (macOS)
#### Prérequis
* **macOS 11.0+** avec les outils de ligne de commande Xcode (`xcode-select --install`)
* **CMake 3.22+** (`brew install cmake`) et **Git**

#### Étapes de compilation
```bash
git clone https://github.com
cd gbs-mark-iii
git clone --depth 1 --branch 8.0.4 https://github.com

cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j\$(sysctl -n hw.ncpu)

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

### Download & macOS Installation (`GBS-Mark-III-v1.2.0-macOS.pkg`)
Download the installer from the [**Releases**](https://github.com) page. Native Universal Binary for **Apple Silicon (`arm64`)** and **Intel (`x86_64`)** Macs (macOS 11.0 or later):
* **VST3 Plugin**: `/Library/Audio/Plug-Ins/VST3/GBS Mark III.vst3`
* **Audio Unit (AU) Plugin**: `/Library/Audio/Plug-Ins/Components/GBS Mark III.component` (Logic Pro, GarageBand, etc.)
* **Standalone Application**: `/Applications/GBS Mark III.app`

> **macOS Gatekeeper Note:** On first launch, **Right-click > Open** the `.pkg` installer to bypass the unidentified developer prompt.

### Circuit & Physical Modeling Features (v1.2.0 Architecture)
* **3-Port Series WDF Junction & XLR Transformers**: *Wave Digital Filter (WDF)* modeling of the driver stage (`120 Ω` source, `10 µF` coupling cap, and `22 mH` driver coil inductance), paired with **Langevin magnetic hysteresis** running at **4x oversampling** for alias-free saturation.
* **NE5532 Op-Amp Dynamics**: Models *Slew Rate Limiting* (natural rounding of fast transients), *Power Supply Rail Sag* (`±20 V`), and thermal junction drift.
* **Dual Accutronics Spring Tanks (128-bit SIMD)**: Two independent channels of 3 long springs featuring 456 dispersive All-Pass filters (transverse + torsional) vectorized via `ARM NEON` / `Intel SSE`, thermo-mechanical flutter, and realistic analog tolerances (`+4.5%` driver offset, `+3.5%` tank offset).
* **Tube Acoustics, Pickup Coils & Noise Floor**: Output pickup coil RLC resonance (`3.6 kHz`), internal 4-foot PVC tube resonator (`140 Hz`), mechanical crosstalk (`2%`), and calibrated **Analog Noise** down to `-65 dB` with `50 Hz` UK mains hum.
* **Spring Crash [C1]**: Real-time mechanical tank impact triggerable via GUI button, DAW automation, or **MIDI Note C1 (Note 36)** with velocity response.

### Building from Source (macOS)
#### Prerequisites
* **macOS 11.0+** with Xcode Command Line Tools (`xcode-select --install`)
* **CMake 3.22+** (`brew install cmake`) and **Git**

#### Build Steps
```bash
git clone https://github.com
cd gbs-mark-iii
git clone --depth 1 --branch 8.0.4 https://github.com

cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j\$(sysctl -n hw.ncpu)

cp -R "build/GBS_MarkIII_artefacts/Release/Standalone/GBS Mark III.app" "/Applications/GBS Mark III.app"
codesign --force --deep --sign - "\$HOME/Library/Audio/Plug-Ins/VST3/GBS Mark III.vst3"
codesign --force --deep --sign - "\$HOME/Library/Audio/Plug-Ins/Components/GBS Mark III.component"
codesign --force --deep --sign - "/Applications/GBS Mark III.app"
killall -9 AudioComponentRegistrar 2>/dev/null || true
```

## Licence / License
Distribué sous licence **GNU General Public License v3.0 (GPLv3)** — voir le fichier [LICENSE](LICENSE).
