# ctest texto_repeticion (ADR 0027, 0028): a year of the text prototype played by
# script must be repeated exactly from the orders it recorded, by
# galsim_texto --repetir and by galsim --ordenes (same state hash).
#   cmake -DTEXTO=... -DGALSIM=... -DGUION=... -DWORK=... -P texto_repeticion.cmake

# TEXTO_OPTS (optional): options of every galsim_texto run; by default
# --sin-vecinos, so the scripts of before stage 4b keep their hashes (ADR 0063
# §16.2.4). GALSIM_OPTS (optional): extra options of galsim --ordenes.
if(NOT DEFINED TEXTO_OPTS)
  set(TEXTO_OPTS --sin-vecinos)
endif()
if(NOT DEFINED GALSIM_OPTS)
  set(GALSIM_OPTS "")
endif()
if(NOT DEFINED SEED)
  set(SEED 42)  # the seed of galsim --ordenes: the script's own if TEXTO_OPTS gives another (--seed N)
endif()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(orders "${WORK}/ordenes.json")

execute_process(COMMAND "${TEXTO}" ${TEXTO_OPTS} --guion "${GUION}" --grabar "${orders}"
  OUTPUT_VARIABLE played ERROR_VARIABLE played_err RESULT_VARIABLE result ENCODING NONE)
file(WRITE "${WORK}/partida.txt" "${played}")
if(NOT result EQUAL 0)
  message(FATAL_ERROR "galsim_texto --guion failed (${result}): ${played_err}")
endif()
string(REGEX MATCH "Huella final: ([0-9a-f]+)" _ "${played}")
set(hash_played "${CMAKE_MATCH_1}")
string(REGEX MATCH "Días jugados: ([0-9]+)" _ "${played}")
set(days "${CMAKE_MATCH_1}")
if(hash_played STREQUAL "" OR days STREQUAL "")
  message(FATAL_ERROR "no final hash or day count in the game output (see ${WORK}/partida.txt)")
endif()
if(days LESS 365)
  message(FATAL_ERROR "the script plays ${days} days, not a whole year")
endif()
# NEEDLES (optional, ";"-separated): what the game output must contain.
if(NOT DEFINED NEEDLES)
  set(NEEDLES "aplicada;ASAMBLEA DE PRIMAVERA;ASAMBLEA DE INVIERNO")
endif()
foreach(needle IN LISTS NEEDLES)
  string(FIND "${played}" "${needle}" at)
  if(at EQUAL -1)
    message(FATAL_ERROR "\"${needle}\" missing from the game output (see ${WORK}/partida.txt)")
  endif()
endforeach()
# P1819: no proposal is voted that does nothing.
string(FIND "${played}" "todavía no la aplica" unapplied)
if(NOT unapplied EQUAL -1)
  message(FATAL_ERROR "a norm voted that this version does not carry out (see ${WORK}/partida.txt)")
endif()
if(NOT EXISTS "${orders}")
  message(FATAL_ERROR "the game did not record its orders in ${orders}")
endif()

execute_process(COMMAND "${TEXTO}" ${TEXTO_OPTS} --repetir "${orders}" --dias "${days}"
  OUTPUT_VARIABLE replayed ERROR_VARIABLE replayed_err RESULT_VARIABLE result ENCODING NONE)
file(WRITE "${WORK}/repeticion.txt" "${replayed}")
if(NOT result EQUAL 0)
  message(FATAL_ERROR "galsim_texto --repetir failed (${result}): ${replayed_err}")
endif()
string(REGEX MATCH "Huella final: ([0-9a-f]+)" _ "${replayed}")
set(hash_replayed "${CMAKE_MATCH_1}")

execute_process(COMMAND "${GALSIM}" ${GALSIM_OPTS} --seed ${SEED} --start-bce 300 --alto 70 --grupo 28 --agenda
                        --days "${days}" --ordenes "${orders}"
  OUTPUT_VARIABLE batch ERROR_VARIABLE batch_err RESULT_VARIABLE result ENCODING NONE)
file(WRITE "${WORK}/galsim.txt" "${batch}")
if(NOT result EQUAL 0)
  message(FATAL_ERROR "galsim --ordenes failed (${result}): ${batch_err}")
endif()
string(REGEX MATCH "Huella estado: +([0-9a-f]+)" _ "${batch}")
set(hash_batch "${CMAKE_MATCH_1}")

message(STATUS "played ${days} days: ${hash_played}; galsim_texto --repetir: ${hash_replayed}; galsim --ordenes: ${hash_batch}")
if(NOT hash_played STREQUAL hash_replayed OR NOT hash_played STREQUAL hash_batch)
  message(FATAL_ERROR "the repeated game differs (outputs in ${WORK})")
endif()
