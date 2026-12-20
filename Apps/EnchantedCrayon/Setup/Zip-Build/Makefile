##########################################################################
### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
##########################################################################

MND_TITLE=Prepare files for the installers of Coloring Book
MND_BOOK=..\SteamStore\Book.zip
include "..\..\..\..\MonadEngine\Assets\NMake\Header.mk"

all: Init clean_book build_zip clean_intermediate

clean_book:
	-@if exist $(MND_BOOK) del $(MND_BOOK) >nul 2>&1
	-@if exist ..\Book.zip del ..\Book.zip >nul 2>&1

build_zip:
	@echo Preparing copies of Coloring Book files for the installers...
	@xcopy /s/y/i ..\..\Res\*.monad$$??? ..\SteamStore\Res
	@cd ..\SteamStore
	@copy /y ..\..\Release\*.exe ..\SteamStore\Book
	@copy /y ..\..\Release\*.dll ..\SteamStore\Book
	@tar.exe acvf ..\Book.zip --exclude=.gitignore .
	@move ..\Book.zip $(MND_BOOK)

clean_intermediate:
	-@del /s ..\SteamStore\Res\*.monad$$??? >nul 2>&1
	-@if exist ..\SteamStore\Book\*.exe del ..\SteamStore\Book\*.exe >nul 2>&1
	-@if exist ..\SteamStore\Book\*.dll del ..\SteamStore\Book\*.dll >nul 2>&1

clean: clean_book clean_intermediate

clean:
	-@if exist "..\Book.zip" del "..\Book.zip" >nul 2>&1