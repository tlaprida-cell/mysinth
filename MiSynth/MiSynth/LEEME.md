# MiSynth: cómo convertirlo en plugin

1. Descomprime el zip.
2. Crea una cuenta en github.com y un repositorio nuevo.
3. Sube todo el contenido de la carpeta MiSynth ("uploading an existing file").
   La carpeta .github tiene que subirse también. En Mac está oculta: muéstrala con Cmd+Shift+punto.
4. Abre la pestaña Actions y espera a que "Compilar" termine en verde.
5. Entra en esa ejecución y descarga MiSynth-windows-latest (o macos).
6. Copia MiSynth.vst3 a:
   - Windows: C:\Program Files\Common Files\VST3
   - Mac: /Library/Audio/Plug-Ins/VST3
7. En FL Studio: Options > Manage plugins > Find installed plugins. Márcalo como favorito.

Si Actions falla, copia el error y pégalo en el chat.
