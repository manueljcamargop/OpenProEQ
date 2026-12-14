# OpenProEQ

**Free & Open-Source VST3 / Standalone Parametric Equalizer** inspired by FabFilter Pro-Q, featuring a real-time Pre/Post FFT spectrum analyzer, **anti-aliasing oversampling (2x / 4x / 8x)** + Vicanek cramping-free filters, and an interactive **bilingual (ES / EN) Pedagogical Mode** for learning mixing and acoustics.

---

## Características / Features

- **24 Bandas Paramétricas Independientes / 24 Parametric Bands**:
  - Doble clic en el espectro para crear/eliminar bandas, arrastrar para Frecuencia/Ganancia, rueda del ratón para Q, clic derecho para menú contextual completo.
- **9 Tipos de Filtro / 9 Filter Types**:
  - `Bell`, `Low Shelf`, `High Shelf`, `Low Cut (HPF)`, `High Cut (LPF)`, `Notch`, `Band Pass`, `Tilt Shelf`, `Flat Tilt`.
- **Pendientes Variables / Variable Slopes**:
  - `6, 12, 18, 24, 36, 48 dB/oct` (etapas Butterworth en cascada de doble precisión 64-bit).
- **Posicionamiento Estéreo por Banda / Per-Band Stereo Placement**:
  - `Stereo`, `Left`, `Right`, `Mid`, `Side` (matriz M/S integrada).
- **Motor Anti-Aliasing y Sin Cramping / Anti-Aliasing Engine**:
  - **Oversampling seleccionable (`1x / 2x / 4x / 8x`)** con filtros polifásicos IIR de alta calidad (`juce::dsp::Oversampling`) para eliminar aliasing en modulaciones rápidas y evitar deformación (*cramping*) en agudos extremos (10–20 kHz).
  - Filtros **Vicanek Matched-Z** incluso en modo `1x` (latencia cero).
  - Suavizado de parámetros (`SmoothedValue`) libre de *zipper noise*.
- **Analizador de Espectro FFT en Tiempo Real / Real-Time FFT Analyzer**:
  - FFT de 4096 puntos con ventana Hann, modos `Pre`, `Post`, `Pre + Post`, `Peak Hold`, `Freeze` e inclinación de `4.5 dB/oct` (estilo Pro-Q).
  - Lectura en vivo de **Frecuencia · Nota Musical · dB** al pasar el cursor.
- **Controles Globales / Global Controls**:
  - `Output Gain (-24 a +24 dB)`, `Auto-Gain`, `Phase Invert (Ø)`, `Global Bypass`, `A / B` + `A>B`, `Undo / Redo`.
- **Modo Pedagógico Interactivo (ES / EN) / Interactive Pedagogical Mode**:
  - **7 Zonas de Frecuencia** superpuestas en el espectro (*Sub-Graves, Graves, Barro, Medios, Presencia, Brillo, Aire*) con consejos de mezcla.
  - **Guías por Instrumento** (*Voz, Bombo, Caja, Bajo, Guitarra Acústica, Master Bus*) con marcadores visuales y botón **Aplicar Ejemplo**.
  - **Coach en Vivo**: explica en español o inglés cada tipo de filtro, valor de Q, pendiente, M/S y el motor anti-aliasing mientras trabajas.

---

## Compilación / Building from Source

### Requisitos / Prerequisites
- CMake >= 3.22
- C++20 compiler (GCC 13+, Clang 15+, MSVC 2022, Xcode 14+)
- Ninja (recomendado)
- **Linux**: `libasound2-dev libfreetype6-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libgl1-mesa-dev libxcomposite-dev libcurl4-openssl-dev`

### Pasos / Build Steps

```bash
git clone https://github.com/manueljcamargop/OpenProEQ.git
cd OpenProEQ
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

El plugin VST3 se generará en `build/OpenProEQ_artefacts/Release/VST3/OpenProEQ.vst3`.

---

## Licencia / License

Distribuido bajo licencia **GNU General Public License v3.0 (GPLv3)** — software libre y de código abierto (compatible con JUCE 8 GPLv3).
