# Limite de subida y reinicio con archivos grandes

## Sintoma

Al subir imagenes de varios MB, la web mostraba `Archivo no valido o sin memoria`
o la placa se reiniciaba durante el guardado.

## Causa

1. El buffer de subida tenia un limite fijo de 4 MB, menor que muchas fotos de movil.
2. El guardado escribia el buffer completo de PSRAM a LittleFS en una sola llamada.
   Durante la escritura/borrado de flash la cache y el acceso a PSRAM pueden quedar
   deshabilitados; leer 4,7 MB desde PSRAM en ese momento provocaba un fallo y reinicio.
3. El error era generico, sin distinguir tamano, formato o memoria.

## Solucion

- Subir el limite a **6 MB** y reservar el buffer PSRAM de una vez usando el
  `Content-Length` del request (`server.clientContentLength()`).
- Escribir a LittleFS en **bloques de 4 KB**, copiando cada bloque desde PSRAM a un
  buffer interno (`s_writeChunk`) antes de tocar flash.
- Ceder CPU cada 64 KB (`delay(1)`) para no bloquear tareas auxiliares.
- Mensajes de error concretos:
  - `Nombre o extension no valida (usa JPG, PNG o GIF)`
  - `Imagen demasiado grande (max 6 MB)`
  - `Sin memoria PSRAM para la imagen`
  - `Error guardando en LittleFS`
  - `Archivo vacio`
- Campos de diagnostico en `/api/status`:
  `last_upload`, `last_upload_size`, `last_upload_error`, `upload_psram`.

## Verificacion

- JPG de **4,74 MB** subido correctamente; `last_upload_size=4741710`, sin reinicio.
- El archivo aparece en `/api/files` y se puede mostrar.
- Un archivo de mas de 6 MB se rechaza con `Imagen demasiado grande (max 6 MB)`.
- El archivo de prueba se elimino despues.

## Archivos

- `src/webui.cpp` (`MAX_UPLOAD_BYTES`, `upReserve`, `handleUpload`, `s_writeChunk`).
- `docs/ARCHITECTURE.md`, `README.md`.
