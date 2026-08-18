@echo off

setlocal enabledelayedexpansion
set WD=%~dp0
set OBJ=%WD%obj\debug\
set BIN=%WD%bin\debug\
set PDB=%WD%pdb\
set SRC=%WD%src\

echo ==================================
echo build_DEBUG Bombfield
echo ==================================

if not exist %OBJ% mkdir %OBJ%
if not exist %BIN% mkdir %BIN%
if not exist %PDB% mkdir %PDB%

set SOURCE=%1
set LIBRARIES=%2
set INCLUDES=%WD%include\
set STD=c++14

if [%SOURCE%] == [] (
	for %%f in (%SRC%*.cpp) do (
		set SOURCE=!SOURCE! %%f
	)
)

cl /EHsc /D_DEBUG /Fe%BIN% /Fo%OBJ% /Fd%PDB% /std:%STD% /I%INCLUDES% /MDd /Zi %SOURCE% /link /LIBPATH:%WD%lib\ %LIBRARIES% 
