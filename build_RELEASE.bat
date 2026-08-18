@echo off

setlocal enabledelayedexpansion
set WD=%~dp0
set OBJ=%WD%obj\release\
set BIN=%WD%bin\release\
set SRC=%WD%src\

echo ==================================
echo build_RELEASE Bombfield
echo ==================================

if not exist %OBJ% mkdir %OBJ%
if not exist %BIN% mkdir %BIN%

set SOURCE=%1
set LIBRARIES=%2
set INCLUDES=%WD%include\
set STD=c++14

if [%SOURCE%] == [] (
	for %%f in (%SRC%*.cpp) do (
		set SOURCE=!SOURCE! %%f
	)
)

cl /EHsc /Fe%BIN% /Fo%OBJ% /std:%STD% /I%INCLUDES% /MD /O2 %SOURCE% /link /LIBPATH:%WD%lib\ %LIBRARIES%

