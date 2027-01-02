# Bandive Great British Spring Mark III — v1.5.0

![Bandive GBS Mark III Interface](screenshot.png)

## 🇫🇷 Français

Émulation logicielle open-source (**macOS Universal Binary** et **Windows x64** — VST3, Audio Unit et Application autonome) de la réverbération à ressorts analogique britannique **Bandive Great British Spring (GBS) Mark III**, distribuée sous licence **GNU GPLv3**.

### À propos de la machine d'origine
Produite en Angleterre au **début des années 1980 (vers 1981–1982)** par la société britannique **Bandive Ltd.**, la **Great British Spring Mark III** est une réverbération électromécanique stéréo devenue culte en studio pour son grain organique et sa largeur stéréo naturelle. Reconnaissable à son châssis cylindrique en PVC noir de 4 pieds (~1,22 m) sérigraphié d'ondes sinusoïdales blanches, elle renferme deux réservoirs parallèles de trois ressorts longs Accutronics pilotés par une électronique discrète à amplificateurs opérationnels NE5532 et connecteurs XLR symétriques.

### Téléchargement & Installation (macOS & Windows)
Téléchargez les binaires précompilés depuis la section [**Releases**](https://github.com) :

####  macOS (`GBS-Mark-III-v1.5.0-macOS.pkg` — Apple Silicon `arm64` & Intel `x86_64`, macOS 11.0+)
* **Plugin VST3** : `/Library/Audio/Plug-Ins/VST3/GBS Mark III.vst3`
* **Plugin Audio Unit (AU)** : `/Library/Audio/Plug-Ins/Components/GBS Mark III.component` *(Certifié Apple `auval`)*
* **Application autonome** : `/Applications/GBS Mark III.app`
* > *Note Gatekeeper : lors de la première ouverture du `.pkg`, faites **Clic droit > Ouvrir**.*

#### ⊞ Windows (`GBS-Mark-III-v1.5.0-Windows-x64.zip` — Windows 10/11 64-bit)
* **Plugin VST3** : Copiez `VST3/GBS Mark III.vst3` dans `C:\Program Files\Common Files\VST3\`
* **Application autonome** : Exécutez directement `GBS Mark III.exe`

### Modélisation physique et électronique (Architecture v1.5.0)
* **Réseau de diffusion dense & Matrice FDN Householder 4×4** : Cascade de **6 diffuseurs All-Pass d'entrée** couplée à une matrice unitaire Householder 4×4 à dispersion All-Pass par spire, offrant une queue de réverbération ample et continue sans écho répétitif.
* **Calibration acoustique RT₆₀ & Damping exponentiel** : Réglage **Spring Decay** calibré de `0,5 s` à `4,8 s` et amortissement haute fréquence **Damping** à courbe exponentielle naturelle.
* **Modulation chaotique quadratique du Spring Crash [C1]** : Double oscillation chaotique (`19,3 Hz` + `31,7 Hz`) avec courbe d'attaque quadratique souple et filtrage passe-bande reproduisant l'entrechoquement élastique des spires dans le tube PVC (déclenchable à la souris, par automation ou via **MIDI Note 36**).
* **Jonction WDF série 3 ports & Transformateurs XLR** : Modélisation *Wave Digital Filter (WDF)* de l'étage d'attaque (`120 Ω`, condensateur `10 µF` et inductance de bobine `22 mH`), couplée à une **hystérésis magnétique de Langevin** avec **suréchantillonnage 4x** et comportement dynamique **NE5532** (*Slew Rate* + *Rail Sag* `±20 V`).
* **Ergonomie Studio & Optimisation CPU** : **6 presets d'usine intégrés**, égaliseur post-réverbération (**Low Cut** `40–500 Hz` / **High Cut** `1,5–12 kHz`), lissage **`SmoothedValue` (20 ms)** sur tous les potentiomètres, réglage **Analog Noise** (`-65 dB` / `50 Hz`) et approximations mathématiques haute performance (Padé/Lambert, tampons puissance de 2).

---

## 🇬🇧 English

Open-source component-level and physical modeling emulation (**macOS Universal Binary** and **Windows x64** — VST3, Audio Unit, and Standalone) of the vintage British **Bandive Great British Spring (GBS) Mark III** stereo spring reverb, released under the **GNU GPLv3** license.

### About the Original Hardware
Manufactured in England in the **early 1980s (circa 1981–1982)** by the British company **Bandive Ltd.**, the **Great British Spring Mark III** is an electromechanical true-stereo spring reverb unit prized in recording studios for its organic metallic texture and wide stereo image. Instantly recognizable by its 4-foot (~1.22 m) black PVC cylindrical housing screen-printed with white sine waves, the unit houses two parallel three-spring Accutronics tanks driven by NE5532 op-amp circuitry with balanced XLR I/O.

### Download & Installation (macOS & Windows)
Download the precompiled binaries from the [**Releases**](https://github.com) page:

####  macOS (`GBS-Mark-III-v1.5.0-macOS.pkg` — Apple Silicon `arm64` & Intel `x86_64`, macOS 11.0+)
* **VST3 Plugin**: `/Library/Audio/Plug-Ins/VST3/GBS Mark III.vst3`
* **Audio Unit (AU) Plugin**: `/Library/Audio/Plug-Ins/Components/GBS Mark III.component` *(Apple `auval` validated)*
* **Standalone Application**: `/Applications/GBS Mark III.app`
* > *Gatekeeper Note: On first launch, **Right-click > Open** the `.pkg` installer.*

#### ⊞ Windows (`GBS-Mark-III-v1.5.0-Windows-x64.zip` — Windows 10/11 64-bit)
* **VST3 Plugin**: Copy `VST3/GBS Mark III.vst3` into `C:\Program Files\Common Files\VST3\`
* **Standalone Application**: Run `GBS Mark III.exe` directly

### Circuit & Physical Modeling Features (v1.5.0 Architecture)
* **Dense All-Pass Diffusion & 4×4 Householder FDN Matrix**: 6-stage input All-Pass diffuser network feeding a 4×4 unitary Householder Feedback Delay Network with per-line All-Pass coil dispersion for lush, continuous spring tails without slapback artifacts.
* **Acoustic RT₆₀ Calibration & Exponential Damping**: True logarithmic **Spring Decay** (`0.5 s` to `4.8 s`) paired with an exponential high-frequency **Damping** curve.
* **Chaotic Quadratic Spring Crash [C1]**: Dual-frequency chaotic modulation (`19.3 Hz` + `31.7 Hz`) with soft quadratic attack envelope and bandpass filtering emulating elastic coil collisions inside the 4-foot PVC enclosure (triggerable via GUI, DAW automation, or **MIDI Note 36**).
* **3-Port Series WDF Junction & XLR Transformers**: *Wave Digital Filter (WDF)* modeling of the driver stage (`120 Ω` source, `10 µF` coupling cap, and `22 mH` driver coil inductance), paired with **Langevin magnetic hysteresis** at **4x oversampling** and **NE5532** dynamics (*Slew Rate* + `±20 V` *Rail Sag*).
* **Studio Workflow & CPU Optimization**: **6 built-in factory presets**, post-reverb **Low Cut** (`40–500 Hz`) & **High Cut** (`1.5–12 kHz`) filters, **`SmoothedValue` (20 ms)** parameter smoothing, calibrated **Analog Noise** (`-65 dB` / `50 Hz`), and zero-loss Padé/Lambert math optimizations.

## Licence / License
Distribué sous licence **GNU General Public License v3.0 (GPLv3)** — voir le fichier [LICENSE](LICENSE).
