# JMB TRIAD

**Multiband Clipper + Harmonic Saturator** — Hardware 500-series inspired.

Parte del ecosistema **JMB Audio Labs** by [Juanma On The Beats](https://juanmaonthebeats.com.ar).

---

## ¿Qué hace?

JMB TRIAD es un clipper y saturador armónico multibanda de 3 bandas con la estética y filosofía del hardware **Serie 500**. Pensado para:

- **Baterías urbanas** (trap, reggaetón, RKT, hip-hop, pop urbano)
- **Buses de instrumentos** (percusión, synths, pads)
- **Mixbus** (master clipping + coloración armónica)

Cada banda es un **"módulo"** independiente, como si tuvieras 3 unidades de hardware 500-series conectadas en paralelo.

### Features principales

- **3 módulos** (Low / Mid / High) con control independiente
- **Clipper** por banda — threshold ajustable
- **Saturación armónica** por banda — drive + mix
- **Crossovers ajustables** (no fijos)
  - Low/Mid: 60 Hz – 500 Hz
  - Mid/High: 500 Hz – 10 kHz
- **Vúmetro analógico** calibrado a **+4 dBu = 0 VU** (sweet spot de referencia)
- **Input Gain** (±18 dB) — control de ganancia de entrada
- **Output Gain** (±18 dB) — control de gain staging
- **UI Zoom** (50%, 75%, 100%, 125%, 150%, 200%) — se adapta a tu pantalla

---

## Compatibilidad

| Plataforma | Formato | Arquitectura |
|---|---|---|
| **Windows 10/11** | VST3 | x64 |
| **macOS 10.13+** | VST3 | Universal (Intel + Apple Silicon) |

---

## Calibración de referencia

El plugin está diseñado alrededor del estándar **+4 dBu (nivel pro)** como punto dulce:

- **0 VU en el vúmetro** = **+4 dBu** analógico = **-18 dBFS** digital
- A ese nivel el DSP "vive" en su zona óptima de saturación/clipping
- Si tu señal entra demasiado baja o alta, usá el **Input Gain** para traerla a 0 VU

Este es el mismo criterio que usan los equipos profesionales (SSL, API, Neve, etc.) en el mundo analógico.

---

## Compilación

El plugin se compila automáticamente en GitHub Actions al hacer push a `main`.

Los artefactos (`.vst3` comprimidos) quedan en **Actions → último workflow → Artifacts**.

### Compilación local (opcional)

```bash
cmake -B build -S .
cmake --build build --config Release
```

El bundle resultante queda en `build/JMB_TRIAD_artefacts/Release/VST3/`.

---

## Instalación del VST3

### Windows
```
C:\Program Files\Common Files\VST3\
```

### macOS
```
/Library/Audio/Plug-Ins/VST3/
```

---

## Licencia

Software propietario. © Juanma On The Beats, 2026.
