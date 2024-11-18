QTMAKEFILE := $(shell ls Makefile 2>/dev/null)

ifeq ("${QTMAKEFILE}","Makefile")
include Makefile
else
include Makefile

Makefile: qmcping.pro
	qmake
endif
