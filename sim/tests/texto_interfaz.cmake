# ctest texto_interfaz (ADR 0045 block 3, P1034): a script played by galsim_texto
# and through the C interface (galsim/c_game.h, c_game_sequence --guion) must
# print exactly the same text, byte for byte; c_game_sequence also checks that
# every line of every report it gives part by part is in that text.
#   cmake -DTEXTO=... -DINTERFAZ=... -DGUION=... -DWORK=... [-DOPTS=...] -P texto_interfaz.cmake
# OPTS (optional, a list): options of both, as galsim_texto takes them (--seed N,
# --modo vida, --sin-vecinos; block 5 plays the scripts of Una vida).

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

# --grabar "": no order record, as the interface (which writes no file).
execute_process(COMMAND "${TEXTO}" ${OPTS} --guion "${GUION}" --grabar ""
  OUTPUT_VARIABLE played ERROR_VARIABLE played_err RESULT_VARIABLE result)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "galsim_texto --guion failed (${result}): ${played_err}")
endif()
# galsim_texto says it is preparing the founding before the game exists.
string(REGEX REPLACE "^Preparando la fundación[^\n]*\n" "" played "${played}")
file(WRITE "${WORK}/galsim_texto.txt" "${played}")

execute_process(COMMAND "${INTERFAZ}" --guion "${GUION}" --salida "${WORK}/interfaz.txt" ${OPTS}
  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE result)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "c_game_sequence --guion failed (${result}): ${out}${err}")
endif()
message(STATUS "${out}")

execute_process(COMMAND "${CMAKE_COMMAND}" -E compare_files "${WORK}/galsim_texto.txt" "${WORK}/interfaz.txt"
  RESULT_VARIABLE differ)
if(NOT differ EQUAL 0)
  message(FATAL_ERROR "the interface does not write what galsim_texto writes: compare ${WORK}/galsim_texto.txt and ${WORK}/interfaz.txt")
endif()
string(FIND "${played}" "Huella final:" at)
if(at EQUAL -1)
  message(FATAL_ERROR "no final hash in the game output (see ${WORK}/galsim_texto.txt)")
endif()
