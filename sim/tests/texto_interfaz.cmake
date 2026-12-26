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
  OUTPUT_VARIABLE played ERROR_VARIABLE played_err RESULT_VARIABLE result ENCODING NONE)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "galsim_texto --guion failed (${result}): ${played_err}")
endif()
# galsim_texto says it is preparing the founding before the game exists.
string(REGEX REPLACE "^Preparando la fundación[^\n]*\n" "" played "${played}")
file(WRITE "${WORK}/galsim_texto.txt" "${played}")

execute_process(COMMAND "${INTERFAZ}" --guion "${GUION}" --salida "${WORK}/interfaz.txt" ${OPTS}
  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE result ENCODING NONE)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "c_game_sequence --guion failed (${result}): ${out}${err}")
endif()
message(STATUS "${out}")

# --ignore-eol: on Windows the text of galsim_texto comes with CRLF (its stdout is in text mode)
# and the interface writes LF; byte for byte apart from that.
execute_process(COMMAND "${CMAKE_COMMAND}" -E compare_files --ignore-eol "${WORK}/galsim_texto.txt" "${WORK}/interfaz.txt"
  RESULT_VARIABLE differ)
if(NOT differ EQUAL 0)
  # Where they part, so that a CI log says it (Windows: the files stay on the runner): the
  # longest common prefix of the bytes (HEX: file(READ) as text drops the CR), by halves; then
  # 64 bytes of each from there, in hex and as text.
  file(READ "${WORK}/galsim_texto.txt" a_hex HEX)
  file(READ "${WORK}/interfaz.txt" b_hex HEX)
  string(LENGTH "${a_hex}" a_n)
  string(LENGTH "${b_hex}" b_n)
  math(EXPR a_n "${a_n} / 2")
  math(EXPR b_n "${b_n} / 2")
  set(lo 0)
  set(hi ${a_n})
  if(b_n LESS hi)
    set(hi ${b_n})
  endif()
  while(lo LESS hi)
    math(EXPR mid "(${lo} + ${hi} + 1) / 2")
    math(EXPR chars "${mid} * 2")
    string(SUBSTRING "${a_hex}" 0 ${chars} a_pre)
    string(SUBSTRING "${b_hex}" 0 ${chars} b_pre)
    if(a_pre STREQUAL b_pre)
      set(lo ${mid})
    else()
      math(EXPR hi "${mid} - 1")
    endif()
  endwhile()
  math(EXPR from "${lo} - 32")
  if(from LESS 0)
    set(from 0)
  endif()
  math(EXPR hex_from "${from} * 2")
  string(SUBSTRING "${a_hex}" ${hex_from} 192 a_at)
  string(SUBSTRING "${b_hex}" ${hex_from} 192 b_at)
  file(READ "${WORK}/galsim_texto.txt" a_text OFFSET ${from} LIMIT 96)
  file(READ "${WORK}/interfaz.txt" b_text OFFSET ${from} LIMIT 96)
  set(first "they part at byte ${lo} (galsim_texto ${a_n} bytes, the interface ${b_n}); from byte ${from}:\n  galsim_texto: ${a_at}\n  interfaz:     ${b_at}\n  galsim_texto: ${a_text}\n  interfaz:     ${b_text}")
  message(FATAL_ERROR "the interface does not write what galsim_texto writes: compare ${WORK}/galsim_texto.txt and ${WORK}/interfaz.txt\n${first}")
endif()
string(FIND "${played}" "Huella final:" at)
if(at EQUAL -1)
  message(FATAL_ERROR "no final hash in the game output (see ${WORK}/galsim_texto.txt)")
endif()
