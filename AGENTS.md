# N64ever-LNR · Instrucciones de desarrollo

## Al entrar en el repositorio

1. Lee [CONTINUIDAD.md](CONTINUIDAD.md) y comprueba la rama, el commit, los submódulos y el trabajo local. Identifica la versión del menú que se está probando y distingue la última estable de la última beta. En este repositorio pueden usar árboles de código diferentes.
2. Trabaja únicamente en el fork `PaPer-DJ/N64FlashcartMenu-N64ever-LNR`. Conserva las modificaciones locales. Evita trasladar un árbol antiguo entero sobre una rama más reciente. No cambies los repositorios originales.
3. Para reproducir una entrega usa el paquete completo de fuentes adjunto a su publicación y las instrucciones de esa misma revisión. Conserva los créditos, avisos y licencias. Revisa [ARTWORK.md](ARTWORK.md) para conocer el origen de los recursos.

## Durante los cambios

- Aclara qué afecta al menú de N64, a las ROM de emuladores o al juego en ejecución. Mantén separados el guardado normal, los estados y las copias de Controller Pak. Si tocas sus rutas, documenta migración, errores y recuperación desde copia.
- Comprueba los perfiles de 4 y 8 MB, la memoria estática y las asignaciones en ejecución. En la galería revisa navegación, caché y audio al mismo tiempo. Para cambios de imagen valida legibilidad, overscan y recuperación del modo anterior. Indica qué parte se ensayó en PC y qué se observó en hardware real.
- Comprueba los disparadores de GitHub Actions en la rama de destino **antes de subir**. Hay ramas de beta que lanzan una publicación con cualquier envío. Evita esas ramas si solo vas a documentar. Para publicar, cambiar una etiqueta, sustituir un adjunto o activar un flujo de entrega necesitas autorización específica.

## Al cerrar un hito

- Actualiza la [continuidad técnica](CONTINUIDAD.md) que corresponde al desarrollo. Deja versión y referencia, decisión y motivo, alternativas descartadas, pruebas reproducibles, resultados, límites y primer paso pendiente. Identifica qué cambios han llegado al usuario. Mantén accesibles las referencias anteriores.
- Para un cambio de documentación, limita el diff a la documentación. Comprueba los enlaces contra el árbol que corresponda. Si se trabaja en una beta aislada, consulta también [la continuidad en main](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/main/CONTINUIDAD.md) antes de integrar.
- Mantén fuera de GitHub conversaciones, registros personales y datos privados. Conserva estas notas con el código. Comprueba que `AGENTS.md`, `CONTINUIDAD.md` y los documentos internos queden fuera de los packs para la microSD, herramientas destinadas al usuario, archivos de instalación y actualizaciones. Conserva los manuales y licencias previstos para el producto.
