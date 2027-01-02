# Simulation core: a static library with no engine or graphics dependencies.

add_library(galsim_core STATIC
  src/fixed.cpp
  src/random.cpp
  src/calendar.cpp
  src/agenda.cpp
  src/assembly.cpp
  src/construction.cpp
  src/construction_data.cpp
  src/demography.cpp
  src/economy.cpp
  src/epochs.cpp
  src/farming.cpp
  src/food.cpp
  src/food_lending.cpp
  src/food_trade.cpp
  src/food_outside.cpp
  src/food_orders.cpp
  src/livestock.cpp
  src/names.cpp
  src/needs.cpp
  src/life.cpp
  src/life_talk.cpp
  src/talk.cpp
  src/weather.cpp
  src/wild_foods.cpp
  src/zones.cpp
  src/mountain.cpp
  src/larder.cpp
  src/arrivals.cpp
  src/weddings.cpp
  src/day_memory.cpp
  src/larder_memory.cpp
  src/larder_projection.cpp
  src/prestige.cpp
  src/conflict_data.cpp
  src/neighbours.cpp
  src/conflicts.cpp
  src/conflicts_defence.cpp
  src/conflicts_plan.cpp
  src/conflicts_theft.cpp
  src/conflicts_pleas.cpp
  src/card_data.cpp
  src/death_causes.cpp
  src/kinship.cpp
  src/sites.cpp
  src/skills.cpp
  src/naming.cpp
  src/event_log.cpp
  src/orders.cpp
  src/json.cpp
  src/people.cpp
  src/scenario.cpp
  src/settlements.cpp
  src/world.cpp
  src/serialization.cpp
  src/c_api.cpp
)
add_library(galsim::core ALIAS galsim_core)

