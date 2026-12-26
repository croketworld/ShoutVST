<h1 align="center">CrkwShout</h1>

<p align="center"><b><a href="#es">Español</a> · <a href="#en">English</a></b></p>

---

<a id="es"></a>

## Español

CrkwShout es un plugin VST® 3 que emite por internet el sonido de tu programa de audio. Lo envía directamente a un servidor Icecast o SHOUTcast, sin grabar la salida del equipo con otro programa.

![Ventana de CrkwShout durante una emisión](docs/images/directo-es.png)

> [!NOTE]
> CrkwShout continúa [ShoutVST, de Iunusov](https://github.com/Iunusov/ShoutVST), basado en la idea de [Gargaj](https://github.com/Gargaj/ShoutVST). El código se ha reescrito para VST 3 y mantiene la licencia GPL-3.0.

> [!WARNING]
> En desarrollo. Todavía no se ha probado en un programa de audio ni con un servidor de verdad.

[Funciones](#es-funciones) · [Compilar](#es-compilar) · [Uso](#es-uso) · [Límites](#es-limites) · [Pruebas](#es-pruebas) · [Licencia](#es-licencia)

<a id="es-funciones"></a>

### Funciones

- **MP3 u OGG Vorbis**, con la calidad y la frecuencia que elijas.
- **Icecast**, Icecast 1.x, **SHOUTcast** y RoarAudio.
- **Datos de la emisión:** nombre, web, género, artista, título y descripción.
- **Título en directo:** cambia lo que suena sin cortar la emisión.
- **Reconexión automática**, si la activas: tras un corte vuelve a conectar sola.
- **No frena tu proyecto:** el sonido no espera a la red ni al codificador.
- **Explica los fallos:** si no conecta o se corta, dice por qué.
- **Los ajustes se guardan con el proyecto**, menos la contraseña.
- **Español e inglés**, según el idioma del equipo.

<a id="es-compilar"></a>

### Compilar

Todavía no hay descargas. CMake baja las dependencias en una versión fija.

#### Windows

Necesitas [Git](https://git-scm.com/), [CMake](https://cmake.org/download/) 3.25 o posterior y [Visual Studio](https://visualstudio.microsoft.com/) con las herramientas de C++.

```powershell
git clone https://github.com/croketworld/CrkwShout.git
cd CrkwShout
cmake -S . -B build -A x64
cmake --build build --config Release --target crkwshout
```

El plugin queda en `build\VST3\Release\CrkwShout.vst3`. Para instalarlo, copia esa carpeta entera en `C:\Program Files\Common Files\VST3` y vuelve a buscar plugins en tu programa de audio.

#### Linux

En Ubuntu 24.04:

```bash
sudo apt install build-essential git cmake pkg-config libwayland-dev wayland-protocols \
  libx11-dev libfreetype-dev libxcb1-dev libxcb-util-dev libxcb-cursor-dev libxcb-keysyms1-dev \
  libxcb-xkb-dev libxkbcommon-dev libxkbcommon-x11-dev libglib2.0-dev libcairo2-dev \
  libpango1.0-dev libfontconfig1-dev libgtkmm-3.0-dev
git clone https://github.com/croketworld/CrkwShout.git
cd CrkwShout
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target crkwshout
```

El plugin queda en `build/VST3/Release/CrkwShout.vst3`. Para instalarlo, copia esa carpeta entera en `~/.vst3`.

<a id="es-uso"></a>

### Uso

1. Añade CrkwShout como efecto en la pista principal.
2. Escribe el servidor, el puerto, el usuario, la contraseña y el punto de montaje.
3. Elige el formato, la frecuencia y la calidad.
4. Pulsa **Conectar**. Cuando aparezca **En directo**, estás emitiendo.

El [manual de usuario](docs/manual/es.md) explica cada campo y cada aviso.

<a id="es-limites"></a>

### Límites

- La conexión con el servidor no va cifrada: la contraseña viaja sin proteger. Úsala en una red de confianza y no la repitas en otros sitios.
- Lo que suena mientras no hay conexión no se emite después.
- La emisión pide aparecer en los directorios públicos del servidor.
- Hay que escribir la contraseña cada vez que abres el proyecto.
- En Linux todavía no se ha probado dentro de un programa de audio.

<a id="es-pruebas"></a>

### Pruebas

```powershell
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Usan un servidor simulado en el propio equipo y no reproducen sonido. También pasan el validador oficial de VST 3. Las pruebas de la ventana solo se ejecutan con `CRKWSHOUT_DISPOSABLE_WINDOWS=1`, porque abren ventanas y mueven el foco.

<a id="es-licencia"></a>

### Créditos y licencia

- Plugin original, ShoutVST: [Iunusov](https://github.com/Iunusov/ShoutVST).
- Idea original: [Gargaj](https://github.com/Gargaj/ShoutVST).
- CrkwShout: [CroketWorld](https://croket.tech).

Se distribuye con licencia [GPL-3.0](LICENSE). Las bibliotecas que usa están en [THIRD-PARTY.md](THIRD-PARTY.md). VST es una marca registrada de Steinberg Media Technologies GmbH.

[Informar de un problema](https://github.com/croketworld/CrkwShout/issues/new)

---

<a id="en"></a>

## English

CrkwShout is a VST® 3 plug-in that streams the sound of your audio software over the internet. It sends it straight to an Icecast or SHOUTcast server, with no other program to capture the computer's output.

![CrkwShout's window during a broadcast](docs/images/directo-en.png)

> [!NOTE]
> CrkwShout continues [ShoutVST, by Iunusov](https://github.com/Iunusov/ShoutVST), which is based on an idea by [Gargaj](https://github.com/Gargaj/ShoutVST). The code has been rewritten for VST 3 and keeps the GPL-3.0 licence.

> [!WARNING]
> In development. It has not yet been tested in audio software or with a real server.

[Features](#en-features) · [Building](#en-building) · [Use](#en-use) · [Limits](#en-limits) · [Tests](#en-tests) · [Licence](#en-licence)

<a id="en-features"></a>

### Features

- **MP3 or OGG Vorbis**, at the bitrate and sample rate you choose.
- **Icecast**, Icecast 1.x, **SHOUTcast** and RoarAudio.
- **Stream details:** name, website, genre, artist, title and description.
- **Live title:** change what is playing without stopping the broadcast.
- **Automatic reconnection**, if you turn it on: after a cut it connects again by itself.
- **Does not hold up your project:** the audio never waits for the network or the encoder.
- **Explains what went wrong** if it cannot connect or the connection is lost.
- **Settings are saved with the project**, except the password.
- **Spanish and English**, depending on the computer's language.

<a id="en-building"></a>

### Building

There are no downloads yet. CMake fetches the dependencies at a fixed version.

#### Windows

You need [Git](https://git-scm.com/), [CMake](https://cmake.org/download/) 3.25 or later and [Visual Studio](https://visualstudio.microsoft.com/) with the C++ tools.

```powershell
git clone https://github.com/croketworld/CrkwShout.git
cd CrkwShout
cmake -S . -B build -A x64
cmake --build build --config Release --target crkwshout
```

The plug-in is written to `build\VST3\Release\CrkwShout.vst3`. To install it, copy that whole folder to `C:\Program Files\Common Files\VST3` and scan for plug-ins again in your audio software.

#### Linux

On Ubuntu 24.04:

```bash
sudo apt install build-essential git cmake pkg-config libwayland-dev wayland-protocols \
  libx11-dev libfreetype-dev libxcb1-dev libxcb-util-dev libxcb-cursor-dev libxcb-keysyms1-dev \
  libxcb-xkb-dev libxkbcommon-dev libxkbcommon-x11-dev libglib2.0-dev libcairo2-dev \
  libpango1.0-dev libfontconfig1-dev libgtkmm-3.0-dev
git clone https://github.com/croketworld/CrkwShout.git
cd CrkwShout
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target crkwshout
```

The plug-in is written to `build/VST3/Release/CrkwShout.vst3`. To install it, copy that whole folder to `~/.vst3`.

<a id="en-use"></a>

### Use

1. Add CrkwShout as an effect on the master track.
2. Enter the server, port, user name, password and mount point.
3. Choose the format, sample rate and bitrate.
4. Click **Connect**. When you see **Live**, you are on air.

The [user manual](docs/manual/en.md) explains every field and every message.

<a id="en-limits"></a>

### Limits

- The connection to the server is not encrypted: the password travels unprotected. Use it on a network you trust and do not reuse that password elsewhere.
- Whatever plays while there is no connection is not broadcast later.
- The broadcast asks to be listed in the server's public directories.
- You have to enter the password each time you open the project.
- On Linux it has not yet been tested in audio software.

<a id="en-tests"></a>

### Tests

```powershell
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

They use a simulated server on the same computer and play no sound. They also run the official VST 3 validator. The window tests only run with `CRKWSHOUT_DISPOSABLE_WINDOWS=1`, because they open windows and take the focus.

<a id="en-licence"></a>

### Credits and licence

- Original plug-in, ShoutVST: [Iunusov](https://github.com/Iunusov/ShoutVST).
- Original idea: [Gargaj](https://github.com/Gargaj/ShoutVST).
- CrkwShout: [CroketWorld](https://croket.tech).

Distributed under the [GPL-3.0](LICENSE) licence. The libraries it uses are listed in [THIRD-PARTY.md](THIRD-PARTY.md). VST is a registered trademark of Steinberg Media Technologies GmbH.

[Report a problem](https://github.com/croketworld/CrkwShout/issues/new)
