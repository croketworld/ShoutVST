<h1 align="center">ShoutVST</h1>

<p align="center"><b><a href="#es">Español</a> · <a href="#en">English</a></b></p>

---

<a id="es"></a>

## Español

ShoutVST es un plugin VST 2 que emite por internet el sonido de tu programa de audio. Lo envía directamente a un servidor Icecast o SHOUTcast, sin tener que grabar la salida del equipo con otro programa. Sirve para radio en línea y actuaciones en directo.

> [!NOTE]
> Este repositorio es un fork de [Iunusov/ShoutVST](https://github.com/Iunusov/ShoutVST), que a su vez parte de la idea de [Gargaj](https://github.com/Gargaj/ShoutVST). El código es el del original: aquí solo cambia esta guía. No se ha probado con sonido en equipos actuales.

[Funciones](#es-funciones) · [Requisitos](#es-requisitos) · [Compilar](#es-compilar) · [Uso](#es-uso) · [Estado](#es-estado) · [Licencia](#es-licencia)

<a id="es-funciones"></a>

### Funciones

- Emite en **MP3** u **OGG**, con la tasa de bits y la frecuencia de muestreo que elijas.
- Se conecta a **Icecast**, Icecast 1.x, **SHOUTcast** y RoarAudio.
- Envía los datos de la emisión: nombre, dirección, género, artista, título y descripción.
- Se configura desde su propia ventana, dentro del programa de audio.

No hay capturas porque la ventana solo se abre dentro de un programa de audio y todavía no se ha probado en uno.

<a id="es-requisitos"></a>

### Requisitos

- Windows. El original incluye pasos para Linux, pero avisa de que solo admite Windows.
- Un programa de audio compatible con VST 2 de 64 bits.
- Un servidor [Icecast](https://icecast.org/) o [SHOUTcast](https://www.shoutcast.com/).
- Para compilar: [Git](https://git-scm.com/), [CMake](https://cmake.org/download/) y [Visual Studio](https://visualstudio.microsoft.com/) con las herramientas de C++.

Este fork no publica descargas. El autor original tiene [versiones de 2016 y 2017](https://github.com/Iunusov/ShoutVST/releases).

<a id="es-compilar"></a>

### Compilar en Windows

El código no compila tal cual con las herramientas actuales. Con estos pasos se generó `ShoutVST.dll` de 64 bits con Visual Studio 2026 y CMake 4.5.

1. Descarga el código y sus dependencias:

   ```powershell
   git clone https://github.com/croketworld/ShoutVST.git
   cd ShoutVST\deps
   .\sync.bat
   cd ..
   ```

2. Abre `deps/FLTK/FL/math.h` y busca esta línea:

   ```cpp
   #  if (defined(WIN32) || defined(CRAY)) && !defined(__MINGW32__) && !defined(__MWERKS__)
   ```

   Cámbiala por esta, porque Visual Studio ya incluye esas funciones:

   ```cpp
   #  if (defined(WIN32) || defined(CRAY)) && (!defined(_MSC_VER) || _MSC_VER < 1800) && !defined(__MINGW32__) && !defined(__MWERKS__)
   ```

3. Compila. Las comillas son necesarias en PowerShell:

   ```powershell
   cmake -S . -B build64 -A x64 '-DCMAKE_POLICY_VERSION_MINIMUM=3.5'
   cmake --build build64 --config Release --target ShoutVST
   ```

El plugin queda en `ShoutVST_DLL/Release`. Los guiones `.bat` del original están pensados para versiones antiguas de Visual Studio.

<a id="es-uso"></a>

### Uso

1. Copia `ShoutVST.dll` en la carpeta de plugins VST de tu programa de audio y vuelve a buscar plugins.
2. Añádelo a la pista o a la salida que quieras emitir y abre su ventana.
3. Rellena los datos de conexión de tu servidor:

   | Campo | Qué poner |
   | --- | --- |
   | Hostname y Port | Dirección y puerto del servidor. El puerto debe ser un número |
   | UserName y Password | Los de tu servidor. No uses la contraseña de ejemplo `hackme` |
   | Mountpoint | Punto de montaje de Icecast |
   | Bitrate y Samplerate | Calidad de la emisión |

4. Elige `mp3` u `ogg` y conecta.

<a id="es-estado"></a>

### Estado y límites

- **Compila** con los cambios anteriores. No tiene pruebas automáticas.
- **Sin probar:** cargarlo en un programa de audio, su ventana y la emisión.
- El autor original lo probó con Cubase 5.1.1, Reaper 5.22, FL Studio 11.1.0 y LMMS 1.1.3.
- Escribir en el puerto algo que no sea un número puede cerrar el programa de audio.
- Sus dependencias son de hace años y pueden tener fallos de seguridad conocidos. Conéctalo solo a servidores de confianza.
- `sync.bat` descarga el SDK de VST 2 de un repositorio de terceros. Steinberg ya no da licencias nuevas de VST 2: infórmate antes de distribuir un binario.

<a id="es-licencia"></a>

### Créditos y licencia

- Autor del plugin: [Iunusov](https://github.com/Iunusov/ShoutVST).
- Idea original: [Gargaj](https://github.com/Gargaj/ShoutVST).
- Este fork: [CroketWorld](https://croket.tech).

Se distribuye con licencia GPL-3.0: consulta [LICENSE](LICENSE). VST es una marca de Steinberg Media Technologies GmbH.

---

<a id="en"></a>

## English

ShoutVST is a VST 2 plug-in that streams the sound of your audio software over the internet. It sends it straight to an Icecast or SHOUTcast server, so you do not need another program to capture the computer's output. It is useful for online radio and live performances.

> [!NOTE]
> This repository is a fork of [Iunusov/ShoutVST](https://github.com/Iunusov/ShoutVST), which is itself based on an idea by [Gargaj](https://github.com/Gargaj/ShoutVST). The code is the original's: only this guide is different. It has not been tested with sound on current computers.

[Features](#en-features) · [Requirements](#en-requirements) · [Building](#en-building) · [Usage](#en-usage) · [Status](#en-status) · [Licence](#en-licence)

<a id="en-features"></a>

### Features

- Streams in **MP3** or **OGG**, with the bitrate and sample rate you choose.
- Connects to **Icecast**, Icecast 1.x, **SHOUTcast** and RoarAudio.
- Sends the stream's details: name, address, genre, artist, title and description.
- Is set up from its own window, inside your audio software.

There are no screenshots because the window only opens inside audio software, and it has not been tested in one yet.

<a id="en-requirements"></a>

### Requirements

- Windows. The original includes steps for Linux, but warns that only Windows is supported.
- Audio software that supports 64-bit VST 2 plug-ins.
- An [Icecast](https://icecast.org/) or [SHOUTcast](https://www.shoutcast.com/) server.
- To build it: [Git](https://git-scm.com/), [CMake](https://cmake.org/download/) and [Visual Studio](https://visualstudio.microsoft.com/) with the C++ tools.

This fork does not publish any downloads. The original author has [releases from 2016 and 2017](https://github.com/Iunusov/ShoutVST/releases).

<a id="en-building"></a>

### Building on Windows

The code does not build as it is with current tools. These steps produced a 64-bit `ShoutVST.dll` with Visual Studio 2026 and CMake 4.5.

1. Download the code and its dependencies:

   ```powershell
   git clone https://github.com/croketworld/ShoutVST.git
   cd ShoutVST\deps
   .\sync.bat
   cd ..
   ```

2. Open `deps/FLTK/FL/math.h` and find this line:

   ```cpp
   #  if (defined(WIN32) || defined(CRAY)) && !defined(__MINGW32__) && !defined(__MWERKS__)
   ```

   Replace it with this one, because Visual Studio already includes those functions:

   ```cpp
   #  if (defined(WIN32) || defined(CRAY)) && (!defined(_MSC_VER) || _MSC_VER < 1800) && !defined(__MINGW32__) && !defined(__MWERKS__)
   ```

3. Build it. The quotes are needed in PowerShell:

   ```powershell
   cmake -S . -B build64 -A x64 '-DCMAKE_POLICY_VERSION_MINIMUM=3.5'
   cmake --build build64 --config Release --target ShoutVST
   ```

The plug-in is written to `ShoutVST_DLL/Release`. The original `.bat` scripts are meant for old versions of Visual Studio.

<a id="en-usage"></a>

### Usage

1. Copy `ShoutVST.dll` to your audio software's VST plug-in folder and scan for plug-ins again.
2. Add it to the track or output you want to stream and open its window.
3. Fill in your server's connection details:

   | Field | What to enter |
   | --- | --- |
   | Hostname and Port | The server's address and port. The port must be a number |
   | UserName and Password | The ones for your server. Do not use the sample password `hackme` |
   | Mountpoint | Icecast mount point |
   | Bitrate and Samplerate | Stream quality |

4. Choose `mp3` or `ogg` and connect.

<a id="en-status"></a>

### Status and limitations

- **It builds** with the changes above. It has no automated tests.
- **Not tested:** loading it in audio software, its window and streaming.
- The original author tested it with Cubase 5.1.1, Reaper 5.22, FL Studio 11.1.0 and LMMS 1.1.3.
- Entering anything other than a number as the port may crash your audio software.
- Its dependencies are years old and may have known security flaws. Only connect it to servers you trust.
- `sync.bat` downloads the VST 2 SDK from a third-party repository. Steinberg no longer grants new VST 2 licences: look into this before distributing a binary.

<a id="en-licence"></a>

### Credits and licence

- Plug-in author: [Iunusov](https://github.com/Iunusov/ShoutVST).
- Original idea: [Gargaj](https://github.com/Gargaj/ShoutVST).
- This fork: [CroketWorld](https://croket.tech).

It is distributed under the GPL-3.0 licence: see [LICENSE](LICENSE). VST is a trademark of Steinberg Media Technologies GmbH.
