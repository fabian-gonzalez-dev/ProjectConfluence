# Documento de diseño (GDD)

## Concepto

**¿Qué hace único al juego en una frase?**

Un ARPG de magos en el que empiezas con un elemento básico y, al especializarte, lo combinas con otros para crear elementos nuevos (por ejemplo, agua + viento = hielo).

Inspiración: el kekkei genkai de Naruto.

**¿Cuáles son tres palabras que describan la sensación de jugar?**

_Pendiente_

## Jugador

**¿Cuántas clases o escuelas de habilidades tendrá el jugador?**

Cuatro clases de magia básica: fuego, tierra, agua y viento. Cada mago comienza con una.

Cada clase tiene cuatro habilidades: una básica de golpe leve, una fuerte que empuja, una de daño en área y una definitiva de gran alcance.

| Clase | Papel | Básica (clic izq.) | Fuerte (clic der.) | Área (Q) | Definitiva (E) |
| --- | --- | --- | --- | --- | --- |
| Fuego | Daño en área | Bola de fuego | Gran bola de fuego | Explosión | Lluvia de meteoros |
| Tierra | Daño cuerpo a cuerpo | Roca | Peñasco | Picos | Terremoto |
| Agua | Control y apoyo | Bola de agua | Ola | Géiser | Diluvio |
| Viento | Velocidad | Cuchilla | Ráfaga | Tornado | Huracán |

Por ahora las habilidades solo hacen daño: no ralentizan, inmovilizan ni arrastran a los enemigos. La única excepción es el empuje de la fuerte.

Los valores de cada tipo son iguales en todas las clases, salvo el daño de la Q:

| Tipo | Daño | Enfriamiento | Alcance |
| --- | --- | --- | --- |
| Básica | 20 | 0,4 s | Proyectil que golpea al primer enemigo |
| Fuerte | 45 | 3 s | Empuja unos 4 m |
| Área | Según la clase | 8 s | Radio de 3 o 4 m |
| Definitiva | 100 en total, repartido en varios golpes | 40 s | Radio de 8 m |

Detalle de cada habilidad en el prototipo:

| Clase | Habilidad | Efecto |
| --- | --- | --- |
| Fuego | Gran bola de fuego | Estalla al chocar y golpea en un radio de 1,5 m |
| Fuego | Explosión | 30 de daño donde apuntas, radio de 3 m; el suelo arde 4 s y quema 10 por segundo |
| Fuego | Lluvia de meteoros | Donde apuntas, 5 golpes en 4 s |
| Agua | Ola | Avanza unos 9 m con 5 m de ancho; se detiene en las paredes |
| Agua | Géiser | 40 de daño donde apuntas, radio de 4 m; brota medio segundo después de lanzarlo |
| Agua | Diluvio | Donde apuntas, 5 golpes en 5 s |
| Tierra | Peñasco | Rueda unos 10 m y atraviesa a varios enemigos |
| Tierra | Picos | 40 de daño alrededor del mago, radio de 4 m |
| Tierra | Terremoto | Alrededor del mago, 4 golpes en 2,4 s |
| Viento | Cuchilla | Vuela más rápido: 26 m por segundo, frente a 16 las demás |
| Viento | Ráfaga | Cono de 5 m que golpea a todos los que tiene delante |
| Viento | Tornado | 30 de daño donde apuntas, radio de 4 m; 6 golpes en 3 s |
| Viento | Huracán | Rodea al mago y se mueve con él, 5 golpes en 5 s; termina si el mago muere |

Las habilidades que se lanzan donde apuntas llegan hasta 10 m del mago. Los hechizos no dañan a los compañeros.

**¿Puede combinarlas en una misma build?**

Sí, con un límite de dos elementos por mago por ahora. Al combinarlos, tu clase cambia por completo a la del elemento nuevo y sus habilidades sustituyen a las que tenías.

| Combinación | Clase resultante |
| --- | --- |
| Agua + viento | Hielo |
| Fuego + tierra | Lava |
| Fuego + agua | Vapor |
| Fuego + viento | Rayo |
| Tierra + agua | Madera |
| Tierra + viento | Arena |

Cada clase combinada conserva algo reconocible de sus dos elementos de origen.

| Clase | Básica | Especial |
| --- | --- | --- |
| Hielo | Lanza de hielo: rápida como el viento, ralentiza como el agua | Ventisca: agrupa enemigos y los congela |

_Pendiente: pasar el hielo a cuatro habilidades, como las clases básicas._

