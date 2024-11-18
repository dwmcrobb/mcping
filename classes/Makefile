load $(shell pkg-config --variable=libdir dwmgmk)/dwm_gmk.so(dwm_gmk_setup)
classesDir := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))

$(dwm_include $(classesDir)/src/Makefile)

$(dwm_myns classes)
$(dwm_aliasfn my,dwm_my)
$(dwm_aliasfn ifcwd,dwm_ifcwd)

$(eval TARGETS $(ifcwd :=,?=) $(my lib.Lib))
$(eval CLEANTARGETS $(ifcwd :=,?=) $(my lib.Clean))
$(eval DISTCLEANTARGETS $(ifcwd :=,?=) $(my lib.Deps))
$(eval TARTARGETS $(ifcwd :=,?=) ${TARDIR}/lib/libDwmMcping.a)
