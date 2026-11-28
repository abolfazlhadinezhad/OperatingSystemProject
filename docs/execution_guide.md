# Windows/WSL2 execution guide

PowerShell (administrator if WSL is not installed):

```powershell
wsl --install -d Ubuntu
wsl --update
wsl -d Ubuntu
```

Ubuntu terminal:

```bash
cd /mnt/e/PROJECTS/OperatingSystemProject
sudo apt update
sudo apt install -y build-essential cmake ninja-build git python3 psmisc iproute2 strace
cmake --preset debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/library_phase1 --scenario-dir scenarios/basic --log-file logs/phase1.log
./build/library_phase2 --scenario-dir scenarios/basic --log-file logs/phase2.log
pstree -p
ps -eLf | grep library_phase
ss -ltnp
tail -f logs/phase2.log
rm -rf build && cmake --preset debug && cmake --build build --parallel
```

In VS Code install the WSL extension, run `code .` from Ubuntu, and select the Linux CMake kit. A repository inside the WSL ext4 filesystem is normally faster for builds; `/mnt/e` is convenient for Windows access but may be slower. Optional diagnostics are `gdb`, `valgrind`, and `strace`.
