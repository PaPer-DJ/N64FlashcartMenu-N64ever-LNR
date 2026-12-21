# N64ever-LNR · Créditos y verificación

[Guía](../../GUIA-1.5.2.md) · [Historial de versiones](CHANGELOG.md) · [Conversor de Windows](Conversor.md)

## Quién ha hecho posible este menú

- **N64FlashcartMenu V0.3.2**. Proyecto original de Robin Jones (NetworkFusion), Mateusz Faderewski (Polprzewodnikowy) y sus colaboradores. [Proyecto base](https://github.com/Polprzewodnikowy/N64FlashcartMenu).
- **N64ever**. Bjerreman y colaboradores incorporaron la galería de favoritos, bibliotecas, fichas, herramientas de archivos y salvapantallas. [Código de referencia](https://github.com/Kunstbanause/N64FlashcartMenu-N64ever-fork/tree/ca63e0d67dfe321c69fb3119792436aa60420eed).
- **N64ever-LNR**. PaPer-DJ / LaNaveRETRO. Adaptaciones de memoria para 4 y 8 MB, carátulas, menús, accesibilidad, vídeo, música, conversor y pruebas en Nintendo 64. [Historia y comparativa del proyecto](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.5.2/README.md).
- **Carátulas**. Se usan 2.759 imágenes del [repositorio N64Ever-v2 de jsteez47](https://github.com/jsteez47/N64Ever-v2/tree/9d3e9d9ddec2ed9e405bcfae30a679f1bb821609). Las imágenes, marcas y logotipos de terceros pertenecen a sus titulares. [Procedencia de los recursos](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.5.2/ARTWORK.md).
- **Tipografía**. Firple Bold de negset y Atkinson Hyperlegible de Braille Institute of America. LNR Access Bold incorpora caracteres adicionales de Firple.
- **Audio**. Andén de neón y Órbita 64 son las composiciones integradas en LNR. El conversor utiliza herramientas de libdragon, dr_mp3, dr_wav, libsamplerate y VADPCM.
- **Jugadores locales**. Se cotejaron 779 claves correspondientes a 338 títulos. [Fuentes y criterio por edición](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.5.2/docs/players-140b2.md).

## Licencias y avisos

| Componente | Documento incluido |
|---|---|
| Menú y código LNR del conversor | [GNU AGPL v3](../../LICENSE.md) · [Avisos originales y modificaciones](../../NOTICE) |
| Procedencia de imágenes | [Aviso del proyecto de origen](../../ARTWORK.md) |
| Tipografías | [Atkinson](../../assets/fonts/Atkinson-LICENSE.txt) · [Firple](../../assets/fonts/Firple-LICENSE.txt) |
| Dependencias de audio | [libdragon](../../tools/lnr-music/Licencias/libdragon.md) · [VADPCM](../../tools/lnr-music/Licencias/VADPCM.txt) · [libsamplerate](../../tools/lnr-music/Licencias/libsamplerate.txt) · [dr_mp3](../../tools/lnr-music/Licencias/dr_mp3.txt) · [dr_wav](../../tools/lnr-music/Licencias/dr_wav.txt) |

Se conservan los textos originales de los avisos. Las rutas que mencionan corresponden al árbol de desarrollo o a la distribución inicial. La tabla recoge las ubicaciones de esta edición.

En la revisión R1, `Licenses/CREDITOS.txt` identifica los archivos del ZIP y enlaza las fuentes completas. Los avisos de libdragon, FatFs, Opus/CELT, libspng, minimp3 y miniz están en `Licenses/Software`. Las tipografías de los PDF, Atkinson Hyperlegible, IBM Plex Sans y DM Mono, tienen sus textos OFL en `Licenses/Fonts`. El origen de imágenes, audio y datos de jugadores se documenta por separado.

### Componentes de terceros

El menú utiliza [libdragon](https://github.com/DragonMinded/libdragon), [libspng](https://github.com/randy408/libspng), [minimp3](https://github.com/lieff/minimp3) y [miniz](https://github.com/richgel999/miniz). Los efectos de cursor, acción y error proceden de Skyscraper_seven, Liecio y Universfield, respectivamente. El proyecto N64ever añadió efectos sintetizados para la navegación, el arranque y los ajustes.

[Créditos, sonidos, emuladores y licencias del proyecto base](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.5.2/README-upstream.md#open-source-software-and-licenses-used) · [Documentación original de N64ever](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.5.2/README-N64ever.md) · [Fuentes del conversor incluidas](../../tools/lnr-music/)

## Código y documentación de desarrollo

[Publicación v1.5.2](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.5.2) · [Código completo con dependencias](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-source.tar.gz) · [Compilación reproducible](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.5.2/ARTWORK.md#reproduce-v152) · [Pruebas de esta publicación](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/workflows/release-n64ever-stable.yml)

La [revisión de la estable](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/tree/v1.5.2) conserva las guías anteriores, la documentación original y las instrucciones de compilación. El archivo completo de fuentes incluye las dependencias, el material gráfico y el informe de pruebas. Los menús generados dentro de la guía corresponden a esta versión.

La carpeta `Docs/Screenshots` reúne las vistas que utiliza la guía. Las imágenes de los menús se han generado en PC con las rutinas y fuentes de la v1.5.2 y datos de ejemplo. Para el arranque y el salvapantallas se conservan las vistas de referencia más recientes incluidas en la distribución original.

## Verificar los archivos

| Dato | Valor |
|---|---|
| Edición | v1.5.2 estable · SummerCart64 FULL |
| Identificación en consola | `N64ever-LNR v1.5.2 ESTABLE` |
| Revisión | `v1.5.2` · documentación R1 |
| Tamaño de sc64menu.n64 | 45.875.200 bytes |
| SHA-256 de sc64menu.n64 | `0d3d0f0050eb2d407f730069757659591441d8c2dc022a2589ecb08955d2a374` |
| SHA-256 de LNR-Music.exe | `b27fc57f0bae78a0e435bb983767c50f21af7d48897acc038cbef55e47fbbe0f` |

La etiqueta interna de esta compilación identifica expresamente la edición estable. Usa las [sumas de las descargas](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/SHA256SUMS-R1.txt) antes de descomprimir el paquete. El ZIP R1 lleva la huella `c96c338d0056883dfe1ec4068219fedde34420dbf961443ed44a4fe2d3ac9b62`. Las sumas internas de `Docs/SHA256SUMS.txt` se aplican después de descomprimirlo, desde la carpeta que contiene `sc64menu.n64`.

Para consultar la huella del menú en PowerShell, abre la carpeta descomprimida y ejecuta lo siguiente.

```powershell
Get-FileHash -Algorithm SHA256 .\sc64menu.n64
```

Para comprobar todos los archivos con GNU coreutils, ejecuta desde la misma carpeta el siguiente comando.

```sh
sha256sum -c Docs/SHA256SUMS.txt
```

<a id="english"></a>
## English

The complete corresponding source is available in the [full source archive](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-source.tar.gz). This build displays N64ever-LNR v1.5.2 STABLE in English. Replace the menu file even if you have beta.4. Use the release checksums for the downloads and Docs/SHA256SUMS.txt for the extracted files.
