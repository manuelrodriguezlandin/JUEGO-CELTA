# 0061 · Piedra de la interfaz: petroglifo en el granito y fósil solo en la pizarra

- **Fecha:** 2026-12-17 (mediodía)
- **Quién decide:** el director
- **Estado:** Decidida.
- **Relacionadas:** 0044 (marcos con motivos castreños), 0051 (dirección visual de los menús), `docs/historia/castros/castrolandin.md` §1.3 (la piedra del cerro).

## Mensajes literales

> en el menu como gestor la parte de arriba que es de piedra no se puede leer bien lo que pone, dile a xoan q lo arregle, además la piedra no tiene personalidad, lo suyo es q tuviese asi como algún petroglifillo pequeño o fósil y que todo se pueda leer claramente

Se le explicó el choque con la geología. Él respondió:

> pon el fósil solo en la de pizarra

## El choque y cómo se resuelve

- El granito de Castrolandín (granitoide migmatítico del Grupo de Lage) es una roca ígnea y no tiene fósiles.
- En Galicia, los fósiles salen en las pizarras y las pocas calizas del este y el norte. El geoparque de O Courel tiene fósiles del Cámbrico al Devónico, mal conservados por el metamorfismo (Iria, 17-12).

## Qué se decide

1. **La cabecera de granito** de El común lleva:
   - un petroglifo pequeño (combinación circular con cazoleta central y surco, picado, como los de Campo Lameiro, a unos 12 km);
   - cazoletas;
   - detalles naturales de la roca: veta de cuarzo o aplita, mica, óxido en una grieta, musgo en las juntas y líquenes en costra.
   - **Sin fósil.** Ya está en la maqueta (Xoán; visto bueno de Iria).
2. **El fósil va solo en la piedra de pizarra.** La variante de pizarra con un fósil pequeño se usará cuando el juego tenga zonas de pizarra, en el este de Galicia:
   - crinoide, braquiópodo o un trilobites pequeño y deformado;
   - nunca amonites.
   - Hasta entonces se queda en su archivo aparte, `tools/render/maqueta_menus/motivos/cabecera-pizarra-fosil.svg`, y no se usa con Castrolandín.
3. **La interfaz toma la piedra de la zona en la que se juega,** igual que la construcción (visión: materiales coherentes con cada zona de Galicia).
4. **Que todo se lea con claridad** es un requisito de toda la interfaz:
   - contraste mínimo de 4,5:1 en texto pequeño y de 3:1 en texto grande e iconos;
   - medido con `tools/render/maqueta_menus/contraste.js`;
   - el relieve de la piedra, siempre fuera de la zona del texto.
5. **Nota de Iria:** un petroglifo real está en una roca del monte, no en un bloque labrado. Como adorno de la interfaz se acepta; en el mundo del juego o en una escena, siempre en la roca viva.

## Qué hace el estudio

- **Xoán:**
  - mantiene la variante de pizarra lista para las zonas del este;
  - en Unreal, ancla los detalles de la piedra a los extremos y a los separadores, para que nunca tapen el texto.
- **Antía:** cuando haya zonas, la interfaz debe saber de qué roca es la zona de la partida, junto con los materiales de construcción.
