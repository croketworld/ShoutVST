---
title: CrkwShout
subtitle: Manual de usuario · versión 0.0.1
lang: es-ES
---

# Qué hace

CrkwShout emite por internet el sonido de tu programa de audio. Es un efecto VST® 3 para Windows de 64 bits: el sonido pasa por él sin cambiar y, a la vez, se envía a un servidor Icecast o SHOUTcast. Quien quiera escucharte se conecta a ese servidor.

# Instalar

Copia la carpeta `CrkwShout.vst3` entera en `C:\Program Files\Common Files\VST3`. Después, busca los plugins nuevos en tu programa de audio y añade CrkwShout como efecto en la pista principal.

Para quitarlo, cierra el programa de audio y borra esa carpeta.

# Emitir

![La ventana antes de conectar](../images/ventana-es.png)

1. Rellena **Conexión** con los datos que te haya dado tu servidor.
2. En **Sonido**, elige el formato, la frecuencia y la calidad.
3. Si quieres, rellena **Datos de la emisión**: es lo que ven tus oyentes.
4. Pulsa **Conectar**.

Cuando abajo pone **En directo**, estás emitiendo. Mientras tanto los ajustes no se pueden cambiar. Para terminar, pulsa **Desconectar**.

![La ventana durante la emisión](../images/directo-es.png)

# Cambiar el título en directo

Escribe en **Lo que suena ahora** y pulsa **Enviar título**. La emisión no se corta.

# Si se corta la emisión

Marca **Volver a conectar si se corta** antes de emitir y CrkwShout lo intentará solo, primero a los 2 segundos y después con esperas más largas, de hasta 30 segundos. Mientras tanto verás **Volviendo a conectar…**. Lo que suene en ese rato no se emite.

Sigue intentándolo hasta que lo consiga o pulses **Desconectar**. Se para antes si el servidor rechaza tus datos varias veces seguidas. Si la primera conexión falla, no se repite: revisa el aviso.

La casilla viene sin marcar y se guarda con el proyecto.

# Los campos

| Campo | Qué escribir |
| --- | --- |
| Servidor | La dirección del servidor, sin `http://` |
| Puerto | Un número entre 1 y 65535. El habitual es 8000 |
| Usuario | En Icecast suele ser `source` |
| Contraseña | La de emisión, no la de administración |
| Punto de montaje | El nombre de tu emisión en el servidor, como `/live` |
| Protocolo | El tipo de servidor |
| Formato | MP3 lo admiten todos los servidores |
| Frecuencia | 44100 o 48000 si no te piden otra |
| Calidad | Más es mejor sonido, pero necesita una red más rápida |

La lista de calidades cambia con el formato y la frecuencia: solo salen las que valen.

Los demás ajustes se guardan con tu proyecto de audio.

**La contraseña no se guarda en el proyecto.** Hay que escribirla cada vez que lo abres. Así no la compartes sin querer al pasar el proyecto a otra persona.

# Avisos

| Aviso | Qué hacer |
| --- | --- |
| Escribe el servidor, el punto de montaje o la contraseña. | Falta ese dato |
| El puerto debe ser un número entre 1 y 65535. | Corrígelo. Si no sabes cuál es, prueba con 8000 |
| Esa calidad no vale para este formato y frecuencia. | Elige otra de la lista |
| Esa frecuencia no vale. | Elige 44100 o 48000 |
| No se ha podido preparar el sonido. | Prueba con otro formato, calidad o frecuencia |
| No se puede conectar. Revisa el servidor y el puerto. | Comprueba los dos y que el servidor esté encendido |
| El servidor no acepta estos datos | Revisa el usuario, la contraseña y el punto de montaje. También pasa si otra persona ya emite en ese punto |
| El servidor no responde. | Espera un poco y vuelve a conectar |
| Se ha perdido la conexión. | Pulsa **Conectar** otra vez, o marca **Volver a conectar si se corta** para que lo haga solo |
| La red va demasiado lenta para esta calidad. | Elige una calidad menor |
| Este protocolo solo admite MP3. | Cambia el formato a MP3 |
| Se ha perdido parte del sonido. | A tus oyentes les ha faltado un trozo. Tu proyecto no se ve afectado |
| El servidor no ha aceptado el título. | La emisión sigue. Prueba a enviarlo otra vez |

# Quién puede encontrar tu emisión

CrkwShout pide al servidor que anuncie tu emisión en los directorios públicos, y no se puede cambiar desde la ventana. Si no quieres que aparezca, pide a quien lleva el servidor que lo desactive.

# Seguridad

La conexión con el servidor no va cifrada. Emite desde una red de confianza y no uses una contraseña que tengas en otro sitio.

# Ayuda

Pulsa **Acerca de** para ver la versión, el código fuente y los créditos. Desde ahí, **Informar de un problema** abre la página donde contarlo. No pongas contraseñas en el mensaje.

![Acerca de CrkwShout](../images/acerca-es.png)

CrkwShout está basado en ShoutVST, de Iunusov, y en la idea original de Gargaj. Licencia GPL-3.0. VST es una marca registrada de Steinberg Media Technologies GmbH.
