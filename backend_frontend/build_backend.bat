@echo off
setlocal
cd /d "%~dp0"
"..\tools\apache-maven-3.9.9\bin\mvn.cmd" -DskipTests package
pause
