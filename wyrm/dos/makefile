# MAKEFILE - WYRMSPEAK for DOS (Open Watcom, DOS/4GW) - the ONE make
# SilverClaw Gaming - fork of eSpeak NG (GPLv3)
# Builds bro's engine + BYTE's Sound Blaster card side (WYRMSND) + all tests.
#
# Build:   cd WYRM\DOS   then   WMAKE
# Output:  WYRMSPK.LIB  (the speech engine + the WYRMSPEAK API, WYRMSPK.H)
#          WSPKTEST.EXE (step 1 test: speaks text into a .WAV file)
#          WSPKT2.EXE   (step 2 test: the stop-talking-now hook, 5 checks)
#          WYRMSND.OBJ  (BYTE: Sound Blaster + DMA + instant hush + the sink)
#          WSNDTEST.EXE (BYTE: plays HELLO.WAV on the SB, key = instant hush)
#          SEAMTEST.EXE (engine -> WYRMSND -> SB: real speed, hush, barge-in)
# Clean:   WMAKE CLEAN

ENG = ../../src/libespeak-ng
UCD = ../../src/ucd-tools/src

CC = wcc386
CFLAGS = -q -za99 -bt=dos -mf -3r -ox -zp4 -w1 &
	-dLIBESPEAK_NG_EXPORT=1 &
	-i=. -i=../../src/include -i=$(UCD)/include -i=$(ENG)

# engine (eSpeak NG core, no MBROLA / threads / pcaudio / speechPlayer)
ENGOBJ = common.obj mnemonics.obj error.obj ieee80.obj compiledata.obj &
	compiledict.obj dictionary.obj encoding.obj intonation.obj langopts.obj &
	numbers.obj phoneme.obj phonemelist.obj readclause.obj setlengths.obj &
	soundicon.obj spect.obj ssml.obj synthdata.obj synthesize.obj &
	tr_languages.obj translate.obj translateword.obj voices.obj wavegen.obj &
	speech.obj espeak_api.obj klatt.obj

# Unicode tables
UCDOBJ = case.obj categories.obj ctype.obj proplist.obj scripts.obj tostring.obj

# WYRM DOS glue
WYRMOBJ = dosshim.obj wyrmspk.obj

ALLOBJ = $(ENGOBJ) $(UCDOBJ) $(WYRMOBJ)

.c: $(ENG);$(UCD);.

.c.obj: .AUTODEPEND
	$(CC) $(CFLAGS) -fo=$@ $<

all: wyrmspk.lib wyrmsnd.obj wspktest.exe wspkt2.exe wsndtest.exe seamtest.exe .SYMBOLIC

wyrmspk.lib: $(ALLOBJ)
	wlib -q -n $@ $(ALLOBJ)

wspktest.exe: wspktest.obj wyrmspk.lib
	wlink option quiet system dos4g name $@ file wspktest.obj library wyrmspk.lib option stack=64k

wspkt2.exe: wspkt2.obj wyrmspk.lib
	wlink option quiet system dos4g name $@ file wspkt2.obj library wyrmspk.lib option stack=64k

# BYTE's card side - kept OUT of WYRMSPK.LIB so the lib stays engine-only
wyrmsnd.obj: wyrmsnd.c wyrmsnd.h
	$(CC) -q -za99 -bt=dos -mf -3r -ox -w2 -i=. -fo=$@ wyrmsnd.c

wsndtest.exe: wsndtest.obj wyrmsnd.obj
	wlink option quiet system dos4g name $@ file wsndtest.obj,wyrmsnd.obj

seamtest.exe: seamtest.obj wyrmsnd.obj wyrmspk.lib
	wlink option quiet system dos4g name $@ file seamtest.obj,wyrmsnd.obj library wyrmspk.lib option stack=64k

clean: .SYMBOLIC
!ifdef __UNIX__
	rm -f *.obj *.lib *.exe *.err
!else
	@if exist *.obj del *.obj
	@if exist *.lib del *.lib
	@if exist *.exe del *.exe
	@if exist *.err del *.err
!endif
