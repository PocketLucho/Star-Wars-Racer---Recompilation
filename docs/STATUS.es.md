# Estado e historial

## Estado (noviembre de 2026)

**Recreativa (Hikaru)**: jugable de principio a fin: demo, menús, las cuatro pistas, menú de servicio con
ajustes guardados, sonido de las dos AICA, capas 2D, iluminación, niebla, polvo, destellos y desenfoque del turbo.
Pendiente: brillos especulares, efectos DSP del audio (reverb), juego en red entre muebles.

**Dreamcast (PAL)**: jugable sobre la base común, sin Flycast; panorámico por gancho de cámara.
Pendiente: los marcadores 2D salen estirados en panorámico; sin juego en red.

No probado por el autor del código en Windows real: los binarios de Windows se compilan en cruzado y los prueba
el usuario.

## Historial

1. Análisis del romset; arranque de la BIOS y del programa con un intérprete SH-4 propio.
2. Recompilación por bloques (AOT) con verificación por hash y respaldo al intérprete; dos CPU en paralelo.
3. Procesador de comandos y GPU de Hikaru; renderizador por software de referencia.
4. Renderizador Vulkan y primera build de Windows.
5. Sonido: ARM7 + AICA propios ×2 con el driver original.
6. Capas 2D (Eurasia) y cielo.
7. Iluminación por vértice y niebla.
8. Correcciones 2D, menú test y rendimiento.
9. Controles, prioridades 3D y rendimiento (GPU en paralelo con la CPU).
10. Menú de opciones, panorámico 16:9, mezcla aditiva.
11. Persistencia (ini/nv), capturas, prioridad 2D/3D.
12. EEPROM del MIE (el menú de servicio guarda), región, pilotos ocultos, MSAA, mando XInput.
13. Corregido el bloqueo de la demo (contador de ciclos del Z80 de 32 bits en Windows); frontend SDL2 para
    Linux / Steam Deck; lanzador.
14. Recompilación de Dreamcast sobre Flycast.
15. Más bloques de Dreamcast, panorámico de Dreamcast, iconos.
16. Distribución sin código del juego (motor + constructor que genera el módulo en el PC del usuario),
    interfaz en español e inglés, desenfoque del turbo, repositorio público.
17. Paquete portátil para Linux / SteamOS como el de Virtua NBA: SDL dentro de los programas, Flycast sin
    libcurl/libao/OpenMP y con modo portátil, constructor sin `make` que descarga Zig si no hay compilador,
    lanzadores `StarWarsRacer.sh` / `StarWarsRacer-DC.sh` para Steam, CI con comprobación en Arch Linux y
    publicación de versiones.
18. DirectX 11 para la recreativa en Windows (Opciones > Gráficos: Vulkan o DirectX 11; si uno no arranca se
    usa el otro) y ajuste automático de calidad para equipos lentos (primera partida: por debajo de 55 FPS quita
    el MSAA y baja la resolución interna a 2x y después a 1x), también en Linux / Steam Deck. DirectX 11 sin
    probar en ejecución por el autor del código (compilado en cruzado; HLSL comprobado con glslang).
19. Volumen de la música (AICA 2) y de los efectos (AICA 1) por separado (issue #4). Dreamcast: el motor de
    Flycast ya trae DirectX 9 y 11; se añade el ajuste automático (`swr.AutoQuality` en emu.cfg): compara el
    tiempo emulado con el real y, por debajo del 92 %, baja la resolución interna un paso cada vez (probado con
    el intérprete en llvmpipe: 960 -> 480 líneas).
20. Todo en la base común: un solo programa para los dos juegos, con su lanzador, menú de pausa, estados guardados,
    controles y actualizador. Dreamcast deja Flycast y pasa al entorno de la base (disco, BIOS simulada, mando y
    tarjeta de memoria, con los mismos archivos de guardado). La recreativa conserva su motor (`emu/`), que ahora dibuja
    con OpenGL, Vulkan o DirectX 11 en la ventana de la base; desaparecen sus frontends y el lanzador aparte.
    Corregido el error SOLENOID ERR al llegar a la meta (el electroimán del botón BOOST no se simulaba) y las
    palancas, que iban al revés (en reposo aceleraban a fondo).
