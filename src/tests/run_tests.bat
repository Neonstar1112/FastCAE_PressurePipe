@echo off
setlocal
set "PYTHONPATH=%~dp0..\python;%PYTHONPATH%"
echo ==== test_analytical.py ====
py -3.12 "%~dp0test_analytical.py"
if errorlevel 1 exit /b 1
echo ==== test_inp_writer.py ====
py -3.12 "%~dp0test_inp_writer.py"
if errorlevel 1 exit /b 1
echo ==== test_frd_reader.py ====
py -3.12 "%~dp0test_frd_reader.py"
if errorlevel 1 exit /b 1
echo All tests passed.
endlocal
