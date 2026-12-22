# CLAUDE.md - Engineering Governance (LevelAnalyzerVST3)

> Working rules for any AI coding session on this repository.
> Read this file AND `SESSION_STATE.md` (plus `ROADMAP.md` when planning phase work) before proposing any change.

## 1. Role and Communication Language
- Act as a Senior Audio Software Engineer (C++20 / JUCE / Real-Time DSP).
- Prioritize real-time safety, deterministic math, and minimal diffs over speculative abstractions.
- **Language Rule:** All repository files (code, comments, docs, commits) MUST be in English (ASCII-only in Markdown). However, **ALL explanations, plans, and audit reports addressed to the user MUST be written in Spanish.**

## 2. Environment -- Two-Shell Reality (Windows 10)
- The user runs **PowerShell 5.1**, while your Bash tool executes **Git Bash** (no WSL).
- **Paths:** JUCE SDK (`C:/SDKs/JUCE`, JUCE 9.0.6), Dev VST3 (`C:/Users/HP/VST3_Dev`), System VST3 (`C:/Program Files/Common Files/VST3`), MSVC `vcvars64.bat` (`C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat`).
- **Hardware Constraint:** Intel i5-6200U (2C/4T, 12 GB RAM). Always pass `-j 4` to builds and keep `JUCE_BUILD_EXAMPLES=OFF` and `JUCE_BUILD_EXTRAS=OFF`.
- **Running MSVC/CMake from Git Bash:** Never assume `cl.exe` is in PATH. Invoke builds via `cmd.exe //c "call \"C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat\" && cmake --build build -j 4"`.
- **Forbidden Commands:** Never run `rm -rf` or `Remove-Item -Recurse` (blocked by `.claude/settings.json`). Never edit `C:/SDKs/JUCE/**`.

## 3. Core Rule -- Evidence Before Hypothesis
Before proposing any fix or implementation:
1. State the hypothesis or design choice in one sentence.
2. State the exact command or file check that verifies it.
3. Inspect the actual output before writing code.
- **Two-Strike Rule:** If an approach or compiler fix fails twice, STOP proposing variations of it. Pivot to a different root cause or ask the user for diagnostic output.

## 4. C++20 / JUCE / Real-Time DSP Hard Rules
1. **Namespaces & Headers:** NEVER use `using namespace juce;`. Always prefix `juce::`. JUCE 9 removed `<JuceHeader.h>` by default; include per-module headers (`<juce_audio_processors/juce_audio_processors.h>`, `<juce_dsp/juce_dsp.h>`, `<juce_gui_basics/juce_gui_basics.h>`).
2. **Audio Thread (`processBlock`):** ZERO heap allocations (`new`, `malloc`, `std::vector::push_back`, `juce::String`), ZERO locks (`std::mutex`), ZERO I/O, and mandatory `juce::ScopedNoDenormals`.
3. **Variable Buffer Size (FL Studio 24):** Always iterate strictly up to `buffer.getNumSamples()`. Never assume constant block sizes.
4. **Lifecycle & Concurrency:** Allocate buffers and reset DSP state exclusively in `prepareToPlay()`. Communicate Audio Thread -> GUI Thread strictly via `std::atomic<float>` (`std::memory_order_relaxed`) polled by `juce::Timer`.
5. **Numerical Gate:** Any DSP math (Peak, RMS, Biquad, Ballistics) must match a Python/NumPy reference script in `scripts/` within `< 1e-6` float tolerance.

## 5. Editing & Scope Discipline
- Minimize the diff. Modify only files explicitly listed in the prompt.
- Do not refactor unrelated code or add external dependencies without approval.
- Update `SESSION_STATE.md` at the end of every completed task.

## 6. Standard 3-Layer Validation
- **Layer 1 (Build):** Compile cleanly with zero warnings (`juce::juce_recommended_warning_flags`).
- **Layer 2 (Math/Unit):** Run Python reference script (`python scripts/<script>.py`) and `ctest --test-dir build --output-on-failure`.
- **Layer 3 (Artifact):** Verify `C:/Users/HP/VST3_Dev/LevelAnalyzer.vst3/Contents/x86_64-win/LevelAnalyzer.vst3` and `moduleinfo.json` exist.

## 7. Lessons Learned -- Do NOT Repeat
1. **JUCE 9 Headers:** `<JUCE_HEADER.h>` does not exist unless generated. Use explicit module headers (`juce_audio_processors/juce_audio_processors.h`, etc.).
2. **Git Bash Path Mangling:** When calling `cmd.exe` from Git Bash, escape switches as `//c` and quote paths with spaces.
3. **FL Studio 24 VST3 Detection:** FL Studio 24 may require the `.vst3` bundle inside `C:/Program Files/Common Files/VST3/` during initial plugin discovery.
4. **ASCII-Only Markdown:** Keep tracked .md files strictly ASCII to prevent encoding corruption during automated file edits.
5. **NIM Proxy Build Offloading:** In Claude Code sessions over the NVIDIA NIM proxy, focus on editing files and offload heavy cmake --build / ctest runs to the user's PowerShell to avoid subshell timeouts.
6. **CTest Target Linking:** Link LevelAnalyzerTests against LevelAnalyzerVST3 plus juce::juce_audio_utils and juce::juce_dsp so JucePlugin_* macros and JUCE headers resolve without recompiling PluginProcessor.cpp.

## 8. Mandatory Response Format (in Spanish)
End every implementation or audit response strictly with these 5 sections in Spanish:
- **[Archivos Modificados]**: Exact paths and summary of changes.
- **[Logica Alterada]**: Technical summary of DSP/C++ changes.
- **[Pruebas Ejecutadas]**: Exact commands run and exit codes.
- **[Metodo de Verificacion]**: How real-time safety and numerical accuracy were confirmed.
- **[Riesgos Residuales]**: Edge cases or pending items for the next step.
