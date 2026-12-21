# LNR Music · Conversor para Windows x64

[Inicio](../../GUIA-1.5.2.md) · [Música en la consola](../../GUIA-1.5.2.md#musica) · [English](#english)

Puedes reproducir MP3 directamente. Usa este conversor si quieres preparar archivos WAV64 a partir de tus MP3 o WAV.

En el [ZIP FULL R1](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-FULL-SC64-Docs-R1.zip) encontrarás la utilidad en `Tools/LNR-Music-Converter`. Si has descargado el [conversor independiente](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-Conversor-Windows-x64.zip), abre su carpeta `Conversor-Windows`.

## Cómo convertir música

1. Descomprime la carpeta del conversor en una ubicación del PC donde puedas escribir. Abre `LNR-Music.exe`. Funciona sin conexión.
2. Si prefieres otra carpeta de salida, pulsa **Cambiar destino**. Por defecto se crea `music` junto al programa.
3. Arrastra las canciones o carpetas a la ventana. También puedes pulsar **Elegir canciones** o **Elegir carpeta**.
4. Revisa los resultados y pulsa **Abrir destino**. El conversor conserva los originales. Al procesar subcarpetas reúne los resultados y numera los nombres repetidos.
5. Copia los archivos `.wav64` sueltos en `/menu/n64ever/music/` de la microSD. Evita crear una segunda carpeta `music` dentro de la primera.
6. En el menú de la consola abre **Ajustes → Sonido y vibración → Música** y selecciona **Música de la SD**. Para escoger una sola canción, elige **Repetir una** y selecciona la pista.

La ventana conserva la identificación «1.2.0 beta 3» del ejecutable validado para Windows. La versión del menú figura en [Inicio](../../GUIA-1.5.2.md).

## Formatos

| Entrada o salida | Características |
|---|---|
| Entrada | MP3 y WAV, mono o estéreo, de 8 a 192 kHz |
| Duración | Desde 4.096 muestras de salida hasta una hora |
| Salida | WAV64 de libdragon, versión 6, VADPCM estéreo a 22.050 Hz sin Huffman |
| Tamaño orientativo | 4,47 MB por tres minutos |
| MP3 directo probado | 96 kbps CBR, 22.050 Hz, estéreo |

## Conversión por lotes

Abre PowerShell en la carpeta del programa. Ajusta las rutas de destino y entrada en este orden.

```powershell
Start-Process .\LNR-Music.exe -ArgumentList '--out "D:\Salida" "D:\Mi música"' -Wait -PassThru
```

El modo `--out` funciona sin ventana. Devuelve 0 si se convierte todo el lote y 1 si hay errores.

<a id="english"></a>
## English

Extract the folder on your PC, open `LNR-Music.exe` and drop MP3 or WAV tracks or folders on the window. Choose **Cambiar destino** before conversion to change the output location. **Abrir destino** opens the results. Copy the WAV64 files directly to `/menu/n64ever/music/`. Select **SD music** in **Sound and rumble**.

[Fuentes del conversor](../../tools/lnr-music/) · [Créditos y licencias](Creditos.md)
