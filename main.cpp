#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <lua.h>
#include <lualib.h>
#include <Luau/Compiler.h>
int main(int argc, char** argv) {
    if (argc != 2 || std::string(argv[1]) == "--help") {
        std::cout << "Usage: ZetaExecutorLite script.luau\n";
        return argc == 2 ? 0 : 2;
    }
    std::ifstream file(argv[1]);
    if (!file) { std::cerr << "Cannot open script\n"; return 2; }
    std::ostringstream source;
    source << file.rdbuf();
    lua_State* L = luaL_newstate();
    if (!L) return 2;
    luaL_openlibs(L);
    luaL_sandbox(L);
    auto bytecode = Luau::compile(source.str());
    int status = luau_load(L, argv[1], bytecode.data(), bytecode.size(), 0);
    if (!status) status = lua_pcall(L, 0, 0, 0);
    if (status) {
        const char* error = lua_tostring(L, -1);
        std::cerr << (error ? error : "Unknown error") << '\n';
    }
    lua_close(L);
    return status ? 1 : 0;
}
