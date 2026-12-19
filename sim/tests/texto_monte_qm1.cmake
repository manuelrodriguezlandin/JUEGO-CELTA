# ctest texto_monte_qm1 (QA 1 of the mountain, QM1; P1000, P1001): the order
# «quemar monte mañana» every day for a week burns the castro's mountain at
# most once and loses no soil; a black patch is refused when written.
#   cmake -DTEXTO=... -DGUION=... -DWORK=... -P texto_monte_qm1.cmake

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
execute_process(COMMAND "${TEXTO}" --guion "${GUION}" --grabar "${WORK}/ordenes.json"
  OUTPUT_VARIABLE played ERROR_VARIABLE played_err RESULT_VARIABLE result)
file(WRITE "${WORK}/partida.txt" "${played}")
if(NOT result EQUAL 0)
  message(FATAL_ERROR "galsim_texto --guion failed (${result}): ${played_err}")
endif()
string(REGEX MATCHALL "Se quemó el monte del castro" burnt "${played}")
list(LENGTH burnt burns)
string(REGEX MATCHALL "la tierra se ha quedado pobre" soil "${played}")
list(LENGTH soil losses)
message(STATUS "burns of the castro's mountain: ${burns}; soil losses: ${losses}")
if(burns GREATER 1)
  message(FATAL_ERROR "the castro's mountain burnt ${burns} times (see ${WORK}/partida.txt)")
endif()
if(losses GREATER 0)
  message(FATAL_ERROR "the castro's mountain lost soil (see ${WORK}/partida.txt)")
endif()
foreach(needle IN ITEMS "aún está negro y no queda qué quemar" "Huella final: ")
  string(FIND "${played}" "${needle}" at)
  if(at EQUAL -1)
    message(FATAL_ERROR "\"${needle}\" missing from the game output (see ${WORK}/partida.txt)")
  endif()
endforeach()
