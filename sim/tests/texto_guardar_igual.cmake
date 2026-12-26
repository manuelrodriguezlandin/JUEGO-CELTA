# ctest texto_guardar_du12 (DU12a, ADR 0033): a game saved and loaded at a day
# shows that day as without cutting, byte for byte. The script is played
# straight with «guardar seguida» at its line «# Guardar aquí»; then
# galsim_texto --cargar seguida (without «.partida», point 4 of DU12a) plays
# the rest. The loaded game writes the last report again (the header with the
# concord, the news) and then every command of the rest (novedades, obras,
# zonas…) and the days after must say what the straight game said after
# «guardar», up to its final hash.
#   cmake -DTEXTO=... -DGUION=... -DWORK=... [-DTEXTO_OPTS=...] -P texto_guardar_igual.cmake

# TEXTO_OPTS (optional): options of every galsim_texto run; by default none (the
# game as galsim_texto plays it, with the neighbours).
if(NOT DEFINED TEXTO_OPTS)
  set(TEXTO_OPTS "")
endif()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(marker "# Guardar aquí")

function(play out_var)
  execute_process(COMMAND "${TEXTO}" ${TEXTO_OPTS} ${ARGN}
    WORKING_DIRECTORY "${WORK}"
    OUTPUT_VARIABLE played ERROR_VARIABLE played_err RESULT_VARIABLE result)
  if(NOT result EQUAL 0)
    message(FATAL_ERROR "galsim_texto ${ARGN} failed (${result}): ${played_err}")
  endif()
  set(${out_var} "${played}" PARENT_SCOPE)
endfunction()

# The script: the part before the marker and the rest.
file(STRINGS "${GUION}" lines ENCODING UTF-8)
set(first "")
set(second "")
set(found FALSE)
foreach(line IN LISTS lines)
  if(line MATCHES "^${marker}")
    set(found TRUE)
  elseif(found)
    string(APPEND second "${line}\n")
  else()
    string(APPEND first "${line}\n")
  endif()
endforeach()
if(NOT found)
  message(FATAL_ERROR "no line \"${marker}\" in ${GUION}")
endif()
file(WRITE "${WORK}/seguida.txt" "${first}guardar seguida\n${second}")
file(WRITE "${WORK}/resto.txt" "${second}")

# 1. Straight, saving at the marker.
play(straight --guion "${WORK}/seguida.txt")
file(WRITE "${WORK}/seguida.out" "${straight}")
set(save_echo "\n> guardar seguida\n")
string(FIND "${straight}" "${save_echo}" at_save)
if(at_save EQUAL -1 OR NOT EXISTS "${WORK}/seguida.partida")
  message(FATAL_ERROR "the straight game did not save seguida.partida (see ${WORK}/seguida.out)")
endif()
string(SUBSTRING "${straight}" 0 ${at_save} before_save)
# The last report: what the last command before «guardar» wrote (after its echo line).
string(FIND "${before_save}" "\n> " at_last REVERSE)
math(EXPR at_last "${at_last} + 1")
string(SUBSTRING "${before_save}" ${at_last} -1 last_command)
string(FIND "${last_command}" "\n" at_eol)
math(EXPR at_eol "${at_eol} + 1")
string(SUBSTRING "${last_command}" ${at_eol} -1 straight_report)
# After «guardar»: its own line («Partida guardada en …») and then the rest.
math(EXPR at_after "${at_save} + 1")
string(SUBSTRING "${straight}" ${at_after} -1 after_save)
string(FIND "${after_save}" "\n> " at_next)
if(at_next EQUAL -1)
  message(FATAL_ERROR "nothing after «guardar seguida» (see ${WORK}/seguida.out)")
endif()
string(SUBSTRING "${after_save}" ${at_next} -1 straight_rest)  # from the blank line before the next echo
string(FIND "${straight_report}" "Novedades:" has_news)
if(has_news EQUAL -1)
  message(FATAL_ERROR "the report before «guardar» has no news: the test would prove nothing (see ${WORK}/seguida.out)")
endif()

# 2. Loaded by its name without «.partida», then the rest of the script.
play(loaded --cargar seguida --guion "${WORK}/resto.txt")
file(WRITE "${WORK}/cargada.out" "${loaded}")
set(opening "Escribe «ayuda» para ver qué puedes hacer.\n")
string(FIND "${loaded}" "Partida cargada de seguida.partida" at_loaded)
string(FIND "${loaded}" "${opening}" at_opening)
if(at_loaded EQUAL -1 OR at_opening EQUAL -1)
  message(FATAL_ERROR "the loaded game did not say it loaded seguida.partida (see ${WORK}/cargada.out)")
endif()
string(LENGTH "${opening}" opening_length)
math(EXPR at_opening "${at_opening} + ${opening_length}")
string(SUBSTRING "${loaded}" ${at_opening} -1 loaded_text)

set(expected "${straight_report}${straight_rest}")
file(WRITE "${WORK}/esperado.out" "${expected}")
file(WRITE "${WORK}/obtenido.out" "${loaded_text}")
if(NOT loaded_text STREQUAL expected)
  message(FATAL_ERROR "the loaded game says other things than the straight one after «guardar» "
                      "(diff ${WORK}/esperado.out ${WORK}/obtenido.out)")
endif()
string(REGEX MATCH "Huella final: ([0-9a-f]+)" _ "${loaded_text}")
message(STATUS "straight and loaded at the marker: the same report and rest, hash ${CMAKE_MATCH_1}")
