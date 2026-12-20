# N64ever-LNR v1.5.0-beta.3 · SummerCart64 FULL

**[Descargar el menú para SummerCart64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.0-beta.3/N64ever-LNR-v1.5.0-beta.3-FULL-SC64.zip)** · [Guía con capturas](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.5.0-beta.3/GUIA-1.5.0-beta.3.md) · [Versión estable v1.4.0](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.4.0)

## ¿Qué quieres ver al elegir una ROM?

Pulsa **Z** sobre una ROM en **Archivos** y entra en **Carátulas de emuladores**. Puedes elegir **Portada**, **Mix2** o **Wheel**. La vista previa y la ficha muestran una sola imagen cada una. Con **No** se mantienen los datos del juego y la sinopsis.

| Portada | Mix2 | Wheel |
|---|---|---|
| ![Portada](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.5.0-beta.3/screenshots/v1.5.0-beta.3/portada.png) | ![Mix2](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.5.0-beta.3/screenshots/v1.5.0-beta.3/mix2.png) | ![Wheel](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.5.0-beta.3/screenshots/v1.5.0-beta.3/wheel.png) |

Con Portada y Mix2 basta con guardar `media/Demo.png` en la carpeta que contiene `Demo.nes`. También se admiten JPG y JPEG. Wheel da prioridad al logotipo de `media/wheel/`. Si la imagen elegida falta o falla, se prueba la siguiente disponible. El lector de `gamelist.xml` solo se activa al abrir la ficha.

## Desde la v1.4.0

- **Archivos.** Fija hasta ocho carpetas como pestañas. Al desactivar Mostrar ocultos también se ocultan archivos y carpetas que empiezan por punto, como `.BAK`.
- **Galería.** La pestaña + Biblioteca deja sitio a tus bibliotecas. La cabecera conserva el reloj o los FPS junto a la memoria, sin separador.
- **Colección.** Busca un juego, prueba Sorpréndeme, ordena Favoritos temporalmente, deshaz el último movimiento o comprueba las rutas de las ROMs.
- **Pantalla.** Identifica 480i Suavizado de un vistazo y guarda perfiles para CRT, LCD y Personal.
- **Mantenimiento.** Exporta ajustes, favoritos y bibliotecas. Las partidas necesitan su propia copia.

![Carpeta ROMS fijada](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.5.0-beta.3/screenshots/v1.5.0-beta.3/carpetas.png)

## Cómo probarla

1. Apaga la consola y guarda una copia del menú, la carpeta `menu` y tus partidas.
2. Descarga el ZIP **FULL-SC64** y sustituye solo `sc64menu.n64` en la raíz de la microSD. Conserva el resto de la tarjeta.
3. En **Ejemplo** tienes tres imágenes y un XML para probar con tu propia ROM. Los juegos y los emuladores los aporta cada usuario.

Beta pública para pruebas con Jumper Pak y Expansion Pak. Las capturas son vistas generadas en PC con datos de ejemplo. Nos interesa especialmente cómo va la música al recorrer carpetas grandes y cómo se ve cada imagen en el CRT.

**SHA-256 de sc64menu.n64** · `11e9db63d3244c72bb642f865f96f2cd6346b618a4107f05f6ef4dcfb0b54102`

[Conversor para Windows x64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.0-beta.3/N64ever-LNR-v1.5.0-beta.3-Conversor-Windows-x64.zip) · [Código completo con dependencias](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.0-beta.3/N64ever-LNR-v1.5.0-beta.3-source.tar.gz) · [Sumas de verificación](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.0-beta.3/SHA256SUMS.txt)

## English

Public test build for SummerCart64. Choose **Front**, **Mix2**, **Wheel** or **Off** under **Files → Z → Emulator artwork**. Each view shows at most one image. Front and Mix2 prefer a direct filename match under `media/`. Wheel prefers the logo. The launch card reads local XML metadata. This beta also adds pinned folders, dotfile filtering, collection tools, backup and video profiles. Back up your menu and saves, then replace only `sc64menu.n64` on your microSD. Games and emulators are supplied separately. The stable download remains v1.4.0.
