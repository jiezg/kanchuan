@echo off
REM kanchuan GUI launcher via WSL2 + WSLg
REM Usage: double-click or run in cmd
REM Prerequisite: CentOS6 distro imported (wsl --import)

set WSL_DISTRO=CentOS6
set WSL_APP_DIR=/mnt/c/Projects/kanchuan/linux/dist/kanchuan-linux-x86_64-v1.2.0

echo Starting kanchuan GUI via WSL2 (%WSL_DISTRO%)...
REM Single wsl call: kill leftover + wait WSLg + run
wsl -d %WSL_DISTRO% -u root -- bash -c "pkill -x kanchuan 2>/dev/null; sleep 1; cd %WSL_APP_DIR% && exec ./run.sh"
