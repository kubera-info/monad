##########################################################################
### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
##########################################################################

MND_TITLE=Prepare files for the installers of Coloring Book

include "..\..\..\..\MonadEngine\Assets\NMake\Header.mk"

APPVER=6.1.0.0
MICROSOFT=..\MicrosoftStore

all: Init clean bundle

clean:
	-@mkdir $(MICROSOFT) >nul 2>&1
	-@if exist $(MICROSOFT)\*.msix del $(MICROSOFT)\*.msix >nul 2>&1
	-@if exist $(MICROSOFT)\*.msixbundle del $(MICROSOFT)\*.msixbundle >nul 2>&1

bundle:
	@copy ..\SetupBook\AppPackages\SetupBook_$(APPVER)_ARM64_Test\*.msix $(MICROSOFT) >nul 2>&1
	@copy ..\SetupBook\AppPackages\SetupBook_$(APPVER)_x64_Test\*.msix $(MICROSOFT) >nul 2>&1
	@MakeAppx.exe bundle /d $(MICROSOFT) /bv $(APPVER) /p ..\book$(APPVER).msixbundle
	@move ..\book$(APPVER).msixbundle $(MICROSOFT) >nul 2>&1
	-@if exist $(MICROSOFT)\*.msix del $(MICROSOFT)\*.msix >nul 2>&1