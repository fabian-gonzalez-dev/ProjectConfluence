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

| Clase | Papel | Básica | Especial |
| --- | --- | --- | --- |
| Fuego | Daño en área | Bola de fuego | Explosión que deja el suelo ardiendo |
| Tierra | Resistencia | Lanzar roca | Muro que bloquea enemigos |
| Agua | Control y apoyo | Chorro que ralentiza | Ola que empuja |
| Viento | Velocidad | Cuchilla rápida | Tornado que agrupa enemigos |

Más adelante se añadirán más especiales.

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

_Pendiente: habilidades de lava, vapor, rayo, madera y arena._

## Combate

**¿Qué habilidad de movilidad tendrá el jugador (teletransporte, dash, esquiva)?**

Ninguna por ahora.

**¿El combate será de apuntar y disparar, o de preparar y encadenar habilidades?**

Muy simple: apuntar y disparar las habilidades de tu clase de magia.

- El ataque básico hace el mismo daño y tiene la misma velocidad de ataque en todas las clases, sin excepciones.
- Al mantener el clic izquierdo, el ataque básico se repite solo.
- La rueda del ratón acerca y aleja la cámara.
- Al reaparecer, el mago es invulnerable durante 2 segundos.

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
| Escarabajo acorazado | Resistente, embiste en línea recta | Posicionarse y usar el muro |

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
- Habilidades: 2 por clase (básica y especial), 10 en total
- Zonas: una zona inicial
- Enemigos: 4 monstruos pequeños distintos
- Jefes: ninguno
