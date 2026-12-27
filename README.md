# Bandive Great British Spring Mark III — v1.4.0

![Bandive GBS Mark III Interface](screenshot.png)

## 🇫🇷 Français

Émulation logicielle open-source (**macOS Universal Binary** et **Windows x64** — VST3, Audio Unit et Application autonome) de la réverbération à ressorts analogique britannique **Bandive Great British Spring (GBS) Mark III**, distribuée sous licence **GNU GPLv3**.

### À propos de la machine d'origine
Produite en Angleterre au **début des années 1980 (vers 1981–1982)** par la société britannique **Bandive Ltd.**, la **Great British Spring Mark III** est une réverbération électromécanique stéréo devenue culte en studio pour son grain organique et sa largeur stéréo naturelle. Reconnaissable à son châssis cylindrique en PVC noir de 4 pieds (~1,22 m) sérigraphié d'ondes sinusoïdales blanches, elle renferme deux réservoirs parallèles de trois ressorts longs Accutronics pilotés par une électronique discrète à amplificateurs opérationnels NE5532 et connecteurs XLR symétriques.

### Téléchargement & Installation (macOS & Windows)
Téléchargez les binaires précompilés depuis la section [**Releases**](https://github.com) :

####  macOS (`GBS-Mark-III-v1.4.0-macOS.pkg` — Apple Silicon `arm64` & Intel `x86_64`, macOS 11.0+)
* **Plugin VST3** : `/Library/Audio/Plug-Ins/VST3/GBS Mark III.vst3`
* **Plugin Audio Unit (AU)** : `/Library/Audio/Plug-Ins/Components/GBS Mark III.component` (Logic Pro, GarageBand, etc. — certifié `auval`)
* **Application autonome** : `/Applications/GBS Mark III.app`
* > *Note Gatekeeper : lors de la première ouverture du `.pkg`, faites **Clic droit > Ouvrir**.*

#### ⊞ Windows (`GBS-Mark-III-v1.4.0-Windows-x64.zip` — Windows 10/11 64-bit)
* **Plugin VST3** : Copiez `VST3/GBS Mark III.vst3` dans `C:\Program Files\Common Files\VST3\`
* **Application autonome** : Exécutez directement `GBS Mark III.exe`

### Modélisation physique et électronique (Architecture v1.4.0)
* **Physique avancée des 6 ressorts Accutronics (SIMD 128 bits)** : Deux canaux indépendants de 3 ressorts longs avec **matrice de couplage inter-ressorts 3×3 (Householder FDN)**, **saturation magnétique asymétrique** des aimants de réception, **modulation dynamique de dispersion** par la tension des spires, **micro-réflexions des crochets de suspension** (`2,1 – 5,4 ms`) et 456 filtres All-Pass vectorisés en `ARM NEON` / `Intel SSE`.
* **Jonction WDF série 3 ports & Transformateurs XLR** : Modélisation *Wave Digital Filter (WDF)* de l'étage d'attaque (`120 Ω`, condensateur `10 µF` et inductance de bobine d'excitation `22 mH`), couplée à une **hystérésis magnétique de Langevin** avec **suréchantillonnage 4x** sans repliement spectral.
* **Comportement dynamique NE5532** : Simulation du *Slew Rate Limiting*, du *Power Supply Rail Sag* (`±20 V`) et de la dérive thermique des jonctions.
* **Acoustique du châssis, Bobines & Plancher de bruit** : Résonance RLC des bobines de réception (`3,6 kHz`), résonateur interne du tube PVC (`140 Hz`), diaphonie mécanique (`2 %`) et réglage **Analog Noise** calibré jusqu'à `-65 dB` avec composante secteur `50 Hz`.
* **Ergonomie Studio** : **6 presets d'usine intégrés**, égaliseur post-réverbération (**Low Cut** `40–500 Hz` / **High Cut** `1,5–12 kHz`), lissage **`SmoothedValue` (20 ms)** sur tous les paramètres et déclenchement **Spring Crash [C1]** via souris, automation ou **MIDI Note 36**.

---

## 🇬🇧 English

Open-source component-level and physical modeling emulation (**macOS Universal Binary** and **Windows x64** — VST3, Audio Unit, and Standalone) of the vintage British **Bandive Great British Spring (GBS) Mark III** stereo spring reverb, released under the **GNU GPLv3** license.

### About the Original Hardware
Manufactured in England in the **early 1980s (circa 1981–1982)** by the British company **Bandive Ltd.**, the **Great British Spring Mark III** is an electromechanical true-stereo spring reverb unit prized in recording studios for its organic metallic texture and wide stereo image. Instantly recognizable by its 4-foot (~1.22 m) black PVC cylindrical housing screen-printed with white sine waves, the unit houses two parallel three-spring Accutronics tanks driven by NE5532 op-amp circuitry with balanced XLR I/O.

### Download & Installation (macOS & Windows)
Download the precompiled binaries from the [**Releases**](https://github.com) page:

####  macOS (`GBS-Mark-III-v1.4.0-macOS.pkg` — Apple Silicon `arm64` & Intel `x86_64`, macOS 11.0+)
* **VST3 Plugin**: `/Library/Audio/Plug-Ins/VST3/GBS Mark III.vst3`
* **Audio Unit (AU) Plugin**: `/Library/Audio/Plug-Ins/Components/GBS Mark III.component` (Logic Pro, GarageBand, etc. — `auval` validated)
* **Standalone Application**: `/Applications/GBS Mark III.app`
* > *Gatekeeper Note: On first launch, **Right-click > Open** the `.pkg` installer.*

#### ⊞ Windows (`GBS-Mark-III-v1.4.0-Windows-x64.zip` — Windows 10/11 64-bit)
* **VST3 Plugin**: Copy `VST3/GBS Mark III.vst3` into `C:\Program Files\Common Files\VST3\`
* **Standalone Application**: Run `GBS Mark III.exe` directly

### Circuit & Physical Modeling Features (v1.4.0 Architecture)
* **Advanced 6-Spring Physical Modeling (128-bit SIMD)**: Two independent channels of 3 long Accutronics springs featuring a **3×3 Householder FDN inter-spring coupling matrix**, **asymmetric magnetic pickup saturation**, **envelope-driven coil tension dispersion modulation**, **suspension hook micro-reflections** (`2.1 – 5.4 ms`), and 456 dispersive All-Pass filters vectorized via `ARM NEON` / `Intel SSE`.
* **3-Port Series WDF Junction & XLR Transformers**: *Wave Digital Filter (WDF)* modeling of the driver stage (`120 Ω` source, `10 µF` coupling cap, and `22 mH` driver coil inductance), paired with **Langevin magnetic hysteresis** running at **4x oversampling** for alias-free saturation.
* **NE5532 Op-Amp Dynamics**: Models *Slew Rate Limiting*, *Power Supply Rail Sag* (`±20 V`), and thermal junction drift.
* **Tube Acoustics, Pickup Coils & Noise Floor**: Output pickup coil RLC resonance (`3.6 kHz`), internal 4-foot PVC tube resonator (`140 Hz`), mechanical crosstalk (`2%`), and calibrated **Analog Noise** down to `-65 dB` with `50 Hz` UK mains hum.
* **Studio Workflow**: **6 built-in factory presets**, post-reverb **Low Cut** (`40–500 Hz`) & **High Cut** (`1.5–12 kHz`) filters, **`SmoothedValue` (20 ms)** parameter smoothing, and real-time **Spring Crash [C1]** triggerable via GUI, DAW automation, or **MIDI Note 36**.

## Licence / License
Distribué sous licence **GNU General Public License v3.0 (GPLv3)** — voir le fichier [LICENSE](LICENSE).
