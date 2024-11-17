load $(shell pkg-config --variable=libdir dwmgmk)/dwm_gmk.so(dwm_gmk_setup)
$(dwm_aliasfn my,dwm_my)
$(my mydir := $(abspath $(dir $(abspath $(lastword $(MAKEFILE_LIST))))))
$(dwm_include $(abspath $(my mydir)/../../Makefile.vars))

CXXFLAGS  := -g -O -std=c++20
INCS      := ${CLASSINC} ${EXTINCS}
CLASSLIB  := ../../classes/lib/libDwmMcping.a
OBJS      := mcping.o \
             DwmMcpingColorPairs.o \
	     DwmMcpingHostsWindow.o

mcping: ${OBJS}
	${CXX} -o $@ $^ ${CLASSLIB} ${EXTLIBS}

%.o: %.cc
	${CXX} ${CXXFLAGS} ${INCS} -c $< -o $@

clean::
	rm -f ${OBJS} mcping
