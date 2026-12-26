# Zeta Executor Lite
Interpretador local Luau para Windows. Não injeta código no Roblox nem fornece APIs do jogo.

## Compilar
Instale Git, CMake e Visual Studio com C++.
```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
.\build\Release\ZetaExecutorLite.exe exemplo.luau
```
Execute somente scripts confiáveis. Interface gráfica e integração Studio ainda não implementadas. Compilação ainda não verificada.
