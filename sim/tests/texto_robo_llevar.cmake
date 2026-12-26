# ctest texto_robo_llevar (RB1, ADR 0063 §20.8; QA 1 de la 4b en el texto, Q1):
# robo.txt played with «llevar 39» the day of the chase instead of «dia»
# (robo_llevar.txt) must end with the same state hash as robo.txt, and the
# night of the person and the parte of El común must tell the same chase:
# the same leader, the same people and the same outcome, word for word.
#   cmake -DTEXTO=... -DGUION=... -DBASE=... -DWORK=... -P texto_robo_llevar.cmake

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
foreach(which GUION BASE)
  execute_process(COMMAND "${TEXTO}" --guion "${${which}}"
    OUTPUT_VARIABLE out_${which} ERROR_VARIABLE err RESULT_VARIABLE result ENCODING NONE)
  file(WRITE "${WORK}/${which}.txt" "${out_${which}}")
  if(NOT result EQUAL 0)
    message(FATAL_ERROR "galsim_texto --guion ${${which}} failed (${result}): ${err}")
  endif()
  string(REGEX MATCH "Huella final: ([0-9a-f]+)" _ "${out_${which}}")
  set(hash_${which} "${CMAKE_MATCH_1}")
  if(hash_${which} STREQUAL "")
    message(FATAL_ERROR "no final hash in ${WORK}/${which}.txt")
  endif()
endforeach()
if(NOT hash_GUION STREQUAL hash_BASE)
  message(FATAL_ERROR "living the day of the chase changed the game: ${hash_GUION} vs ${hash_BASE} (outputs in ${WORK})")
endif()
# The night of the person: a line «  Reburrus [7] salió tras ellos…» (no date).
string(REGEX MATCH "\n  ([^- \n][^\n]*(salió tras ellos|juntó gente y salieron)[^\n]*)" _ "${out_GUION}")
set(night "${CMAKE_MATCH_1}")
if(night STREQUAL "")
  message(FATAL_ERROR "the night of the person does not tell the chase (see ${WORK}/GUION.txt)")
endif()
string(FIND "${out_GUION}" ": ${night}" at)
if(at EQUAL -1)
  message(FATAL_ERROR "the parte does not tell the chase of the night «${night}» (see ${WORK}/GUION.txt)")
endif()
message(STATUS "same chase in the night and the parte: ${night}")
