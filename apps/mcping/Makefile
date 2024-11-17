CXXFLAGS  := -g -O -std=c++20
CLASSINC  := -I../../classes/include
BOOSTINC  := -I/opt/local/libexec/boost/1.81/include
INCS      := ${CLASSINC} ${BOOSTINC} -I/opt/local/include
CLASSLIB  := ../../classes/lib/libDwmMcping.a
EXTLIBS   := -L/opt/local/lib -lncursesw -lsodium
OBJS      := mcping.o \
             DwmMcpingColorPairs.o \
	     DwmMcpingHostsWindow.o

mcping: ${OBJS}
	${CXX} -o $@ $^ ${CLASSLIB} ${EXTLIBS}

%.o: %.cc
	${CXX} ${CXXFLAGS} ${INCS} -c $< -o $@

clean::
	rm -f ${OBJS} mcping
