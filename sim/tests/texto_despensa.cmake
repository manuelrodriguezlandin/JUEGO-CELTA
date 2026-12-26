# ctest texto_despensa (ADR 0076, E-M12): the year of un_ano.txt played with
# «despensa», «despensa <casa>» and «despensa castro» every season must end
# with the same state hash as un_ano.txt: the larder is read-only.
#   cmake -DTEXTO=... -DGUION=... -DBASE=... -DWORK=... [-DNEEDLES=...] -P texto_despensa.cmake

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
foreach(which GUION BASE)
  execute_process(COMMAND "${TEXTO}" ${TEXTO_OPTS} --guion "${${which}}" --grabar "${WORK}/${which}.json"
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
foreach(needle IN LISTS NEEDLES)
  string(FIND "${out_GUION}" "${needle}" at)
  if(at EQUAL -1)
    message(FATAL_ERROR "\"${needle}\" missing from the game output (see ${WORK}/GUION.txt)")
  endif()
endforeach()
message(STATUS "with the larder looked at: ${hash_GUION}; without: ${hash_BASE}")
if(NOT hash_GUION STREQUAL hash_BASE)
  message(FATAL_ERROR "looking at the larder changed the game (outputs in ${WORK})")
endif()
