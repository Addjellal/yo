# echecAttendu.cmake — lance une commande qui doit echouer, pour la bonne
# raison : un code de sortie non nul, ET un message attendu dans sa sortie.
#
# WILL_FAIL seul rendrait vert n'importe quel echec (un plantage, une
# option mal ecrite) ; PASS_REGULAR_EXPRESSION, lui, fait ignorer le code
# de sortie. Ce script verifie les deux.
#
#   cmake -DPROGRAMME=... -DARGUMENTS="a;b;c" -DATTENDU=regex -P echecAttendu.cmake
execute_process(COMMAND ${PROGRAMME} ${ARGUMENTS}
                RESULT_VARIABLE code
                OUTPUT_VARIABLE sortie
                ERROR_VARIABLE erreurs)
if(code EQUAL 0)
  message(FATAL_ERROR "la commande devait echouer, elle a rendu 0 :\n${sortie}${erreurs}")
endif()
if(NOT "${sortie}${erreurs}" MATCHES "${ATTENDU}")
  message(FATAL_ERROR "code ${code}, mais sans « ${ATTENDU} » dans la sortie :\n"
                      "${sortie}${erreurs}")
endif()
message(STATUS "echec attendu (code ${code}) : ${ATTENDU}")
