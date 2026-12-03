[**Download en uitleg: dutchpuma.github.io/VocalRack →**](https://dutchpuma.github.io/VocalRack/)

**Download (nu gratis):** [Vocal Rack 0.1.4 voor macOS](https://github.com/DutchPuma/VocalRack/releases/tag/v0.1.4) — VST3, AU en Standalone, universeel. Geen account of sleutel nodig.

# Vocal Rack

Alles-in-één vocal plugin (VST3 / AU / Standalone), gebouwd met JUCE.

**Keten:** Input → Gate → EQ → De-Esser → Multiband Compressor → Saturation → Doubler → Delay → Reverb → Output

## Bouwen op je Mac

Wat je nodig hebt (één keer installeren):

```bash
xcode-select --install     # Apple's compiler
brew install cmake         # buildtool
```

Dan in Terminal:

```bash
cd "/Volumes/ssd/dev/fl vst's/vocal rack"   # of waar je de map hebt neergezet
./build.sh            # snel, om te testen
# ./build.sh --release   # Apple Silicon + Intel, voor delen (duurt lang)
```

Het script gebruikt je JUCE-map in `~/JUCE`. Staat JUCE ergens anders: `./build.sh /pad/naar/JUCE`.
Na het bouwen staat de plugin meteen in `~/Library/Audio/Plug-Ins/` (VST3 en AU).

**FL Studio:** Options → Manage plugins → Find more plugins (scan). Daarna staat *Vocal Rack* tussen je effecten.
**Logic:** werkt via de AU-versie. Zie je hem niet? `killall -9 AudioComponentRegistrar` en Logic opnieuw starten.

## Installer maken (om de plugin te delen)

**Mac (.pkg):**

```bash
./installer/mac/make_installer.sh
```

Je krijgt dan `dist/VocalRack-0.1.4-mac.pkg`. Daarin kiest de gebruiker zelf wat hij installeert: VST3, AU en/of de Standalone-app.
Zonder Apple Developer-account ($99 per jaar) is de installer niet ondertekend. Anderen openen hem dan met **rechtermuisklik → Open**.
Met een account zet je `DEV_ID_APP`, `DEV_ID_INSTALLER` en `NOTARY_PROFILE` (zie bovenaan het script). Dan verschijnt er geen waarschuwing.

**Windows (.exe):** bouw de plugin op Windows en open dan `installer/windows/VocalRack.iss` in [Inno Setup](https://jrsoftware.org). Klik op *Compile*. Dat levert `dist/VocalRack-0.1.4-Windows-Setup.exe` op.

## Versie

De versie staat op één plek: de `project(...VERSION...)`-regel in `CMakeLists.txt`. Elke commit
hoogt de patch met 0.0.1 op; de pre-commit hook (`.githooks/pre-commit` → `scripts/version.sh --bump`)
zet de installer, de README en `docs/index.html` meteen gelijk en staget ze. De installer leest de
versie uit `CMakeLists.txt`, dus je hoeft nergens anders meer aan te komen.

Werk je alleen tekst in dezelfde release bij (zoals de site), dan sla je de bump over met
`SKIP_VERSION_BUMP=1 git commit ...`. De hook laat de versie dan staan.

Eenmalig aanzetten na een clone:

```bash
git config core.hooksPath .githooks
```

Zelf een versie zetten, of alleen controleren of alles gelijk staat:

```bash
./scripts/version.sh --set 0.2.0
./scripts/version.sh
```

Een commit zonder ophogen (bijvoorbeeld voor deze tooling zelf, of een merge):
`SKIP_VERSION_BUMP=1 git commit -m "..."`. De hook slaat ook vanzelf over als er alleen
versiebestanden in de commit zitten, zodat een handmatige bump niet dubbel telt.

## Testen voor je deelt

```bash
./test_pluginval.sh
```

Download (eenmalig) pluginval en test de VST3 en AU zoals een DAW dat doet. Pas als alles *GESLAAGD* is, maak je de installer.

## Wat doet elk deel?

| Module | Knoppen | Tip |
|---|---|---|
| **Gate** | Threshold, Range, Release + GR-meter | Haalt ademhaling, koptelefoon-lek en ruis tussen je zinnen weg. Zet Threshold net boven de ruis (in een stil stuk). Range = hoeveel zachter (20 dB is natuurlijk, 60 dB is helemaal stil). Staat standaard uit. |
| **EQ** | Links een grafiek met 7 bolletjes, rechts een channel strip met gekleurde knoppen: **HP/LP** (zilver), **LF** (goud), **LMF** (rood), **MF** (wit), **HMF** (licht goud), **HF** (licht rood) en **I/O** (Input, Output, IN = EQ aan/uit). Bolletjes en knoppen hebben dezelfde kleur en bewegen samen mee. Met **KNOBS / FADERS** (rechtsboven in de EQ) wissel je naar schuifbalken zoals Parametric EQ 2: per band een gain-fader met FREQ, Q en ON eronder, plus Input/Output-faders. Bovenaan elke fader-kolom (of met **rechtsklik** op een bolletje) kies je het **filtertype**: Low Cut, Low Shelf, Bell, Notch, Band Pass, High Shelf of High Cut. Bij types zonder gain wordt de fader grijs. | **Slepen** = frequentie en gain. **Scrollen** op een bolletje = Q (breedte). **Dubbelklik** = band aan/uit. **Rechtsklik** = menu (filtertype, aan/uit, reset). **Alt-klik** = terug naar standaard. Een uitgeschakelde band (hol bolletje) gaat vanzelf aan als je hem sleept. **Solo:** klik op **S** bij een band (KNOBS of FADERS), of rechtsklik → Solo, en je hoort alleen het frequentiegebied van die band; in de grafiek wordt de rest donker. **Shift + slepen** op een bolletje = solo zolang je vasthoudt: sleep heen en weer om vervelende frequenties te vinden, laat los en zet de band daar omlaag. Solo gaat uit als je het venster sluit en komt niet in presets. Tip: Low Cut rond 80–120 Hz, Bell rond 250–400 Hz iets omlaag. |
| **De-Esser** | Freq, Threshold, Range, Listen | Zet **Listen** aan en draai Freq tot je vooral de "s"-klanken hoort. Zet Listen uit en verlaag Threshold tot de meter bij een "s" 3–6 dB laat zien. |
| **Multiband** | Ingedeeld zoals Fruity Multiband Compressor. Links **LIMITER**, **MIX** en **GAIN**. In het midden een grafiek met de drie banden (rood/goud/wit) en daaronder per band **FROM** en **TO**. Rechts per band: **A / M / B** (actief / mute / bypass), **THRES, RATIO, KNEE, ATT, REL, GAIN** en een GR-meter. | Elke band heeft een **eigen begin en eind**: banden mogen elkaar raken, overlappen (die frequenties worden dan door beide gecomprimeerd) of een gat laten (daar wordt niets gecomprimeerd). In de grafiek pak je het eind van een band bovenaan en het begin onderaan; **Shift + slepen** neemt randen mee die op dezelfde plek liggen. Zonder compressie verandert het geluid helemaal niet. **MIX** = parallelle compressie. |
| **Saturation** | Type (Tape/Tube), Drive, Tone, Mix, Out | Tape = zacht en rond, Tube = warmer. Drive voegt verzadiging toe zonder dat het zachte deel luider wordt (auto-gain). Tone haalt scherpte weg. Werkt met 2x oversampling. Staat standaard uit. |
| **Doubler** | Amount, Width, Detune | Maakt van één take een brede "gedubbelde" stem: twee licht verschoven kopieën links en rechts, de echte stem blijft in het midden. Detune = hoeveel de kopieën zweven. Staat standaard uit. |
| **Delay** | Time, Note, Sync, Feedback, High Cut, Ping-Pong, Level | Met Sync aan volgt hij het tempo van je project. Level werkt als een send: de droge stem blijft 100%. **Duck** maakt de echo's zachter terwijl je zingt; in de pauzes komen ze terug. |
| **Reverb** | Pre-Delay, Size, Damping, Width, Low Cut, Level | Pre-Delay 20–40 ms houdt de stem vooraan. Low Cut haalt modder uit de galm. **Duck** doet hetzelfde als bij de delay. |

Elke module heeft rechtsboven een aan/uit-schakelaar. Dubbelklik op een knop zet hem terug naar de standaardwaarde.

**Header:** de knop **Preset** opent het presetmenu van de hele rack (fabriek: Rap Lead, R&B Lead, Podcast / Spraak, Backing Vocals, Lo-Fi Telefoon, Melodic Trap, Airy Pop, Opname schoonmaken). Je kunt dezelfde preset ook opnieuw kiezen om terug te gaan naar het begin. **A / B** wisselt tussen twee instellingen om te vergelijken; **A > B** kopieert de huidige naar de andere. A en B worden in je project bewaard. **IN / OUT**-meters laten het niveau zien; het lampje rechts wordt rood als je boven 0 dB komt.

**Presets:** de hele rack én elke module (Gate, EQ, De-Esser, Multiband, Saturation, Doubler, Delay, Reverb) heeft een presetmenu (knop **PRESETS** in de kop van elke sectie). In elk menu:
- **Fabriek**: kant-en-klare startpunten
- **Mijn presets**: je eigen opgeslagen presets
- **Opslaan als...**: huidige instelling als preset bewaren (een modulepreset bewaart alleen die module)
- **Laden uit bestand...** en **Presets-map openen** (om te hernoemen, verwijderen of te delen)

Presets staan in `~/Library/Application Support/VocalRack/Presets` (Mac) of `%APPDATA%\VocalRack\Presets` (Windows): `.vrpreset` voor de hele rack, `.vrmod` per module in een eigen submap. Een modulepreset laden verandert alleen die module.

**Low Cut / High Cut 12, 24, 48:** bij het filtertype (bovenaan een fader-kolom of rechtsklik op een bolletje) kies je hoe steil een cut is, in dB per octaaf. 24 of 48 haalt rommel en plofklanken onderin weg zonder dat je stem dunner klinkt. De Q-knop werkt bij steile cuts als "resonantie" (0.71 = netjes plat).

**Ø (phase flip):** draait de polariteit van het signaal om. Handig als dezelfde stem met meerdere microfoons is opgenomen en het hol of dun klinkt.

**AUTO GAIN:** houdt de output even luid als wat er binnenkomt (gemeten over een paar seconden, stilte telt niet mee). Zo hoor je bij A/B of bypass of de rack het echt beter maakt, en niet alleen harder. Op de knop zie je hoeveel er wordt bijgesteld. Output blijft daarna nog als laatste regelaar werken.

**Spectrum-analyzer:** in de EQ-grafiek zie je live het geluid na de EQ (grijs vlak achter de curve).

**Venstergrootte:** sleep de hoek rechtsonder, of kies rechtsboven *Size* (60–150%). Alles schaalt mee en de grootte wordt in je project onthouden.

## Mappen

```
CMakeLists.txt          buildinstellingen
build.sh                bouwscript voor de Mac
test_pluginval.sh       test de plugin met pluginval
Source/
  Parameters.h          alle knoppen + standaardwaarden
  PluginProcessor.*     de audioketen
  PluginEditor.*        de UI
  LookAndFeel.h         kleuren en knop-stijl
  DSP/                  de vijf effecten, elk in een eigen bestand
```

## Later: Windows

De code is niet Mac-specifiek. Op Windows bouw je met Visual Studio 2022 + CMake:

```bat
cmake -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
```

Dat levert een `.vst3` op die je in een installer (je hub) kunt stoppen.