_Pendiente: habilidades de lava, vapor, rayo, madera y arena._

## Combate

**¿Qué habilidad de movilidad tendrá el jugador (teletransporte, dash, esquiva)?**

Ninguna por ahora.

**¿El combate será de apuntar y disparar, o de preparar y encadenar habilidades?**

Muy simple: apuntar y disparar las habilidades de tu clase de magia.

- El ataque básico hace el mismo daño y tiene la misma velocidad de ataque en todas las clases, sin excepciones.
- Todas las clases tienen la misma vida: 100.
- Al mantener el clic izquierdo, el ataque básico se repite solo.
- La rueda del ratón acerca y aleja la cámara.
- El mago reaparece 3 segundos después de morir y es invulnerable durante 2 segundos.

Controles:

| Control | Acción |
| --- | --- |
| WASD | Moverse |
| Ratón | Apuntar |
| Clic izquierdo | Básica |
| Clic derecho | Fuerte |
| Q | Área |
| E | Definitiva |
| Rueda | Zoom |
| 1, 2, 3, 4 | Cambiar a fuego, agua, tierra o viento (provisional, solo para probar) |

Cambiar de clase no reinicia los enfriamientos, y la clase se conserva al morir.

## Progresión

**¿El personaje sube solo por nivel o también con un árbol de habilidades?**

Con un árbol de clases: empiezas en un elemento básico y, al sumar el segundo, pasas a la clase combinada.

El personaje también sube de nivel, y el segundo elemento se desbloquea al llegar a cierto nivel. En el prototipo ese nivel será muy bajo, para probarlo rápido.

_Pendiente: nivel exacto de desbloqueo._

**¿Se puede cambiar la build sin empezar de nuevo?**

Sí. La combinación se puede deshacer, pero cuesta un recurso que hay que farmear.

_Pendiente: qué recurso es, de dónde sale y cuánto cuesta._

## Botín

**¿El equipo cambia las habilidades o solo las estadísticas?**

_Pendiente_

**¿Cuántos niveles de rareza tendrán los objetos?**

_Pendiente_

## Mundo

**¿El juego tendrá un mapa único, actos separados o zonas generadas al azar?**

_Pendiente_

**¿Cuántas horas de contenido quieres en la primera versión?**

_Pendiente_

## Enemigos

**¿Cuántos tipos de enemigo básicos quieres en el prototipo?**

Cuatro enemigos distintos, todos monstruos pequeños.

| Enemigo | Comportamiento | Qué pone a prueba |
| --- | --- | --- |
| Slime | Lento, va directo hacia ti | Aprender a apuntar |
| Murciélago | Rápido y frágil, ataca en grupo | Daño en área |
| Duende lanzador | Guarda distancia y dispara | Moverse y priorizar objetivos |
| Escarabajo acorazado | Resistente, embiste en línea recta | Posicionarse y esquivar |

Valores actuales en el prototipo (el mago tiene 100 de vida y velocidad 500):

| Enemigo | Vida | Velocidad | Ataque |
| --- | --- | --- | --- |
| Slime | 60 | 220 | 10 por segundo al contacto |
| Murciélago | 20 | 380 | 5 por segundo al contacto; avanza en zigzag y aparece en grupos de 3 |
| Duende lanzador | 40 | 260 | Piedra de 10 cada 2 s, esquivable; se mantiene entre 4,5 y 7,5 m y no dispara a través de paredes |
| Escarabajo acorazado | 150 | 130 | Embestida de 25 que empuja: avisa en rojo 0,8 s, embiste en línea recta y descansa 1,5 s |

El mapa de prueba mantiene cerca de los jugadores hasta 2 slimes, 3 murciélagos, 1 duende y 1 escarabajo.

**¿Habrá jefes en la primera versión?**

Por ahora no.

## Cooperativo

**¿Será para un jugador o también cooperativo?**

Ambos: se puede jugar solo o en grupos de hasta 4 jugadores.

## Historia

**¿Hay una historia central o el juego será más de sistemas y builds?**

_Pendiente_

## Alcance del prototipo

**¿Cuántas habilidades, enemigos y zonas quieres en el primer prototipo?**

- Clases: fuego, tierra, agua y viento, y al final hielo para probar las combinaciones
- Habilidades: 4 por clase (básica, fuerte, área y definitiva), 20 en total
- Zonas: una zona inicial
- Enemigos: 4 monstruos pequeños distintos
- Jefes: ninguno
