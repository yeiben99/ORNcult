# Thunder Force II · Archivo del X68000

Las preguntas de las fichas son editoriales. Las respuestas resumen lo documentado y no son citas literales. Las ilustraciones de las cinco primeras fichas proceden de los disquetes del jugador o son esquemas. Las fotos de prensa se identifican con su revista, número y página. Los iconos de disquetes y CD son esquemas, sin reproducir las etiquetas comerciales.

## Las dos voces de la entrevista

[Famitsu, 8 de octubre de 2016](https://www.famitsu.com/news/201610/08117666.html) publicó una conversación sobre la recuperación de Thunder Force III. Las fichas recogen los pasajes que hablan del X68000 y de los primeros ordenadores de Sharp. No se ha localizado una entrevista dedicada exclusivamente al desarrollo de Thunder Force II para X68000.

- **Naosuke Arai** (新井直介) evocó el impacto de ver Gradius en un equipo que también servía para desarrollar videojuegos. Explicó cómo les sirvió después la experiencia de crear Thunder Force II en el X68000. Su perfil en la misma publicación documenta su trabajo en controladores y editores de sonido FM.
- **Naoki Horii** (堀井直樹), de M2, intervino como jugador de la versión de Sharp. La voz que imitaba pertenecía al primer Thunder Force para X1. Es un recuerdo distinto de su partida en el X68000.

## Los disquetes y el programa

La [Game Preservation Society, catálogo 8811008307006](https://www.gamepres.org/en/catalog/?cat=1&id=8811008307006&nav=brand) identifica la edición de 1988, dos disquetes 2HD de 5,25 pulgadas con etiquetas A y B.

Las siguientes observaciones proceden del programa de los disquetes de esta revisión. Los sectores se cuentan desde cero y ocupan 1024 bytes.

| Elemento | Evidencia local |
|---|---|
| Intro | Llamada en `$5007A` a `$590E8`. Fotografías en los sectores 160, 186, 200 y 224 de A. La secuencia incluye la locución del título. Cinema sale al agotarse la espera en `$5A73E`, antes de la demostración. |
| Final | Llamada en `$50176` a `$59584`. Sectores 258, 299, 329, 346, 366 y 372 de A. Cinema detecta el retorno en `$5017C` tras los créditos. |
| Fase 01 | B aporta los datos del escenario desde el sector 320 a `$7C000` y la tabla de sectores y enemigos desde el sector 16 a `$78000`. |
| Sonido | Los registros del final en `$599C8` y `$59A26` encabezan los créditos de música (大谷智巳) y efectos de sonido (新井直介), respectivamente. |

## El CD de Wave Master

[La ficha del sello Wave Master](https://www.wave-master.com/ent/tf1%262/) identifica *Technosoft Music Collection – Thunder Force I & II*, referencia **WM-0840~1**, publicado el 24 de febrero de 2022. El sello anuncia la primera edición en CD de la música de la versión de Sharp, grabada de nuevo en el hardware original. El libreto incluye comentarios de Arai y del arreglista Kei Takanishi. [Beep21](https://note.com/beep21/n/nef5030f17d38) también documenta la edición y la participación del arreglista.

El primer CD reserva las pistas 08 a 33 a Thunder Force II de X68000. La 08 corresponde a la carga de los disquetes, la 10 a la intro y la 31 al final. Las grabaciones del juego de Mega Drive se encuentran en el segundo CD. El archivo ofrece información sobre la edición física y no incluye grabaciones del álbum.

No se ha podido confirmar otra línea de productos oficiales específica del original de X68000. Las fichas excluyen objetos de aficionados y material comercial identificado únicamente con otras versiones.

## Hemeroteca japonesa de 1988 y 1989

Las fichas 06 a 17 de **Extras → Historia** adaptan los titulares y resúmenes editoriales de la recopilación *Thunder Force II · Hemeroteca japonesa · Sharp X68000 · 1988–89*. Las diez versiones del juego traducen esa selección. Los números de la tabla son las páginas impresas. Cada enlace abre su escaneo en Internet Archive.

| Ficha | Revista y número | Tema | Páginas |
|---|---|---|---|
| 06 | *Oh!X*, octubre de 1988 | Una espera compartida con R-Type | [112](https://archive.org/details/oh-x-1988-10-hires-scans/page/n115/mode/1up) |
| 07 | *Micom BASIC Magazine*, noviembre de 1988 | La nave se pierde entre los fondos | [294](https://archive.org/details/basic-1988-11/page/n265/mode/1up), [295](https://archive.org/details/basic-1988-11/page/n266/mode/1up) |
| 08 | *Technopolis*, noviembre de 1988 | Una nave enorme en pasillos estrechos | [50](https://archive.org/details/technopolis-volume-76-november-1988/page/n51/mode/1up), [51](https://archive.org/details/technopolis-volume-76-november-1988/page/n52/mode/1up) |
| 09 | *Micom BASIC Magazine*, diciembre de 1988 | La versión terminada llega a la redacción | [297](https://archive.org/details/basic-1988-12/page/n276/mode/1up) |
| 10 | *POPCOM*, diciembre de 1988 | Qué significaba entonces un exclusivo para Sharp | [84](https://archive.org/details/popcom-1988-12_202312/page/n83/mode/1up), [85](https://archive.org/details/popcom-1988-12_202312/page/n84/mode/1up) |
| 11 | *Oh!X*, diciembre de 1988 | La recomendación de Kazuto Shimizu | [30](https://archive.org/details/oh-x-1988-12-hires-scans/page/n31/mode/1up), [32](https://archive.org/details/oh-x-1988-12-hires-scans/page/n33/mode/1up), [33](https://archive.org/details/oh-x-1988-12-hires-scans/page/n34/mode/1up) |
| 12 | *Technopolis*, diciembre de 1988 | Dos establecimientos, dos posiciones | [33](https://archive.org/details/technopolis-volume-77-december-1988/page/n34/mode/1up) |
| 13 | *Oh!X*, enero de 1989 | El infierno del desplazamiento horizontal | [38](https://archive.org/details/OhX_1989-01/page/n39/mode/1up), [39](https://archive.org/details/OhX_1989-01/page/n40/mode/1up) |
| 14 | *Oh!X*, enero de 1989 | Visto en televisión | [74](https://archive.org/details/OhX_1989-01/page/n75/mode/1up) |
| 15 | *Oh!X*, febrero de 1989 | Un lector de Kioto se queda en la quinta | [99](https://archive.org/details/OhX_1989-02/page/n100/mode/1up) |
| 16 | *Oh!X*, abril de 1989 | El ganador en gráficos | [76](https://archive.org/details/OhX_1989-04/page/n77/mode/1up), [77](https://archive.org/details/OhX_1989-04/page/n78/mode/1up) |
| 17 | *Oh!X*, abril de 1989 | El teclado y la voz del título | [86](https://archive.org/details/OhX_1989-04/page/n87/mode/1up), [119](https://archive.org/details/OhX_1989-04/page/n120/mode/1up) |

### Las fotos de Challenge! X68000

- **07 · Noviembre de 1988**. El artículo de 川野俊充 describe una versión en desarrollo. Las cinco primeras fotos proceden de la página 294. Muestran la fortaleza, la compuerta, el mapa, el subjefe y el láser. El pie de la foto inferior central explica que solo se había completado un tramo lateral. Las tres fotos de la página 295 muestran la continuación del combate y dos zonas aéreas.
- **09 · Diciembre de 1988**. Las cinco fotos de la página 297 corresponden al juego terminado. Incluyen el título, la presentación, la batalla urbana y otro subjefe.

Los pies de foto del visor son explicaciones editoriales. El visor incluye trece recortes de las páginas citadas y funciona sin conexión.

La carta de la ficha 15 utiliza la numeración por parejas del juego original. El quinto tramo lateral equivale a la fase 10 del selector de este port. La tabla de la ficha 12 recoge ventas de dos tiendas entre el 1 y el 15 de octubre. La fecha exacta de salida y las ventas nacionales quedan fuera del alcance de esa muestra.

### 18 · Beep

Los índices de [diciembre de 1988](https://beepindex.blog.jp/archives/34203145.html) y [enero de 1989](https://beepindex.blog.jp/archives/34203466.html) recogen el juego en las secciones de novedades y guías. El contenido de esos artículos queda pendiente de cotejo en los ejemplares originales.
