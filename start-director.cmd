@echo off
rem Starts the Director (Opus) for this game with Remote Control, so you can follow and approve from the Claude app.
cd /d "%~dp0"
claude --model claude-opus-5-5 --remote-control
