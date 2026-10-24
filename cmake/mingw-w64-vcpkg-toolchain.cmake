set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

set(CMAKE_C_COMPILER x86_64-w64-mingw32-gcc)
set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++)

set(CMAKE_RC_COMPILER x86_64-w64-mingw32-windres)

set(VCPKG_TARGET_TRIPLET x64-mingw-static CACHE STRING "")

set(X_VCPKG_APPLOCAL_DEPS_INSTALL OFF CACHE BOOL "")
set(VCPKG_APPLOCAL_DEPS OFF CACHE BOOL "")

include("/home/vanya/.vcpkg-clion/vcpkgBG/scripts/buildsystems/vcpkg.cmake")