# ctest texto_guardar (ADR 0033): the year of un_ano.txt played straight must
# give the same state hash, days and recorded orders as playing it up to the
# middle, saving with «guardar», quitting, and going on with
# galsim_texto --cargar and the rest of the script. Also: a file that is not a
# save and a missing one are refused with a clear message.
#   cmake -DTEXTO=... -DGUION=... -DWORK=... -P texto_guardar.cmake

# TEXTO_OPTS (optional): options of every galsim_texto run; by default
# --sin-vecinos, so the scripts of before stage 4b keep their hashes (ADR 0063
# §16.2.4). GALSIM_OPTS (optional): extra options of galsim --ordenes.
if(NOT DEFINED TEXTO_OPTS)
  set(TEXTO_OPTS --sin-vecinos)
endif()
if(NOT DEFINED GALSIM_OPTS)
  set(GALSIM_OPTS "")
endif()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(marker "# Mitad del año")

function(play out_var)
  execute_process(COMMAND "${TEXTO}" ${TEXTO_OPTS} ${ARGN}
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

# 1. The whole year, straight.
play(straight --guion "${GUION}" --grabar "${WORK}/ordenes-seguida.json")
file(WRITE "${WORK}/seguida.txt" "${straight}")
final_hash("${straight}" hash_straight days_straight)
if(hash_straight STREQUAL "" OR days_straight LESS 365)
  message(FATAL_ERROR "the straight game gave no hash or less than a year (see ${WORK}/seguida.txt)")
endif()

# 2. The script cut at the marker: first half + guardar + fin; then the rest.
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

play(half --guion "${WORK}/primera.txt" --grabar "${WORK}/ordenes-mitad.json")
file(WRITE "${WORK}/mitad.txt" "${half}")
string(FIND "${half}" "Partida guardada en mitad.partida" at)
if(at EQUAL -1 OR NOT EXISTS "${WORK}/mitad.partida")
  message(FATAL_ERROR "the game did not say it saved mitad.partida (see ${WORK}/mitad.txt)")
endif()

play(resumed --cargar mitad.partida --guion "${WORK}/segunda.txt" --grabar "${WORK}/ordenes-cargada.json")
file(WRITE "${WORK}/cargada.txt" "${resumed}")
string(FIND "${resumed}" "Partida cargada de mitad.partida" at)
if(at EQUAL -1)
  message(FATAL_ERROR "the loaded game did not say where it came from (see ${WORK}/cargada.txt)")
endif()
final_hash("${resumed}" hash_resumed days_resumed)
message(STATUS "straight: ${days_straight} days, ${hash_straight}; saved and loaded: ${days_resumed} days, ${hash_resumed}")
if(NOT hash_straight STREQUAL hash_resumed OR NOT days_straight STREQUAL days_resumed)
  message(FATAL_ERROR "the saved and loaded game differs from the straight one (outputs in ${WORK})")
endif()
file(READ "${WORK}/ordenes-seguida.json" orders_straight)
file(READ "${WORK}/ordenes-cargada.json" orders_resumed)
if(NOT orders_straight STREQUAL orders_resumed)
  message(FATAL_ERROR "the loaded game recorded other orders (ordenes-seguida.json vs ordenes-cargada.json in ${WORK})\n--- straight:\n${orders_straight}\n--- loaded:\n${orders_resumed}")
endif()

# 3. Clear refusals, with a non-zero exit.
# "|" separates path and message: a Windows path has a ":" after its drive letter.
foreach(case "${GUION}|no es una partida guardada" "${WORK}/no-existe.partida|no existe el archivo")
  string(REPLACE "|" ";" parts "${case}")
  list(GET parts 0 path)
  list(GET parts 1 needle)
  execute_process(COMMAND "${TEXTO}" ${TEXTO_OPTS} --cargar "${path}" --guion "${WORK}/segunda.txt"
    WORKING_DIRECTORY "${WORK}" OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE result ENCODING NONE)
  string(FIND "${err}" "${needle}" at)
  if(result EQUAL 0 OR at EQUAL -1)
    message(FATAL_ERROR "--cargar ${path}: expected a failure with \"${needle}\", got ${result}: ${err}")
  endif()
endforeach()
