load $(shell pkg-config --variable=libdir dwmgmk)/dwm_gmk.so(dwm_gmk_setup)
libSrcMkFile := $(abspath $(lastword $(MAKEFILE_LIST)))
$(dwm_aliasfn my,dwm_my)
$(dwm_myns lib)
$(my mydir := $(abspath $(dir $(libSrcMkFile))))

$(dwm_include $(abspath $(my mydir)/../../Makefile.vars))

$(dwm_setlibvars lib,../lib/libDwmMcping.a,../obj,deps,.+\.cc$$)

$(my Incs       := ${CLASSINC} ${EXTINCS})
$(my CxxFlags   := ${CXXFLAGS} ${PTHREADCXXFLAGS} $(my Incs))
$(my Compile    := $(CXX) $(my CxxFlags))

$(eval TARGETS          $(dwm_ifcwd :=,+=) $(my lib.Lib))
$(eval CLEANTARGETS     $(dwm_ifcwd :=,+=) $(my lib.Clean))
$(eval DEPSTARGETS      $(dwm_ifcwd :=,+=) $(my lib.Deps))
$(eval DISTCLEANTARGETS $(dwm_ifcwd :=,+=) $(my lib.Deps))

$(dwm_include $(abspath $(my mydir)/../../Makefile.rules))

#  dependency rule
$(eval $(dwm_cppdeps $(my mydir)/deps,\
$(abspath $(my mydir)/../obj),$(my mydir)/%.cc,\
${CXX} -MM $(my CxxFlags) -c $<,.o .lo))

#  only include dependency makefiles if target is not a 'clean' target
ifeq ("","$(dwm_rgxmatch ^(clean|distclean|cleandeps)$$,$(MAKECMDGOALS))")
$(dwm_include $(my Deps))
endif

$(my lib.Lib):: $(my lib.Objs)
	@dwmgmk_quiet "creating $(dwm_relpwd $@)"\
	 ar rv $@ $^

$(my ObjDir)/%.o: $(my mydir)/%.cc $(my mydir)/deps/%_deps
	@dwmgmk_quiet "compiling $(dwm_relpwd $<)" \
	 $(my lib.Compile) -c $< -o $@

