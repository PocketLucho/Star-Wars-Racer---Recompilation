# STAR WARS RACER - RECOMP

Recompilación estática de **Star Wars Racer Arcade** (Sega Hikaru, 2000) y **Star Wars Episode I Racer**
(Dreamcast, PAL) para Windows y Linux / Steam Deck.
Hecho por **Pocket_lucho** con Claude. [Read in English](README.md)

El código máquina SH-4 de cada juego se traduce por adelantado a C (una función por bloque básico, comprobada
por hash al ejecutar) y se compila a código nativo; lo que no esté traducido lo ejecuta un intérprete exacto
al ciclo, así que el juego entero funciona siempre.

Los dos juegos van en **un solo programa** (en el lanzador, izquierda / derecha cambia de uno a otro) con la misma
interfaz que el resto de mis recompilaciones: la [base común](https://github.com/PocketLucho/DC-PC-Base-comun)
(submódulo `base/`) pone la ventana, los menús, los controles, los gráficos, los estados guardados y el actualizador.

* **Recreativa**: una implementación propia de la placa Hikaru escrita para este proyecto (`emu/`): los dos SH-4, la
  placa de E/S MIE (Z80 + JVS), las dos placas de sonido AICA (ARM7), el procesador de comandos, la GPU y las
  capas 2D.
* **Dreamcast**: el entorno de ejecución de la base común, que además de NAOMI y Atomiswave hace ya de consola
  Dreamcast (lector de discos, llamadas de la BIOS, mando y tarjeta de memoria). Ya no usa Flycast ni hace falta la
  BIOS de la consola.

Si quieres apoyarme: https://buymeacoffee.com/pocket_lucho

## Qué necesitas

* Tu propio romset de MAME de la recreativa: `podrace.zip` o `swracer.zip` (con la BIOS de Hikaru
  `epr-23400a.ic94` dentro, o en `hikaru.zip` al lado), y/o
* tu propia imagen del juego de Dreamcast, versión PAL T-23001D-50 (`.chd` o `.gdi`).
* Windows 10/11 de 64 bits, o Linux x86_64 (glibc 2.35+: SteamOS 3, Ubuntu 22.04 o posterior, Fedora, Arch...),
  con OpenGL 4.3, Vulkan 1.3 o, en Windows, DirectX 11.

**Ni este repositorio ni los paquetes publicados incluyen código, gráficos, sonido o BIOS de los juegos.**
El código recompilado se genera en tu PC a partir de tus propios archivos.

## Primeros pasos (Windows)

1. Descomprime el paquete.
2. Copia `podrace.zip` (o `swracer.zip`) en `roms\` y/o la imagen de Dreamcast en `dreamcast\`.
3. Ejecuta **`CONSTRUIR_JUEGO.bat`** una vez. Este programa:
   * descarga el compilador gratuito [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (180 MB, sólo la
     primera vez, comprobado con SHA-256),
   * arranca el juego sin ventana con el intérprete para leer su programa de la memoria y lo traduce a C
     (unos 27.000 bloques la recreativa y 38.000 el de Dreamcast),
   * lo compila en `swr_game.dll` / `swrdc_game.dll` (unos minutos),
   * borra los fuentes generados.
4. Ejecuta **`StarWarsRacer-Recomp.exe`**.

Si vienes de una versión con Flycast, descomprime encima y repite el paso 3: las partidas de la tarjeta de memoria y
los récords de la recreativa se conservan.

## Primeros pasos (Linux x86_64 / SteamOS)

Descarga `StarWarsRacer-Recomp-linux-x64.tar.gz`, descomprímelo, copia la ROM y/o la imagen de disco como arriba,
ejecuta una vez `./build_game.sh` y juega con `./StarWarsRacer.sh`. No hay que instalar nada: SDL va dentro del
programa y, si no hay compilador (SteamOS), el constructor descarga uno portátil (Zig) en su propia carpeta. En SteamOS
hazlo en el Modo Escritorio y después añade `StarWarsRacer.sh` a Steam como juego que no es de Steam.

## Funciones

* Rendimiento nativo (código recompilado, sin JIT) con respaldo de un intérprete exacto.
* Un lanzador para los dos juegos y el mismo menú de pausa: **guardar y cargar estados**, reiniciar, trucos, ajustes y
  salir, en español e inglés.
* OpenGL, Vulkan o DirectX 11 en los dos juegos; resolución interna 1x-8x, FXAA, sincronización vertical, pantalla
  completa, contador de FPS y ajuste automático en equipos lentos.
* **Panorámico 16:9** con vista más ancha real en los dos (en Dreamcast los marcadores salen estirados).
* Teclado y mando reasignables. Recreativa: cada stick es una palanca, o gatillos + stick.
* Recreativa: MSAA, volumen de música y efectos por separado, país de la máquina, menú de servicio con ajustes que se
  guardan y desbloqueo de Ben Quadinaros y Gasgano (el mueble los da tras 50 finales en Expert / 700 partidas).
* Dreamcast: idioma del juego y tarjeta de memoria (el mismo archivo que con Flycast).
* Actualizaciones desde el propio menú.

## Compilar desde el código

    git clone --recursive https://github.com/PocketLucho/Star-Wars-Racer---Recompilation
    base/tools/package_linux.sh swr dist                                    # paquete Linux / SteamOS
    LLVM_MINGW=/ruta/a/llvm-mingw base/tools/package_windows.sh swr dist    # paquete Windows (compilación cruzada)

Detalles en [docs/TECHNICAL.md](docs/TECHNICAL.md). GitHub Actions compila los paquetes en cada push; las etiquetas
`v*` publican una versión.
Historial de desarrollo: [docs/STATUS.es.md](docs/STATUS.es.md).

## Aspectos legales

* Licencia **GNU GPL v2** (ver `LICENSE`). La base común empezó como un fork de Flycast (GPL v2).
  `third_party/miniz` (MIT) conserva su licencia.
* **No contiene material con copyright de Sega ni de Lucasfilm**: ni ROM, ni BIOS, ni imagen de disco, ni
  gráficos, sonidos, música o código del juego traducido. Gráficos, sonido y música se leen siempre en tiempo
  de ejecución de la ROM del usuario; el código recompilado (`swr_game.dll`, `swrdc_game.dll`,
  `libswr_game.so`, `libswrdc_game.so`) se genera en el PC del usuario y **no debe redistribuirse**.
* `swr/seeds_*.txt` sólo contienen direcciones de puntos de entrada de código.
* Los iconos son dibujos originales; no se usan logotipos ni personajes oficiales.
* "Star Wars", "Star Wars Racer Arcade", "Episode I Racer", "SEGA", "Hikaru" y "Dreamcast" son marcas de sus
  propietarios y sólo se usan para indicar con qué es compatible este software. El proyecto no está afiliado
  ni respaldado por ellos.
* Esto no es asesoramiento legal.
