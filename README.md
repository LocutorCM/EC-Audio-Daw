# EC Audio DAW

DAW nativo para macOS, especializado en grabación, edición, mezcla y exportación de voces. Construido en C++17 con JUCE 7.

## Diseño y flujo de trabajo

La interfaz se desarrollará siguiendo la referencia visual acordada: biblioteca a la izquierda, arreglo multipista al centro, mezclador inferior y panel Inspector/Efectos a la derecha. Tema oscuro con acentos turquesa, azul y violeta.

## Funciones actuales del motor

| Área | Funciones |
|---|---|
| Grabación | WAV mono 24-bit, entrada de interfaz y grabación a disco |
| Monitorización | Monitor de entrada por pista y armado de grabación |
| Edición | Importar audio, mover regiones, dividir, duplicar y eliminar |
| Formatos de entrada | WAV, AIFF, FLAC, MP3, M4A y formatos admitidos por JUCE |
| Procesamiento | EQ de 3 bandas y compresor nativos |
| Plugins externos | Inserts VST3 y Audio Unit (AU), escaneo y editor |
| Mezcla | Volumen, paneo, mute, solo, medidores y master |
| Exportación | WAV 16/24/32-bit float, AIFF 24-bit y FLAC 24-bit |
| Sesiones | Guardar y abrir proyectos .ecaudio |

## Compatibilidad

- macOS Monterey 12 o posterior.
- Intel x86_64 y Apple Silicon arm64 (binario universal).
- Aplicación de escritorio; grabación y mezcla locales, sin depender del navegador.
- Requiere una interfaz de audio o dispositivo de entrada compatible para grabar micrófono.

## Compilar en Mac

Requisitos: Xcode Command Line Tools y CMake 3.22 o superior.

```bash
brew install cmake
git clone https://github.com/LocutorCM/ECAudio.git
cd ECAudio
./build_mac.sh
```

La primera compilación descarga JUCE 7.0.12 desde GitHub y requiere conexión a internet. Después, el uso normal de la aplicación no requiere conexión.

## Exportar un instalador DMG con GitHub Actions

1. Abre la pestaña **Actions** del repositorio.
2. Ejecuta **Build macOS DMG** o realiza un push a `main`.
3. Descarga el artefacto **EC-Audio-DAW-dmg** cuando finalice la compilación.

La firma ad-hoc puede mostrar una advertencia de Gatekeeper. Para distribución sin advertencias se requiere Developer ID y notarización de Apple.

## Estado del proyecto

El código existente proporciona una base funcional de motor de audio, grabación, edición básica, mezcla, plugins y exportación. La reproducción exacta de la interfaz de referencia y las funciones adicionales se implementarán y verificarán por etapas. No se afirma que una compilación haya sido probada hasta que GitHub Actions la complete correctamente.
