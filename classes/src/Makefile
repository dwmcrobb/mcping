load $(shell pkg-config --variable=libdir dwmgmk)/dwm_gmk.so(dwm_gmk_setup)

$(dwm_aliasfn my,dwm_my)
$(dwm_myns lib)
$(my mydir := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))))

$(dwm_include $(abspath $(my mydir)/../../Makefile.vars))

$(dwm_setlibvars lib,../lib/libDwmMcping.a,../obj,deps,.+\.(cc|lex|y)$$)

$(my Incs       := ${CLASSINC} ${EXTINCS})
$(my CxxFlags   := ${CXXFLAGS} ${PTHREADCXXFLAGS} $(my Incs))
$(my Compile    := $(CXX) $(my CxxFlags))

$(eval TARGETS          $(dwm_ifcwd :=,+=) $(my lib.Lib))
$(eval CLEANTARGETS     $(dwm_ifcwd :=,+=) $(my lib.Clean))
$(eval DEPSTARGETS      $(dwm_ifcwd :=,+=) $(my lib.Deps))
$(eval DISTCLEANTARGETS $(dwm_ifcwd :=,+=) $(my lib.Deps))

$(dwm_include $(abspath $(my mydir)/../../Makefile.rules))

#  dependencies generation and inclusion
$(eval $(dwm_cppdeps2 ../obj,$(my CxxFlags)))

# $(info $(dwm_cppdeps2 ../obj,$(my CxxFlags)))

$(my lib.Lib):: $(my lib.Objs)
	@dwmgmk_quiet "creating $(dwm_relpwd $@)"\
	 ar rv $@ $^

$(my ObjDir)/%.o: $(my mydir)/%.cc $(my mydir)/deps/%_deps
	@dwmgmk_quiet "compiling $(dwm_relpwd $<)" \
	 $(my lib.Compile) -c $< -o $@

$(my lib.mydir)/%Parse.cc $(my lib.mydir)/%Parse.hh &: $(my lib.mydir)/%Parse.y
	@dwmgmk_quiet "generating parser from $(dwm_relpwd $<)" \
	 bison -d -o $(patsubst %.hh,%.cc,$@) $<

$(my lib.mydir)/%Lex.cc: $(my lib.mydir)/%Lex.lex
	@dwmgmk_quiet "generating lexer from $(dwm_relpwd $<)" \
	 flex -f -o$@ --header-file=$(patsubst %.cc,%.hh,$@) $<
