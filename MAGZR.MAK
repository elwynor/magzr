###############################################################################
#####                 This makefile generates MAGZR.DLL                   #####
###############################################################################
!include $(WGDEV)\src\gcrules.mak

VIRDIR = .\GCVIRDAT

DLLLIB = $(DLLLIB) wgserver.lib galgsbl.lib
DEFILE = 
PARSEOPTS = $(PARSEOPTS) -I. -DIS30 

VIRFILES = \
     GCVIRDAT\magzru.vir

!if $(OS) == WG2
DLLLIB = $(DLLLIB) $(BORLAND)\lib\mathh.lib ${DOSEXT}\bc4\lib\phapi.lib
MATHDLL = $(DOSEXT)\bc4\lib\fpdmy
DEFILE = $(WGLIBDIR)\mathdef.def
!endif

OBJFILES = \
     ${TEMPDIR}\magzr.obj \

start:              \
     $(GCBUILD)     \
     magzr.dll

magzr.dll:         \
     .\magzr.h      \
     .\magzrdat.h   \
     $(OBJFILES)    \
     $(DLLLIB)      \
     $(DEFILE)      \
     $(VIRFILES)
     $(LINK) $(LIBCMD) @&&|
$(PRODLL) ${MATHDLL} $(OBJFILES)
$(RUNDIR)\$&
$(RUNDIR)\$&
$(DLLLIB) $(LINKDLL)
$(DEFILE)
|
