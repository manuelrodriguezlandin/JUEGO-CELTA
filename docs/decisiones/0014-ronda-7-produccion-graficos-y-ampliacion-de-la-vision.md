# 0014 · Ronda 7: producción y gráficos, y ampliación de la visión

- **Fecha:** 2026-12-15
- **Tipo:** diseño y producción (respuestas del director a las preguntas A1–A5 de `docs/informes/preguntas.html`), con una ampliación de la visión
- **Estado:** aceptada

## Contexto

El 14-12 el director pidió gráficos «más top», un castro fiel a la excavación y un relieve preciso. También dio autonomía para montar un estudio con varios agentes hacia un producto profesional. La ronda 7 preguntaba por:
- su ordenador;
- el orden del trabajo;
- los recursos gráficos;
- cómo se hacen las personas;
- cómo es Castrolandín al empezar.

El director respondió las 33 preguntas abiertas en el chat. Esta decisión recoge el bloque A; las demás están en 0015 a 0018.

## Decisión

1. **Ordenador (A1).**
   - El director tiene un PC potente, que no es esta terminal, y ahí quiere probar el juego.
   - El juego puede ser **muy exigente con la tarjeta gráfica y el procesador**: no hay que recortar calidad pensando en equipos modestos.
   - Las cifras exactas (CPU, GPU, memoria) siguen haciendo falta para fijar los objetivos de fotogramas por segundo (H0.6). Las mido yo la primera vez que trabaje en ese PC, como pide `CLAUDE.md`, sin pedírselas antes.
2. **Orden del trabajo y ampliación de la visión (A2).**
   - **Mecánicas y gráficos a la vez.** El director quiere las mecánicas muy elaboradas y los gráficos también, sin sacrificar ninguna de las dos.
   - **Gráficos al nivel de *Kingdom Come: Deliverance*.** Limpios, muy realistas y con muchos detalles funcionales.
   - **Un mundo vivo y funcional.** Todo tiene vida, se puede interactuar con todo y «nada está por estar»: cada objeto de la escena tiene una función en la simulación.
   - **Más adelante, el personaje propio:**
     - el jugador podrá crear su personaje y jugar en primera o en tercera persona;
     - además, sigue la vista de gestor, como en *Total War* o *Age of Empires* pero más realista.
   - **En la práctica:**
     - En la nube se elaboran las mecánicas del núcleo y se siguen mejorando los gráficos de referencia con Blender (ADR 0013). También se preparan los recursos y la cadena de trabajo que luego pasarán a Unreal.
     - En el PC del director empieza la porción vertical en Unreal: Castrolandín y su entorno real, el grupo fundador y un año jugable con gráficos finales.
3. **Recursos gráficos (A3).** Los mejores posibles. El director dice que se trabajará más en ello en el futuro.
   - Se empieza con bibliotecas de licencia clara: Quixel Megascans en Fab (comprobando antes su licencia y su coste) y Poly Haven (CC0).
   - Lo que es propio de la época (casas, ropa, herramientas, ganado) se modela aparte.
   - Lo que sea de pago se le propone con su coste y sus alternativas, como manda `CLAUDE.md`.
4. **Personas (A4).** Lo más realistas posible. El estudio hace la investigación que haga falta:
   - antropología física del Noroeste (estatura, complexión, desgaste y señales de trabajo en los esqueletos);
   - lo que diga el ADN antiguo del aspecto (pigmentación);
   - ropa, peinados y adornos documentados (Estrabón III 3, 7; torques y fíbulas).
   - La herramienta prevista es MetaHuman, tras comprobar su licencia.
5. **Castrolandín al empezar (A5).**
   - El cerro, el relieve y el borde de la croa son los reales desde el principio.
   - El grupo fundador levanta sus primeras cabañas. Lo que construye la comunidad por su cuenta sigue el patrón de lo que Castrolandín llegó a ser: la planta excavada es la guía de su crecimiento.
   - Además, la **construcción libre** es imprescindible. El jugador puede construir donde y como quiera y ampliar el castro más allá de la planta conocida, con las reglas de materiales y trabajo de cada época.
   - El códice enseña la planta excavada como «lo que se sabe que se construyó».

## Alternativas descartadas

- Parar la simulación para centrarse solo en los gráficos, o terminar la Fase 1 antes de tocar Unreal.
- Solo material propio y procedural.
- Empezar con el castro ya construido como en la excavación.
- Construcción solo libre, sin la planta real como guía.

## Consecuencias

- **Visión:** `docs/vision.md` conserva intacta la copia literal y añade un apartado «Ampliaciones del director» con lo de este punto 2, que remite aquí.
- **Listón gráfico:** sube de «mínimo *Total War: Attila*, aspirando a *Manor Lords*» a ***Kingdom Come: Deliverance***.
  - Ese nivel solo se alcanza en Unreal, con escaneos fotográficos, MetaHuman, animación de calidad y mucho trabajo de arte.
  - Los renders de Blender en la nube son referencia de aspecto y de escala, no el resultado final.
- **Hoja de ruta (`ESTADO.md`):**
  - la calidad visual sigue como objetivo 0;
  - la porción vertical en Unreal se adelanta en cuanto haya acceso al PC;
  - se añade una fase posterior para la creación de personaje y el juego en primera y tercera persona;
  - el modo individuo (H1.10) se prepara para ella.
- **Objetivos de rendimiento:** pensados para un equipo de gama alta; se fijan con las cifras medidas en el PC (H0.6).
- **Construcción:** la Fase 2 (construcción y herramientas) debe ofrecer construcción libre y, a la vez, que las casas que levanta la comunidad sola sigan la planta real como patrón.
- **Investigación nueva:** personas realistas del Noroeste en la Edad del Hierro (punto 4).
