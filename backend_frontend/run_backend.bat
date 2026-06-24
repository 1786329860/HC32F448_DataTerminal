@echo off
setlocal
cd /d "%~dp0"

if not exist "target\data-terminal-1.0.0.jar" (
  echo Building backend...
  "..\tools\apache-maven-3.9.9\bin\mvn.cmd" -DskipTests package
  if errorlevel 1 (
    echo Build failed.
    pause
    exit /b 1
  )
)

echo Starting HC32F448 Data Terminal...
echo Open http://localhost:8080 in your browser.
java -jar "target\data-terminal-1.0.0.jar"
pause