target_include_directories(galsim_core PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_compile_features(galsim_core PUBLIC cxx_std_20)

# Shared warning/sanitizer settings for every target of the core.
add_library(galsim_build_flags INTERFACE)
if(MSVC)
  target_compile_options(galsim_build_flags INTERFACE /W4 /permissive- /utf-8)
  if(GALSIM_WARNINGS_AS_ERRORS)
    target_compile_options(galsim_build_flags INTERFACE /WX)
  endif()
else()
  target_compile_options(galsim_build_flags INTERFACE
    -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow)
  if(GALSIM_WARNINGS_AS_ERRORS)
    target_compile_options(galsim_build_flags INTERFACE -Werror)
  endif()
  if(GALSIM_SANITIZE)
    target_compile_options(galsim_build_flags INTERFACE
      -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(galsim_build_flags INTERFACE -fsanitize=address,undefined)
  endif()
endif()

target_link_libraries(galsim_core PRIVATE galsim_build_flags)
if(GALSIM_SANITIZE AND NOT MSVC)
  # Consumers must link the sanitizer runtime too.
  target_link_options(galsim_core INTERFACE -fsanitize=address,undefined)
endif()

# Text prototype of "Un año en Castrolandín" (ADR 0027): the game logic is a
# small library so that the tests drive it without a keyboard.
# Always built: Unreal links it too, for the C bridge of block 3 (galsim/c_game.h,
# ADR 0045, P1034): cmake --build --preset unreal --target galsim_text.
add_library(galsim_text STATIC apps/galsim_texto/text_game.cpp apps/galsim_texto/person_mode.cpp
            apps/galsim_texto/zones_text.cpp apps/galsim_texto/command_text.cpp
            apps/galsim_texto/conflicts_text.cpp apps/galsim_texto/herd_text.cpp apps/galsim_texto/larder_text.cpp apps/galsim_texto/larder_export.cpp
            apps/galsim_texto/debts_text.cpp apps/galsim_texto/arrivals_text.cpp apps/galsim_texto/weddings_text.cpp apps/galsim_texto/trade_text.cpp apps/galsim_texto/outside_text.cpp apps/galsim_texto/table_text.cpp apps/galsim_texto/talk_text.cpp apps/galsim_texto/mountain_text.cpp
            apps/galsim_texto/visit_text.cpp apps/galsim_texto/mourning_text.cpp apps/galsim_texto/bridge_text.cpp apps/galsim_texto/c_game.cpp
            apps/galsim_texto/news_text.cpp apps/galsim_texto/goals_text.cpp apps/galsim_texto/sites_text.cpp apps/galsim_texto/cards_text.cpp apps/galsim_texto/cards_more.cpp apps/galsim_texto/cards_theft.cpp apps/galsim_texto/pleas_text.cpp)
target_include_directories(galsim_text PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/apps/galsim_texto)
target_link_libraries(galsim_text PUBLIC galsim::core PRIVATE galsim_build_flags)

if(GALSIM_BUILD_CLI)
  add_executable(galsim_texto apps/galsim_texto/main.cpp)
  target_link_libraries(galsim_texto PRIVATE galsim_text galsim_build_flags)
  target_compile_definitions(galsim_texto PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")

  add_executable(galsim_cli apps/galsim_cli/main.cpp)
  target_link_libraries(galsim_cli PRIVATE galsim::core galsim_build_flags)
  set_target_properties(galsim_cli PROPERTIES OUTPUT_NAME galsim)
  # Default data directory for development runs; override with --datos.
  target_compile_definitions(galsim_cli PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")

  # Criteria of the daily agenda (ADR 0026): galsim_agenda_criteria --comprobar.
  add_executable(galsim_agenda_criteria apps/agenda_criteria/main.cpp)
  target_link_libraries(galsim_agenda_criteria PRIVATE galsim::core galsim_build_flags)
  target_compile_definitions(galsim_agenda_criteria PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")

  # Performance tests and profile of the core (ADR 0029, 0041): galsim_bench [--perfil].
  add_executable(galsim_bench apps/galsim_bench/main.cpp)
  target_link_libraries(galsim_bench PRIVATE galsim::core galsim_text galsim_build_flags)
  target_compile_definitions(galsim_bench PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
  # Criteria of the food (ADR 0031): galsim_food_criteria --comprobar.
  add_executable(galsim_food_criteria apps/food_criteria/main.cpp apps/food_criteria/danger.cpp)
  target_link_libraries(galsim_food_criteria PRIVATE galsim::core galsim_text galsim_build_flags)
  target_compile_definitions(galsim_food_criteria PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
  # Criteria of the skills (ADR 0037): galsim_skill_criteria --comprobar.
  add_executable(galsim_skill_criteria apps/skill_criteria/main.cpp)
  target_link_libraries(galsim_skill_criteria PRIVATE galsim::core galsim_build_flags)
  target_compile_definitions(galsim_skill_criteria PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
  # Criteria of the construction (ADR 0043): galsim_build_criteria --comprobar.
  add_executable(galsim_build_criteria apps/build_criteria/main.cpp apps/build_criteria/material.cpp)
  target_link_libraries(galsim_build_criteria PRIVATE galsim::core galsim_text galsim_build_flags)
  target_compile_definitions(galsim_build_criteria PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
  # Criteria of the two ways of playing (ADR 0053): galsim_life_criteria --comprobar.
  add_executable(galsim_life_criteria apps/life_criteria/main.cpp apps/life_criteria/talk_criteria.cpp apps/life_criteria/rhythm_criteria.cpp)
  target_link_libraries(galsim_life_criteria PRIVATE galsim::core galsim_text galsim_build_flags)
  target_compile_definitions(galsim_life_criteria PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
  # Criteria of the needs (ADR 0047): galsim_needs_criteria --comprobar.
  add_executable(galsim_needs_criteria apps/needs_criteria/main.cpp)
  target_link_libraries(galsim_needs_criteria PRIVATE galsim::core galsim_build_flags)
  target_compile_definitions(galsim_needs_criteria PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
  # Criteria of the work zones and errands (ADR 0055): galsim_zone_criteria --comprobar.
  add_executable(galsim_zone_criteria apps/zone_criteria/main.cpp)
  target_link_libraries(galsim_zone_criteria PRIVATE galsim::core galsim_build_flags)
  target_compile_definitions(galsim_zone_criteria PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
  # Criteria of the herds of the food (H1.5, ADR 0067): galsim_herd_criteria --comprobar.
  add_executable(galsim_herd_criteria apps/herd_criteria/main.cpp)
  target_link_libraries(galsim_herd_criteria PRIVATE galsim::core galsim_build_flags)
  target_compile_definitions(galsim_herd_criteria PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")

  # Criteria of the conflicts and the war (ADR 0063): galsim_conflict_criteria --comprobar.
  add_executable(galsim_conflict_criteria apps/conflict_criteria/main.cpp apps/conflict_criteria/weddings.cpp apps/conflict_criteria/pleas.cpp)
  target_link_libraries(galsim_conflict_criteria PRIVATE galsim::core galsim_text galsim_build_flags)
  target_compile_definitions(galsim_conflict_criteria PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")

  # Criteria of the economy, E1 the larder in sight (ADR 0076): galsim_economy_criteria --e1 --comprobar.
  add_executable(galsim_economy_criteria apps/economy_criteria/main.cpp apps/economy_criteria/e3.cpp
                 apps/economy_criteria/e3c.cpp apps/economy_criteria/e4.cpp apps/economy_criteria/despensa2.cpp)
  target_link_libraries(galsim_economy_criteria PRIVATE galsim::core galsim_text galsim_build_flags)
  target_compile_definitions(galsim_economy_criteria PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
  # Criteria of the mountain that comes back (ADR 0075): galsim_monte_criteria --comprobar.
  add_executable(galsim_monte_criteria apps/monte_criteria/main.cpp)
  target_link_libraries(galsim_monte_criteria PRIVATE galsim::core galsim_build_flags)
  target_compile_definitions(galsim_monte_criteria PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")

  # Criteria of the people from outside (ADR 0091): galsim_arrival_criteria --comprobar.
  add_executable(galsim_arrival_criteria apps/arrival_criteria/main.cpp)
  target_link_libraries(galsim_arrival_criteria PRIVATE galsim::core galsim_build_flags)
  target_compile_definitions(galsim_arrival_criteria PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")

  # Criteria of the command of El común (ADR 0062): galsim_prestige_criteria --comprobar.
  add_executable(galsim_prestige_criteria apps/prestige_criteria/main.cpp)
  target_link_libraries(galsim_prestige_criteria PRIVATE galsim::core galsim_build_flags)
  target_compile_definitions(galsim_prestige_criteria PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
  # The caps of the decision cards (ADR 0099): galsim_card_criteria --comprobar.
  add_executable(galsim_card_criteria apps/card_criteria/main.cpp)
  target_link_libraries(galsim_card_criteria PRIVATE galsim::core galsim_text galsim_build_flags)
  target_compile_definitions(galsim_card_criteria PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
  # Criteria of the assembly (ADR 0028): galsim_assembly_criteria --comprobar.
  add_executable(galsim_assembly_criteria apps/assembly_criteria/main.cpp)
  target_link_libraries(galsim_assembly_criteria PRIVATE galsim::core galsim_build_flags)
  target_compile_definitions(galsim_assembly_criteria PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
endif()

if(GALSIM_BUILD_TESTS)
  add_executable(galsim_tests
    tests/test_main.cpp
    tests/test_fixed.cpp
    tests/test_random.cpp
    tests/test_robustness.cpp
    tests/test_death_causes.cpp
    tests/test_calendar.cpp
    tests/test_agenda.cpp
    tests/test_mourning.cpp
    tests/test_assembly.cpp
    tests/test_food.cpp
    tests/test_food_life.cpp
    tests/test_trade.cpp
    tests/test_castro_week1.cpp
    tests/test_outside.cpp
    tests/test_table.cpp
    tests/test_herd.cpp
    tests/test_skills.cpp
    tests/test_construction.cpp
    tests/test_needs.cpp
    tests/test_life.cpp
    tests/test_talk.cpp
    tests/test_zones.cpp
    tests/test_mountain.cpp
    tests/test_larder.cpp
    tests/test_larder_v2.cpp
    tests/test_larder_interface.cpp
    tests/test_prestige.cpp
    tests/test_conflict_data.cpp
    tests/test_neighbours.cpp
    tests/test_conflicts.cpp
    tests/test_pleas.cpp
    tests/test_defence.cpp
    tests/test_defence_4b.cpp
    tests/test_theft.cpp
    tests/test_raid.cpp
    tests/test_arrivals.cpp
    tests/test_weddings.cpp
    tests/test_demography.cpp
    tests/test_economy.cpp
    tests/test_epochs.cpp
    tests/test_farming.cpp
    tests/test_livestock.cpp
    tests/test_names.cpp
    tests/test_wild_foods.cpp
    tests/test_kinship.cpp
    tests/test_sites.cpp
    tests/test_naming.cpp
    tests/test_settlements.cpp
    tests/test_founding.cpp
    tests/test_event_log.cpp
    tests/test_json.cpp
    tests/test_people.cpp
    tests/test_world.cpp
    tests/test_orders.cpp
    tests/test_serialization.cpp
    tests/test_c_api.cpp
    tests/test_golden.cpp
    tests/test_text_game.cpp
    tests/test_text_lead.cpp
    tests/test_text_cards.cpp
    tests/test_text_story.cpp
    tests/test_text_lend.cpp
    tests/test_person_mode.cpp
  )
  target_include_directories(galsim_tests SYSTEM PRIVATE
    ${PROJECT_SOURCE_DIR}/third_party/doctest)
  target_link_libraries(galsim_tests PRIVATE galsim::core galsim_text galsim_build_flags)
  target_compile_definitions(galsim_tests PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
  # galsim_tests runs in ctest as GALSIM_TEST_SHARDS shards by doctest index,
  # so that they run in parallel (ADR 0096); galsim_tests_shards checks that
  # they cover every case exactly once. All carry the label "unidad".
  set(GALSIM_TEST_SHARDS 48)
  math(EXPR galsim_last_shard "${GALSIM_TEST_SHARDS} - 1")
  foreach(shard RANGE ${galsim_last_shard})
    add_test(NAME galsim_tests_${shard}
             COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:galsim_tests>
                     -DSHARD=${shard} -DSHARDS=${GALSIM_TEST_SHARDS}
                     -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/shard.cmake)
    set_tests_properties(galsim_tests_${shard} PROPERTIES LABELS unidad)
  endforeach()
  add_test(NAME galsim_tests_shards
           COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:galsim_tests>
                   -DSHARDS=${GALSIM_TEST_SHARDS} -DCHECK=1
                   -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/shard.cmake)
  set_tests_properties(galsim_tests_shards PROPERTIES LABELS unidad)

  # The public C interface used from plain C11, as a foreign front-end would.
  # Linked as C++ so that the core's C++ runtime comes along.
  function(galsim_c_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE galsim::core galsim_text)
    set_target_properties(${name} PROPERTIES LINKER_LANGUAGE CXX)
    target_compile_definitions(${name} PRIVATE GALSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
    if(MSVC)
      target_compile_options(${name} PRIVATE /W4 /utf-8)
      if(GALSIM_WARNINGS_AS_ERRORS)
        target_compile_options(${name} PRIVATE /WX)
      endif()
    else()
      target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow)
      if(GALSIM_WARNINGS_AS_ERRORS)
        target_compile_options(${name} PRIVATE -Werror)
      endif()
      if(GALSIM_SANITIZE)
        target_compile_options(${name} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
      endif()
    endif()
    add_test(NAME ${name} COMMAND ${name})
  endfunction()
  galsim_c_test(c_api_smoke tests/c_api_smoke.c)
  # The exact sequence of calls of the Unreal layer (ADR 0045, galsim/c_frontend.h).
  galsim_c_test(c_frontend_sequence tests/c_frontend_sequence.c)
  # Block 3 (galsim/c_game.h): the game of the text behind the C boundary, as
  # FGalSimWorker reads it (ADR 0045, P1034).
  galsim_c_test(c_game_sequence tests/c_game_sequence.c)
  # The pure logic of the clock and of what the scene shows at each moment of the day in Unreal (GalSimClock.h,
  # GalSimDayShow.h: C++ with no engine), from game/Pruebas (outside the Unreal modules).
  galsim_c_test(unreal_reloj_dia ${PROJECT_SOURCE_DIR}/game/Pruebas/reloj_dia.cpp)
  target_include_directories(unreal_reloj_dia PRIVATE ${PROJECT_SOURCE_DIR}/game/Plugins/GalSim/Source/GalSimRuntime/Public)
  # The assembly in a ring, the baskets between houses and the cold by the fire (GalSimCastroShow.h, P1830-P1833).
  galsim_c_test(unreal_castro_show ${PROJECT_SOURCE_DIR}/game/Pruebas/castro_escena.cpp)
  target_include_directories(unreal_castro_show PRIVATE ${PROJECT_SOURCE_DIR}/game/Plugins/GalSim/Source/GalSimRuntime/Public)

  # A year played by script with galsim_texto, repeated from its recorded
  # orders by galsim_texto --repetir and by galsim --ordenes: same hash (ADR 0027).
  if(GALSIM_BUILD_CLI)
    # Blocks 3 and 4 (ADR 0045, P1034): the C interface writes what galsim_texto
    # writes, also giving the orders of El común (assembly, zones and errands,
    # command, the theft, the larder) and led in a person (llevar ... soltar).
    foreach(guion un_ano zonas mando robo despensa llevar)
      if(guion STREQUAL "un_ano")
        set(_name texto_interfaz)
      else()
        set(_name texto_interfaz_${guion})
      endif()
      add_test(NAME ${_name}
        COMMAND ${CMAKE_COMMAND}
          -DTEXTO=$<TARGET_FILE:galsim_texto>
          -DINTERFAZ=$<TARGET_FILE:c_game_sequence>
          -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/${guion}.txt
          -DWORK=${CMAKE_CURRENT_BINARY_DIR}/${_name}
          -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_interfaz.cmake)
    endforeach()
    # Block 5 (Una vida): the same with the scripts of Una vida, with their options.
    foreach(vida visita,--sin-vecinos,--seed,42 robo_vida,--seed,9 robo_vida_averiguar,--seed,9,--pruebas pleito,--seed,9 balde_alba,--seed,30 mesa,--sin-vecinos,--seed,5)
      string(REPLACE "," ";" _parts "${vida}")
      list(POP_FRONT _parts guion)
      add_test(NAME texto_interfaz_${guion}
        COMMAND ${CMAKE_COMMAND}
          -DTEXTO=$<TARGET_FILE:galsim_texto>
          -DINTERFAZ=$<TARGET_FILE:c_game_sequence>
          -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/${guion}.txt
          -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_interfaz_${guion}
          "-DOPTS=--modo;vida;${_parts}"
          -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_interfaz.cmake)
    endforeach()
    # Calidad 0082 d (Uxía's QA 2): every fix of the text, seen on screen
    # (guiones/se_ve/<caso>.txt and its .esperado).
    # parto: A4, the day of the birth (calidad-0082.md §13.6).
    foreach(caso robo_su_castro_muerto robo_historia_junta robo_por_que_postura robo_dos_partidas robo_ir_a_por_corta robo_caso_cerrado robo_vida_alba robo_ir_a_por robo_ir_a_por_va robo_ir_a_por_golpes robo_ir_a_por_vida robo_ir_a_por_cede robo_ir_a_por_mas robo_tarde_sin_nombre charla_robo_casa robo_dos_noche robo_alcanzados robo_soltaron robo_negaron_dos robo_dejado robo_vida_noche charla_robo_parte vida_dormir_dejar vida_dormir_partida robo_cercado_intento robo_forzado_fuera robo_forzado_falla robo_orden_dia robo_devuelta_sin_reclamar robo_vida_preguntar robo_paces robo_perdido robo_ver_ganado robo_pista_fuerte robo_investigacion robo_cercado_herida robo_pista_corta robo_fuera robo_preguntar robo_cerrados robo_lluvia robo_acusar_sin_nada robo_vida_investigar robo_acusar_pronto vigias techo_pasivo respuestas responder_dos pena cuidar_tarde comun metas meta_cumplida concordia te_escuchan matanza asamblea_porque parto meta_ganado acopio oficios tarjetas dudas despensa_estados despensa_cargar despensa_prevision despensa_categoria obra_parada charla_grupos obra_despacio unidades duelo sitios_tarjeta sitios_elegir sitios_ficha sitios_ayuda sitios_despues cargar_du12 comida_una_palabra comida_sin_corte comida_corte prestar_simiente techo_sin_acabar zonas_rechazo trueque_pares pelea_orden vida_todo_el_dia novedades_dos sitios_desplaza robo_casa_sola_orden robo_parte_viejo parte_repite sitios_rehacer sitios_por_el_sitio duelo_vida duelo_alba robo_hijos_ida duelo_vida_puerta vida_pariente_fuera trueque_cambiar mesa_vueltas mesa_oye mesa_trato_semana llegada llegada_no llegada_copia_vida llegada_copia_llevar mesa_superada mesa_otra_casa mesa_trueque_vida cambiar_al_reves llegada_nombres trueque_tres llegada_les_da regalo mesa_tope mesa_no_encabeza mesa_tantear_tres mesa_sin_respuesta mesa_se_dice mesa_simiente mesa_nombre_compuesto despensa_simiente_grano llegada_vida llegada_ficha novedades_el_de llegada_pleito llegada_pareja boda regalo_nadie regalo_ayuda regalo_cuentas regalo_una_cuenta asamblea_razon_pesos boda_dias_corta boda_viene_corta boda_noche_seguir boda_se_fue boda_vista boda_casa_antes regalo_lazo regalo_convite regalo_convite_preparar boda_llevar_viene boda_llevar_va regalo_robo regalo_cerdo dia0_tarjetas tarjetas_asamblea tarjetas_comida tarjetas_robo tarjetas_robo_dos tarjetas_encargo tarjetas_campo regalo_ovejas despensa_ganado dirige_casa quemar_compartido sondeo_sale pleito_mediado pleito_zanjado)
      add_test(NAME texto_se_ve_${caso}
        COMMAND ${CMAKE_COMMAND}
          -DTEXTO=$<TARGET_FILE:galsim_texto>
          -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/se_ve/${caso}.txt
          -DESPERADO=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/se_ve/${caso}.esperado
          -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_se_ve_${caso}
          -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_se_ve.cmake)
    endforeach()
    add_test(NAME texto_repeticion
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGALSIM=$<TARGET_FILE:galsim_cli>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/un_ano.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_repeticion
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_repeticion.cmake)
    # The same year played straight and saved, quit and loaded halfway: same
    # hash and orders (ADR 0033).
    add_test(NAME texto_guardar
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/un_ano.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_guardar
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_guardar.cmake)
    # DU12a (ADR 0033): saved and loaded at day 359 of Uxía's game of the five odd
    # things, the report, the header, the news, «obras» and «zonas» of that day
    # and what follows say byte for byte what the straight game said.
    add_test(NAME texto_guardar_du12
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/du12_cargar.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_guardar_du12
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_guardar_igual.cmake)
    # «Una vida» by script: repeated from its orders and saved and loaded
    # halfway, with the same hash (ADR 0053).
    add_test(NAME texto_vida
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGALSIM=$<TARGET_FILE:galsim_cli>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/una_vida.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_vida
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_vida.cmake)
    # The visits of Una vida (conversacion.md §12.14, P1046-P1051): one kept and one in
    # vain, repeated from its orders and saved, quit and loaded with a visit promised.
    add_test(NAME texto_visita
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGALSIM=$<TARGET_FILE:galsim_cli>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/visita.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_visita
        "-DNEEDLES=Velada: a casa de los de Alluquius, el mayor, a ver a Vereus.;Vereus está junto al fuego.;Vereus te dice: «;Has ido a ver a Vereus, como dijiste.;(Irás en la velada. Antes de salir se para el tiempo, por si prefieres quedarte.);Ya es la velada: toca ir a casa de los de Alluquius, el mayor, a ver a Vereus.;(Para quedarte en casa: hacer cuidar.)"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_vida.cmake)

    # P1221 a: no «Mañana iré…» on the eve of an assembly (seed 42, Alluquius, 19-III-299, a
    # fever; Reburra's 20-VI-300 was the second telling of a death, gone with calidad 0082 d B2).
    add_test(NAME texto_visita_asamblea
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGALSIM=$<TARGET_FILE:galsim_cli>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/visita_asamblea.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_visita_asamblea
        "-DTEXTO_OPTS=--sin-vecinos;--sin-colocar"
        -DGALSIM_OPTS=--sin-colocar
        "-DNEEDLES=Cuando pueda, iré. (Mañana se juntan las casas.);Le dices: «Cuando pueda, iré.»"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_vida.cmake)

    # QA 4 of the visits (Q4-1, P1226): what the dawn knows closes the promise before the
    # agenda plans the day (seed 30: with fever she stays at home, not at the visit; seed 28 until
    # the birth with a woman of another house, calidad 0082c; seed 1 and the work until P1301), and the
    # night reads her body at the start of the slot (seed 5: she went, then caught a catarro).
    add_test(NAME texto_balde_alba
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGALSIM=$<TARGET_FILE:galsim_cli>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/balde_alba.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_balde_alba
        -DTEXTO_OPTS=
        -DGALSIM_OPTS=--vecinos
        -DSEED=30
        "-DNEEDLES=Con esta calentura no vas a ir a ver a Abana.;Hoy has hecho: descansar."
        "-DABSENT=Hoy has hecho: descansar · descansar · reunirse."
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_vida.cmake)
    add_test(NAME texto_balde_noche
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGALSIM=$<TARGET_FILE:galsim_cli>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/balde_noche.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_balde_noche
        -DTEXTO_OPTS=--sin-colocar
        "-DGALSIM_OPTS=--vecinos;--sin-colocar"
        -DSEED=5
        "-DNEEDLES=Has cogido un catarro.;Has ido a ver a Reburrus, como dijiste.;Ya es la velada: toca ir a casa de los de Medamus, el mayor, a ver a Reburrus."
        "-DABSENT=No has podido ir a ver a Reburrus"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_vida.cmake)

    # E2d (economia.md §16.6, P1279): in Una vida a kin house asks hers for grain (seed 18, Clutamus;
    # seed 12, Mearus, before the data of P1632-P1637): «la mitad», then his house asks (903) and
    # forgives (906); repeated and saved with the answer of the day.
    add_test(NAME texto_pide_vida
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGALSIM=$<TARGET_FILE:galsim_cli>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/pide_vida.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_pide_vida
        -DTEXTO_OPTS=--sin-colocar
        "-DGALSIM_OPTS=--vecinos;--sin-colocar"
        -DSEED=18
        "-DNEEDLES=Se te acerca Arquius: «;Si nos dejáis algo, os lo devolvemos en cuanto seguemos.;  2 Os podemos dejar la mitad.;Le dices: «Os podemos dejar la mitad.»;Le dices: «Lo que nos debéis, dejadlo: ya está.»"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_vida.cmake)

    # E3c (ADR 0083, §17.7): the table of Una vida (seed 5, Vecius): the rounds of a day cut at «# Mitad»
    # with the decisions open, and the trade of the week offered to her house (914), yes and no
    # (Burnus asks two baskets for a sheep since the data of P1632-P1637; before, one and a half).
    add_test(NAME texto_mesa_vida
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGALSIM=$<TARGET_FILE:galsim_cli>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/mesa.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_mesa_vida
        -DSEED=5
        "-DNEEDLES=Camalus: «¿Todo eso por una oveja? Eso no se le pide a un vecino.»;Camalus: «Más de cesto y medio de cebada no podemos daros. Lo dejamos aquí.»;Camalus: «Hecho. Mañana os llevamos la cebada.»;Se te acerca Burnus: «Nos falta grano hasta la siega. ¿Nos daríais dos cestos de escanda por una oveja?»;Burnus: «Hecho. Mañana os traemos la oveja.»;Le dices: «Por eso, no.»"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_vida.cmake)

    # E2d (§20 of the bank): what was lent comes back, told in the evening (seed 17, Nicer, since the data of P1632-P1637; before, seed 15, Boutius).
    add_test(NAME texto_devuelven
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGALSIM=$<TARGET_FILE:galsim_cli>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/devuelven.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_devuelven
        -DTEXTO_OPTS=
        -DGALSIM_OPTS=--vecinos
        -DSEED=17
        "-DNEEDLES=Reburrus: «Lo del verano: aquí está, todo."
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_vida.cmake)

    # P1100 (ADR 0063 §20.13): in Una vida, the night of a theft heard whose
    # party she leads (seed 9, Veroblius): she decides the chase and the
    # encounter; repeated from its orders (also by galsim --vecinos --modo
    # vida) and saved in that night, quit and loaded.
    add_test(NAME texto_robo_vida
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGALSIM=$<TARGET_FILE:galsim_cli>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/robo_vida.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_robo_vida
        -DTEXTO_OPTS=--sin-colocar
        "-DGALSIM_OPTS=--vecinos;--sin-colocar"
        -DSEED=9
        "-DNEEDLES=ROBO DE ESTA NOCHE · Tu casa · las dos vacas;· Encabezas tú.;Si no dices nada: sales tras ellos esta noche con;lo decide tu carácter;Juntas a cinco y salís a media mañana;Si los alcanzáis, hablarás con ellos: devolverán al menos la mitad;Anoche los de abajo se llevaron las dos vacas de tu casa: juntas gente para salir;Juntaste gente y salisteis;Llegasteis tarde: con lo que tardasteis en salir, ya no había a quién alcanzar"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_vida.cmake)

    # M2b (conversacion.md §13.5): a dispute between two other houses told in Una vida
    # (seed 9, Adronus), the side asked and kept in «sabes» (P1156), also after loading.
    add_test(NAME texto_pleito
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGALSIM=$<TARGET_FILE:galsim_cli>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/pleito.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_pleito
        "-DTEXTO_OPTS=--sin-colocar;--sin-bodas"
        "-DGALSIM_OPTS=--vecinos;--sin-colocar;--sin-bodas"
        -DSEED=9
        "-DNEEDLES=Viriatus: «Hubo empujones y golpes entre los de Veroblius y los de Vecius.»;Le dices: «¿Y vosotros de parte de quién estáis?»;Viriatus: «Con ninguno. Que lo arreglen ellos.»;Que los de Veroblius y los de Vecius llegaron a las manos; te lo dijo Viriatus, de oídas;Lo de los de Veroblius y los de Vecius: los de Viriatus no están ni con los de Veroblius ni con los de Vecius"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_vida.cmake)

    # The same with a year of zones and errands (ADR 0055): repeated from its
    # orders, and saved, quit and loaded halfway.
    add_test(NAME texto_zonas
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGALSIM=$<TARGET_FILE:galsim_cli>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/zonas.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_zonas
        "-DNEEDLES=se marca la zona;coge el campo;dice que sí;Cuenta:;rinde por estación;Leñera"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_repeticion.cmake)
    add_test(NAME texto_zonas_guardar
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/zonas.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_zonas_guardar
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_guardar.cmake)
    # The command of El común (ADR 0062): a "no" commanded with prestige and a
    # year of seasons closed; repeated from its orders and saved halfway.
    add_test(NAME texto_mando
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGALSIM=$<TARGET_FILE:galsim_cli>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/mando.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_mando
        "-DNEEDLES=Mandar · 10;porque lo mandas;Prestigio: 20 · Te escuchan (confianza 53;por debajo de 30, «Te oyen»;al cerrar la estación;Burnus (mandaste a su casa);la meta del año es techo para todas las casas;Confianza media 59 (+1 desde la estación pasada): «Te escuchan»; «Te siguen» en 65."
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_repeticion.cmake)
    add_test(NAME texto_mando_guardar
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/mando.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_mando_guardar
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_guardar.cmake)

    # The mountain that comes back (ADR 0075, M1a and M1b): a year of fields,
    # patches and paths, a path opened and two burns of the castro's mountain
    # (one «mañana», whose fire escapes to a house's field, M1c; one «el primer
    # día bueno»); repeated from its orders and
    # saved, quit and loaded halfway.
    add_test(NAME texto_monte
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGALSIM=$<TARGET_FILE:galsim_cli>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/monte.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_monte
        "-DTEXTO_OPTS=--sin-vecinos;--sin-tarjetas"
        "-DNEEDLES=EL MONTE · Castrolandín;el sitio: ;Pasto: ;Se han tapado de hierba las sendas;Campos:;Ya está abierta la senda del vado;no hace falta abrirla;Se quemó el monte del castro. El humo se vio desde todo el valle;aún está negro y no queda qué quemar;Sustituye a la quema que estaba prevista;El fuego saltó al campo de la casa de;Linda con: "
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_repeticion.cmake)
    # QA 1 of the mountain, QM1 (P1000, P1001): «quemar monte mañana» every
    # day from 2 February burns at most once and loses no soil.
    add_test(NAME texto_monte_qm1
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/monte_qm1.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_monte_qm1
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_monte_qm1.cmake)
    add_test(NAME monte_guardar
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/monte.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/monte_guardar
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_guardar.cmake)

    # The theft chased (ADR 0063 §16.2.4, §19; stage 4b, second delivery): the
    # neighbours on in the normal text, the plan by roles, the stop of a real
    # theft (seed 42, the night of 13 April) with «perseguir» and «encuentro»,
    # and the stance; repeated from its orders (also by galsim --vecinos), and
    # saved at the theft's stop, quit and loaded.
    add_test(NAME texto_robo
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGALSIM=$<TARGET_FILE:galsim_cli>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/robo.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_robo
        "-DTEXTO_OPTS=--sin-trueque;--sin-colocar;--sin-tarjetas"
        "-DGALSIM_OPTS=--vecinos;--sin-trueque;--sin-colocar"
        "-DNEEDLES=EL PLAN SI VIENEN;(por defecto);Reburrus [7] será quien cure;(Se corta el tiempo tras 24 días: esta noche se han llevado ganado.);ROBO DE ESTA NOCHE · La casa de Vecius;Esta noche, sin que nadie lo oiga, se llevan la vaca de la casa de Vecius;el castro se pondrá atento: desde mañana;salió tras ellos con;soltaron la vaca y echaron a correr monte arriba;Fueron tras ellos y hubo golpes, pero se les escaparon. La vaca volvió a casa.;Las casas empiezan a quejarse: llevan treinta días;Siguen las quejas por velar sin motivo;velar sin motivo: −;Lo que arriesga cada opción:;Reburrus [7] se queda para curar a los que vuelvan.;El castro vuelve a dormir tranquilo"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_repeticion.cmake)
    add_test(NAME texto_robo_guardar
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/robo.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_robo_guardar
        -DTEXTO_OPTS=
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_guardar.cmake)

    # RB1 (ADR 0063 §20.8, Q1 of the QA 1 of the 4b in the text): the day of
    # the chase lived with «llevar» tells the same chase as the parte, and the
    # hash is that of robo.txt.
    add_test(NAME texto_robo_llevar
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/robo_llevar.txt
        -DBASE=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/robo.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_robo_llevar
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_robo_llevar.cmake)

    # E4a of the economy (ADR 0092): a gift of barley to «los de abajo» at the
    # autumn assembly, its probe with «Lo que pone cada casa» and the departure;
    # repeated from its orders and saved, quit and loaded halfway.
    add_test(NAME texto_regalo
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGALSIM=$<TARGET_FILE:galsim_cli>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/regalo.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_regalo
        -DTEXTO_OPTS=
        -DGALSIM_OPTS=--vecinos
        "-DNEEDLES=Lo que pone cada casa (cuánto pone de lo que le sobra · cuánto es):;Para el regalo a los de abajo (Meira) han puesto:;Los nuestros vuelven de Meira."
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_repeticion.cmake)
    add_test(NAME texto_regalo_guardar
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/regalo.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_regalo_guardar
        -DTEXTO_OPTS=
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_guardar.cmake)

    # The people from outside (ADR 0091): a real arrival (seed 19, 1 June:
    # Aetura of Xinzo with her two children), «llegadas», «acoger 1 si» and the
    # summer assembly that gives her a place; repeated from its orders (also by
    # galsim --agenda --vecinos) and cut with save, quit and load.
    add_test(NAME texto_llegada
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGALSIM=$<TARGET_FILE:galsim_cli>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/llegada.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_llegada
        "-DTEXTO_OPTS=--seed;19"
        "-DGALSIM_OPTS=--vecinos"
        -DSEED=19
        # F3 (QA mesa-fuera): another Aetura and another Clutamus live in the castro, so the arrival's
        # lines carry the numbers.
        "-DNEEDLES=Ha llegado Aetura [152], de la otra ladera (Xinzo), con sus dos hijos.;«Darle sitio a Aetura [152] y los suyos»;Esperan la asamblea:;La asamblea le da sitio a Aetura [152]. Se queda en la casa de Clutamus [70].;(de fuera), mujer de 9;Vino de la otra ladera (Xinzo) en primavera del año 1."
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_repeticion.cmake)
    add_test(NAME texto_llegada_guardar
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/llegada.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_llegada_guardar
        "-DTEXTO_OPTS=--seed;19"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_guardar.cmake)

    # The larder in sight (ADR 0076, E-M12): the year of un_ano.txt looking at
    # the larder every season ends with the same hash as without looking; and
    # repeated from its orders as texto_repeticion does.
    add_test(NAME texto_despensa
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/despensa.txt
        -DBASE=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/un_ano.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_despensa
        "-DNEEDLES=DESPENSA DE CASTROLANDÍN;CASA DE REBURRUS;LO COMÚN DE CASTROLANDÍN;Despensa: ;lo justo: ;llega la comida hasta la siega;COMIDA · CASTROLANDÍN;COMIDA DEL CASTRO · el último mes y el que viene;el mes que viene (sin contar robos;EL CASTRO EN CONJUNTO · comida;Quién tira del total;COMIDA DE LA CASA DE REBURRUS"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_despensa.cmake)

    # The debts of El común (E2d, ADR 0079): the year of un_ano.txt with a loan
    # between kin asked for (900), forgiving it asked twice (902: a «no» and a
    # «yes»), the sure «no» between houses that are not kin, the reserve voted
    # in summer and opened in autumn (901) and given back; repeated from its
    # orders (also by galsim --ordenes) and saved, quit and loaded with the
    # debt to the reserve alive.
    add_test(NAME texto_deudas
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGALSIM=$<TARGET_FILE:galsim_cli>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/deudas.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_deudas
        "-DNEEDLES=no son parientes: entre ellas no se presta;la casa de Burnus presta unos 60 kg de grano a la casa de Camalus;La casa de Camalus debe a la de Burnus;Debe a la casa de Burnus;no quiere perdonar lo que le debe la de Camalus;le perdona a la de Camalus lo que le debe, porque se lo pediste;se abre lo apartado de las casas para la casa de Veroblius;La casa de Veroblius debe a lo apartado;Debe a lo apartado;la casa de Veroblius devuelve a lo apartado lo que se le dio;Ninguna casa del castro debe nada a otra"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_repeticion.cmake)
    add_test(NAME texto_deudas_guardar
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/deudas.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_deudas_guardar
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_guardar.cmake)
    # The barter inside the castro in sight (E3b, ADR 0083): a year without
    # orders with what is usually given, the trades in the report and the
    # card; repeated from its orders and cut with save, quit and load (the winter card is
    # Veroblius's since the data of P1632-P1637; before, Deocena's).
    add_test(NAME texto_trueque
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGALSIM=$<TARGET_FILE:galsim_cli>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/trueque.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_trueque
        "-DNEEDLES=LO QUE SE SUELE DAR EN CASTROLANDÍN;la casa de Boutius da una oveja a la de Veroblius a cambio de unos 20 kg de grano;Este año ha dado una cabra por grano (en invierno) y una oveja por grano (en invierno);Este año ha dado una oveja por grano (en verano);LO QUE SE MUEVE (los últimos 28 días);una oveja         unos;la casa de Deocena da una oveja a la de Burnus a cambio de unos 30 kg de cebada;a la casa de Camalus le pareció poco lo que le daba la de Medamus, y se ofendió contigo;Esta semana ya les propusiste un trato a esas dos casas"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_repeticion.cmake)
    add_test(NAME texto_trueque_guardar
      COMMAND ${CMAKE_COMMAND}
        -DTEXTO=$<TARGET_FILE:galsim_texto>
        -DGUION=${CMAKE_CURRENT_SOURCE_DIR}/tests/guiones/trueque.txt
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/texto_trueque_guardar
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/texto_guardar.cmake)

    # Performance tests (ADR 0029, ADR 0041), timed against a budget. Only in
    # optimized builds: debug builds cross-check the fast paths against full
    # scans and would measure that instead. Run alone with: ctest -L lento.
    #  - 15 000 founders of the background demography for 100 years;
    #  - 6 000 founders with the agenda, the food and the skills for a year
    #    (guards against costs growing with the square of a castro again);
    #  - a year of the text game (founding of 28) played with its commands.
    set(_galsim_bench_configs Release RelWithDebInfo)
    function(galsim_bench_test name)
      if(CMAKE_CONFIGURATION_TYPES)
        add_test(NAME ${name} COMMAND galsim_bench ${ARGN} CONFIGURATIONS ${_galsim_bench_configs})
      elseif(CMAKE_BUILD_TYPE IN_LIST _galsim_bench_configs)
        add_test(NAME ${name} COMMAND galsim_bench ${ARGN})
      else()
        return()
      endif()
      set_tests_properties(${name} PROPERTIES LABELS lento TIMEOUT 300)
    endfunction()
    galsim_bench_test(rendimiento_castro_15000 --tope-s 8)
    galsim_bench_test(rendimiento_sistemas_6000 --castro 6000 --sistemas --years 1 --tope-s 25)
    galsim_bench_test(rendimiento_texto --fundacion --texto --tope-s 1)
  endif()
endif()
