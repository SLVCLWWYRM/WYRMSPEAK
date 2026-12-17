# WYRMSPEAK engine as an ESP-IDF component (wyrm-esp32 branch).  Same engine files as the DOS build
# (wyrm/dos/makefile) - one engine, two machines.  Paths walk back up to the repo's src/.
set(R ${CMAKE_CURRENT_LIST_DIR}/../../../..)
set(ENG ${R}/src/libespeak-ng)
set(UCD ${R}/src/ucd-tools/src)
idf_component_register(
  SRCS
    ${ENG}/common.c ${ENG}/mnemonics.c ${ENG}/error.c ${ENG}/ieee80.c ${ENG}/compiledata.c
    ${ENG}/compiledict.c ${ENG}/dictionary.c ${ENG}/encoding.c ${ENG}/intonation.c ${ENG}/langopts.c
    ${ENG}/numbers.c ${ENG}/phoneme.c ${ENG}/phonemelist.c ${ENG}/readclause.c ${ENG}/setlengths.c
    ${ENG}/soundicon.c ${ENG}/spect.c ${ENG}/ssml.c ${ENG}/synthdata.c ${ENG}/synthesize.c
    ${ENG}/tr_languages.c ${ENG}/translate.c ${ENG}/translateword.c ${ENG}/voices.c ${ENG}/wavegen.c
    ${ENG}/speech.c ${ENG}/espeak_api.c ${ENG}/klatt.c
    ${UCD}/case.c ${UCD}/categories.c ${UCD}/ctype.c ${UCD}/proplist.c ${UCD}/scripts.c ${UCD}/tostring.c
    ${R}/wyrm/dos/wyrmspk.c
    ${R}/wyrm/esp32/wyrmlink.c ${R}/wyrm/esp32/wlpipe.c ${R}/wyrm/esp32/wyrmwords.c ${R}/wyrm/esp32/wspksvc.c
  INCLUDE_DIRS . ${R}/src/include ${R}/wyrm/esp32 ${R}/wyrm/dos
  PRIV_INCLUDE_DIRS ${ENG} ${UCD}/include)
# eSpeak NG is old portable C: keep its warnings from stopping the ESP-IDF build (IDF makes some errors).
target_compile_options(${COMPONENT_LIB} PRIVATE -w -Wno-error -DLIBESPEAK_NG_EXPORT=1)
