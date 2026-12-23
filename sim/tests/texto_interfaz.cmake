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
# Windows: galsim_texto writes its stdout in text mode (CRLF); the interface writes the file in binary.
string(REPLACE "\r\n" "\n" played "${played}")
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
  # The first line that differs, so that a CI log says it (Windows: the files stay on the runner).
  file(STRINGS "${WORK}/galsim_texto.txt" a_lines)
  file(STRINGS "${WORK}/interfaz.txt" b_lines)
  list(LENGTH a_lines a_n)
  list(LENGTH b_lines b_n)
  set(first "")
  set(i 0)
  while(i LESS a_n AND i LESS b_n)
    list(GET a_lines ${i} a_line)
    list(GET b_lines ${i} b_line)
    if(NOT a_line STREQUAL b_line)
      set(first "line ${i}:\n  galsim_texto: ${a_line}\n  interfaz:     ${b_line}")
      break()
    endif()
    math(EXPR i "${i} + 1")
  endwhile()
  if(first STREQUAL "")
    set(first "the same ${i} first lines; galsim_texto has ${a_n}, the interface ${b_n} (or only the line ends differ)")
  endif()
  message(FATAL_ERROR "the interface does not write what galsim_texto writes: compare ${WORK}/galsim_texto.txt and ${WORK}/interfaz.txt\n${first}")
endif()
string(FIND "${played}" "Huella final:" at)
if(at EQUAL -1)
  message(FATAL_ERROR "no final hash in the game output (see ${WORK}/galsim_texto.txt)")
endif()
