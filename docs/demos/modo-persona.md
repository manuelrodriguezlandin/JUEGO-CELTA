# Demo · Modo persona en el prototipo de texto (B1, ADR 0050)

Llevas a una persona del castro y vives su día franja a franja (mañana, tarde, velada y noche). Ella tiene sus necesidades: se cansa, come, pasa frío, se moja y puede enfermar (A1 y A2a, ADR 0047 y 0049).

## Cómo probarlo (en el PC, tras compilar: `tareas-pc.md` §2)

```
galsim_texto --seed 7
```

Dentro, escribe una orden por línea:

1. `dia 30` para pasar al día 30 de la partida.
2. `gente` para ver quién es quién (el número entre corchetes es su id).
3. `llevar 28` para llevar a Boutius.
4. `seguir` pasa a la siguiente franja; también `hacer descansar`, `ir bosque`, `hablar 67 como-esta`, `hablar 67 ayuda`, `no-comer`, `secarse` o `aguantar`.
5. Por la noche: `dormir`, `dormir-aqui` o `velar`.
6. `dias 5` vive cinco días seguidos; `guardar prueba` y `cargar prueba` guardan y siguen la partida.
7. `soltar` vuelve a la vista de gestor.

**En qué fijarse:** cómo dice que está («descansado», «algo cansado», «cansado»), si comió, si pasó frío anoche, la lluvia y lo que pasa si te mojas; y que, al soltarla, lo que decidiste para mañana queda dicho.

## Lo que sale (partida real de la QA, semilla 7, día 30)

```
Ahora llevas a Boutius [28]. Vives el día de mañana franja a franja (escribe «ayuda»).
— Mañana · 20 de abril de 300 a. C. · Boutius (40 años), de la casa de Dovaecia —
Estás en Castro, con Albura [7] (Construir), Camalus [22] (Construir), Aucalus [54] (Construir), Clutosus [67] (Construir), Pintamus [82] (Construir), Arquius [92] (Construir) y 2 más. Haces: Construir.
Se espera de ti: Construir.
Cómo estás: descansado. Anoche pasaste frío.

— Tarde · 20 de abril de 300 a. C. · Boutius (40 años), de la casa de Dovaecia —
Estás en Castro, con Albura [7] (Construir), Camalus [22] (Construir), Apana [46] (Construir), Clutosus [67] (Construir), Deocena [74] (Construir), Pintamus [82] (Construir) y 4 más. Haces: Construir.
Se espera de ti: Construir.
Cómo estás: algo cansado. Has comido al salir. Anoche pasaste frío.

— Velada · 20 de abril de 300 a. C. · Boutius (40 años), de la casa de Dovaecia —
Estás en Casa, con Dovaecia [14] (Descansar), Acca [112] (Cuidar), Toutona [122] (Descansar), Arquius [138] (Descansar). Haces: Cuidar.
Se espera de ti: Cuidar.
Cómo estás: cansado. Has comido al salir. Anoche pasaste frío.

— Noche · 20 de abril de 300 a. C. · Boutius —
Hoy has hecho: Construir · Construir · Cuidar.
Duermes en el abrigo, sin frío. Acabas el día cansado.
Has comido bien.
— Mañana · 21 de abril de 300 a. C. · Boutius (40 años), de la casa de Dovaecia —
Estás en Castro, con Camalus [22] (Construir), Aucalus [54] (Construir), Clutosus [67] (Construir), Pintamus [82] (Construir), Aucalus [88] (Construir), Triteus [89] (Construir) y 3 más. Haces: Construir.
Llueve.
Se espera de ti: Construir.
Cómo estás: algo cansado. Anoche no pasaste frío.

Sueltas a Boutius [28]. Lo que decidiste para mañana queda dicho; el resto del día sigue la agenda.
```
