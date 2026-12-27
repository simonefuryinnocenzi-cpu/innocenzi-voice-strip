# Innocenzi Voice Strip

Channel strip per la voce, in formato **Audio Unit (AU)** per Logic Pro
(più VST3 e Standalone). Costruita con JUCE.

## Catena del segnale

1. **Neve EQ** (stile 1073) — input, passa-alto, low shelf con frequenza
   selezionabile, banda media ampia e musicale, high shelf a 12 kHz,
   Drive di preamplificatore per il colore
2. **1176** — compressore FET a soglia fissa: si spinge con l'Input.
   Attack velocissimo (0,02–0,8 ms), release, ratio 4/8/12/20 e modo **ALL**
   (all-buttons-in, con saturazione extra), output
3. **LA-2A** — compressore ottico stile Teletronix: Peak Reduction e Gain,
   modi Compress/Limit, rilascio a due stadi come la cella T4
4. **De-esser** — quantità, frequenza (4–10 kHz) e range massimo di riduzione
5. **Limiter** — input, ceiling e release, attacco istantaneo

Preset inclusi: **Clean**, **Grunge Vocal** (1176 in ALL), **Intimate**.
Meter di gain reduction separati per 1176, LA-2A e limiter.
Tutti i parametri sono automatizzabili in Logic e salvati nel progetto.

## Compilare sul Mac

Serve Xcode (gratis dal Mac App Store) e CMake (`brew install cmake`).

```bash
cd InnocenziVoiceStrip
cmake -B build -G Xcode
cmake --build build --config Release
```

Il plugin AU compilato si trova in:
`build/InnocenziVoiceStrip_artefacts/Release/AU/Innocenzi Voice Strip.component`

## Installare in Logic Pro

Copia `Innocenzi Voice Strip.component` in:

```
~/Library/Audio/Plug-Ins/Components/
```

Poi riavvia Logic Pro (o fai la scansione da *Impostazioni > Gestione plug-in*).
Lo trovi negli insert audio come **Innocenzi > Innocenzi Voice Strip**.

> Nota: il plugin non è firmato né notarizzato (serve un account Apple Developer
> a pagamento). Per uso personale sul tuo Mac funziona; se macOS lo blocca,
> rimuovi la quarantena con:
> `xattr -dr com.apple.quarantine "~/Library/Audio/Plug-Ins/Components/Innocenzi Voice Strip.component"`

## Compilare senza Mac (GitHub Actions)

Il workflow `.github/workflows/build-macos.yml` compila il plugin su un Mac
virtuale GitHub e produce uno zip scaricabile dagli artefatti dell'azione.
Basta caricare questa cartella in un repository GitHub e avviare l'azione
"Build macOS plugin".

> Build Intel per macOS 10.13 High Sierra e Logic Pro X.


