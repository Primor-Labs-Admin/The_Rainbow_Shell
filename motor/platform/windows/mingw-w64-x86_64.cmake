# The Rainbow Shell: compilação cruzada para Windows x86_64 com MinGW-w64 (Debian/Ubuntu: apt install mingw-w64).
#   cmake -S motor -B build/win -G Ninja -DCMAKE_TOOLCHAIN_FILE=motor/platform/windows/mingw-w64-x86_64.cmake \
#         -DCT_SDL2_MINGW=<SDL2-2.30.10>/x86_64-w64-mingw32 -DCMAKE_BUILD_TYPE=Release -DCT_DATAFREE=ON -DCT_SO_JOGO=ON
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_C_COMPILER x86_64-w64-mingw32-gcc)
set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++)
set(CMAKE_RC_COMPILER x86_64-w64-mingw32-windres)
set(CMAKE_FIND_ROOT_PATH /usr/x86_64-w64-mingw32)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE BOTH)
