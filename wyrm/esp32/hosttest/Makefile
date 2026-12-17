# Host test for the WYRMSPEAK ESP32 port - runs on Linux against a native eSpeak NG build of this repo.
# make LIBDIR=<cmake build dir>   (needs src/libespeak-ng/libespeak-ng.a and src/ucd-tools/libucd.a)
R = ../../..
LIBDIR ?= $(R)/build
CFLAGS = -O2 -I$(R)/src/include -I.. -I../../dos
all: hosttest pipetest
pipetest: pipetest.c ../wyrmlink.c ../wlpipe.c
	$(CC) -O2 -I.. -o $@ $^
hosttest: hosttest.c ../wyrmlink.c ../wyrmwords.c ../wspksvc.c ../../dos/wyrmspk.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBDIR)/src/libespeak-ng/libespeak-ng.a $(LIBDIR)/src/ucd-tools/libucd.a -lm -lpthread
run: hosttest pipetest
	./pipetest && ./hosttest ../data
clean:
	rm -f hosttest pipetest *.wav
