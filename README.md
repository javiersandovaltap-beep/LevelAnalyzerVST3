# LevelAnalyzerVST3

Plugin de analisis de nivel de audio en tiempo real (**Peak / RMS** con acondicionamiento por filtro **Biquad** y **balistica de caida**) desarrollado en **C++** con **JUCE** y **CMake**, validado contra referencias matematicas en **Python (NumPy/SciPy)** y probado en **FL Studio 24**.

> **Estado:** Fase 1 - Infraestructura CMake, esqueleto VST3/Standalone y motor DSP base.

## Estructura del Repositorio
- src/ - Codigo fuente C++ (PluginProcessor, PluginEditor y modulos DSP).
- tests/ - Pruebas unitarias C++.
- scripts/ - Generadores de senales y validacion matematica en Python.
- docs/ - Documentacion de arquitectura y comparativa ESP32 vs. JUCE.

## Compilacion (Windows / MSVC + Ninja)
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
