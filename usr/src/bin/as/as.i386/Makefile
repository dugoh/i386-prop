#
# i386 assembler Makefile — fully independent, no Tahoe dependencies
#
DESTDIR=
DFLAGS= -DAS
CFLAGS= -O ${DFLAGS}

OBJS= ascode.o asjxxx.o aspseudo.o bignum.o natof.o floattab.o assizetab.o \
      stubs.o asscan1.o asscan2.o asscan3.o asscan4.o \
      asexpr.o asio.o asmain.o asparse.o assyms.o

all: as

as: astoks.h instrs.as ${OBJS}
	${CC} -o $@ ${OBJS}

# Generated files
astoks.h: astoks.H astokfix.awk
	awk -f astokfix.awk astoks.H > astoks.h

instrs.as: instrs
	(echo "FLAVOR AS"; cat instrs) | awk -f instrs > instrs.as

# MD compilation
ascode.o: ascode.c as.h
	${CC} ${CFLAGS} -c ascode.c

asjxxx.o: asjxxx.c as.h
	${CC} ${CFLAGS} -c asjxxx.c

aspseudo.o: aspseudo.c as.h instrs.as
	${CC} ${CFLAGS} -c aspseudo.c

bignum.o: bignum.c as.h asnumber.h
	${CC} ${CFLAGS} -c bignum.c

natof.o: natof.c as.h
	${CC} ${CFLAGS} -c natof.c

floattab.o: floattab.c as.h
	${CC} ${CFLAGS} -c floattab.c

assizetab.o: assizetab.c as.h
	${CC} ${CFLAGS} -c assizetab.c

stubs.o: stubs.c as.h
	${CC} ${CFLAGS} -c stubs.c

# MI compilation
asscan1.o: asscan1.c as.h asscan.h asscanl.h
	${CC} ${CFLAGS} -c asscan1.c

asscan2.o: asscan2.c as.h asscan.h asscanl.h
	${CC} ${CFLAGS} -c asscan2.c

asscan3.o: asscan3.c as.h asscan.h asscanl.h
	${CC} ${CFLAGS} -c asscan3.c

asscan4.o: asscan4.c as.h asscan.h asscanl.h
	${CC} ${CFLAGS} -c asscan4.c

asexpr.o: asexpr.c as.h asexpr.h
	${CC} ${CFLAGS} -c asexpr.c

asio.o: asio.c as.h
	${CC} ${CFLAGS} -c asio.c

asmain.o: asmain.c as.h assyms.h asscan.h asexpr.h
	${CC} ${CFLAGS} -c asmain.c

asparse.o: asparse.c as.h asscan.h assyms.h asexpr.h
	${CC} ${CFLAGS} -c asparse.c

assyms.o: assyms.c as.h asscan.h assyms.h
	${CC} ${CFLAGS} -c assyms.c

clean:
	rm -f *.o as instrs.as astoks.h

install:
	install -s -o bin -g bin -m 755 as ${DESTDIR}/bin/as

FRC:
