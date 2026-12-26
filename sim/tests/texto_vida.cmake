# ctest texto_vida (ADR 0053): «Una vida» played by script (una_vida.txt) must
# be repeated exactly from the orders it recorded, by galsim_texto --repetir
# and by galsim --ordenes (same state hash), and give the same hash and orders
# when cut at «# Mitad» with guardar, quit and --cargar.
#   cmake -DTEXTO=... -DGALSIM=... -DGUION=... -DWORK=... -P texto_vida.cmake

# TEXTO_OPTS (optional): options of every galsim_texto run; by default
# --sin-vecinos, so the scripts of before stage 4b keep their hashes (ADR 0063
# §16.2.4). GALSIM_OPTS (optional): extra options of galsim --ordenes.
if(NOT DEFINED TEXTO_OPTS)
  set(TEXTO_OPTS --sin-vecinos)
endif()
if(NOT DEFINED GALSIM_OPTS)
  set(GALSIM_OPTS "")
endif()
# SEED (optional): the seed of every run; by default 42 (robo_vida.txt plays 9).
if(NOT DEFINED SEED)
  set(SEED 42)
endif()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(marker "# Mitad")

function(play out_var)
  execute_process(COMMAND "${TEXTO}" ${TEXTO_OPTS} --seed ${SEED} ${ARGN}
    WORKING_DIRECTORY "${WORK}"
    OUTPUT_VARIABLE played ERROR_VARIABLE played_err RESULT_VARIABLE result ENCODING NONE)
  if(NOT result EQUAL 0)
    message(FATAL_ERROR "galsim_texto ${ARGN} failed (${result}): ${played_err}")
  endif()
  set(${out_var} "${played}" PARENT_SCOPE)
endfunction()

function(final_hash text hash_var days_var)
  string(REGEX MATCH "Huella final: ([0-9a-f]+)" _ "${text}")
  set(${hash_var} "${CMAKE_MATCH_1}" PARENT_SCOPE)
  string(REGEX MATCH "Días jugados: ([0-9]+)" _ "${text}")
  set(${days_var} "${CMAKE_MATCH_1}" PARENT_SCOPE)
endfunction()

# 1. Straight.
play(straight --modo vida --guion "${GUION}" --grabar "${WORK}/ordenes.json")
file(WRITE "${WORK}/seguida.txt" "${straight}")
final_hash("${straight}" hash_straight days)
if(hash_straight STREQUAL "" OR days LESS 30)
  message(FATAL_ERROR "the straight game gave no hash or less than 30 days (see ${WORK}/seguida.txt)")
endif()
# NEEDLES (optional): what the game output must say, instead of those of una_vida.txt.
if(NOT DEFINED NEEDLES)
  set(NEEDLES "¿QUIÉN ERES?;Se corta el tiempo;viene a hablarte;(responder;Desde mañana, cada tarde;no hay organizador")
endif()
foreach(needle IN LISTS NEEDLES)
  string(FIND "${straight}" "${needle}" at)
  if(at EQUAL -1)
    message(FATAL_ERROR "\"${needle}\" missing from the game output (see ${WORK}/seguida.txt)")
  endif()
endforeach()

# ABSENT (optional): what the game output must never say (QA 4: the line of the bug it fixes).
foreach(needle IN LISTS ABSENT)
  string(FIND "${straight}" "${needle}" at)
  if(NOT at EQUAL -1)
    message(FATAL_ERROR "\"${needle}\" must not be in the game output (see ${WORK}/seguida.txt)")
  endif()
endforeach()

# 2. Repeated from its orders, by the text and by galsim.
play(replayed --modo vida --repetir "${WORK}/ordenes.json" --dias "${days}")
file(WRITE "${WORK}/repeticion.txt" "${replayed}")
final_hash("${replayed}" hash_replayed _)
execute_process(COMMAND "${GALSIM}" ${GALSIM_OPTS} --seed ${SEED} --start-bce 300 --alto 70 --grupo 28 --agenda --modo vida
                        --days "${days}" --ordenes "${WORK}/ordenes.json"
  OUTPUT_VARIABLE batch ERROR_VARIABLE batch_err RESULT_VARIABLE result ENCODING NONE)
file(WRITE "${WORK}/galsim.txt" "${batch}")
if(NOT result EQUAL 0)
  message(FATAL_ERROR "galsim --ordenes failed (${result}): ${batch_err}")
endif()
string(REGEX MATCH "Huella estado: +([0-9a-f]+)" _ "${batch}")
set(hash_batch "${CMAKE_MATCH_1}")

# 3. Cut at the marker, saved, quit and loaded.
file(STRINGS "${GUION}" lines ENCODING UTF-8)
set(first "")
set(second "")
set(found FALSE)
foreach(line IN LISTS lines)
  if(line MATCHES "^${marker}")
    set(found TRUE)
  endif()
  if(found)
    string(APPEND second "${line}\n")
  else()
    string(APPEND first "${line}\n")
  endif()
endforeach()
if(NOT found)
  message(FATAL_ERROR "no line \"${marker}\" in ${GUION}")
endif()
string(APPEND first "guardar mitad\nfin\n")
file(WRITE "${WORK}/primera.txt" "${first}")
file(WRITE "${WORK}/segunda.txt" "${second}")
play(half --modo vida --guion "${WORK}/primera.txt" --grabar "${WORK}/ordenes-mitad.json")
file(WRITE "${WORK}/mitad.txt" "${half}")
play(resumed --cargar mitad.partida --guion "${WORK}/segunda.txt" --grabar "${WORK}/ordenes-cargada.json")
file(WRITE "${WORK}/cargada.txt" "${resumed}")
final_hash("${resumed}" hash_resumed days_resumed)

message(STATUS "Una vida, ${days} days: ${hash_straight}; --repetir: ${hash_replayed}; galsim: ${hash_batch}; saved and loaded: ${hash_resumed} (${days_resumed} days)")
if(NOT hash_straight STREQUAL hash_replayed OR NOT hash_straight STREQUAL hash_batch)
  message(FATAL_ERROR "the repeated game differs (outputs in ${WORK})")
endif()
if(NOT hash_straight STREQUAL hash_resumed OR NOT days STREQUAL days_resumed)
  message(FATAL_ERROR "the saved and loaded game differs from the straight one (outputs in ${WORK})")
endif()
file(READ "${WORK}/ordenes.json" orders_straight)
file(READ "${WORK}/ordenes-cargada.json" orders_resumed)
if(NOT orders_straight STREQUAL orders_resumed)
  message(FATAL_ERROR "the loaded game recorded other orders (ordenes.json vs ordenes-cargada.json in ${WORK})")
endif()
