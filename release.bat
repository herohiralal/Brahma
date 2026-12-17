@echo off
setlocal
cd /d "%~dp0"

for /f %%i in ('git status --porcelain') do (echo working tree is not clean & exit /b 1)

call brahma.bat -quick bumpversion.c -run
if not exist version.txt (echo version bump failed & exit /b 1)
for /f "tokens=1-3" %%a in (version.txt) do (set "MAJOR=%%a" & set "MINOR=%%b" & set "PATCH=%%c")
del version.txt
git diff --quiet && (echo version bump failed & exit /b 1)

set "VERSION=%MAJOR%.%MINOR%.%PATCH%"
set "ZIP=brahma-%MAJOR%-%MINOR%-%PATCH%.zip"

git commit -am "release %VERSION%" || exit /b 1
git push || exit /b 1

tar -a -cf "%ZIP%" Brahma.h brahma.bat brahma.sh || exit /b 1

git tag %VERSION% && git push origin %VERSION% && gh release create %VERSION% "%ZIP%" --title %VERSION% --notes ""
set "ERR=%errorlevel%"
del "%ZIP%"
exit /b %ERR%
