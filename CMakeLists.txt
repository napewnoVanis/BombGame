cmake_minimum_required(VERSION 4.2)
project(BombGame)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(EOS_ROOT ${CMAKE_SOURCE_DIR}/third_party/eos)
set(EOS_INCLUDE_DIR ${EOS_ROOT}/Include)
set(EOS_LINUX_BIN_DIR ${EOS_ROOT}/Bin/Linux)
set(EOS_WINDOWS_BIN_DIR ${EOS_ROOT}/Bin/Win64)
set(EOS_WINDOWS_LIB_DIR ${EOS_ROOT}/Lib/Win64)
set(EOS_LINUX_LIBRARY ${EOS_LINUX_BIN_DIR}/libEOSSDK-Linux-Shipping.so)
set(EOS_WINDOWS_LIBRARY ${EOS_WINDOWS_LIB_DIR}/EOSSDK-Win64-Shipping.lib)
set(EOS_WINDOWS_DLL ${EOS_WINDOWS_BIN_DIR}/EOSSDK-Win64-Shipping.dll)
set(EOS_WINDOWS_MINGW_LIBRARY ${EOS_ROOT}/Lib/MinGW/libEOSSDK-Win64-Shipping.a)

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(GLEW REQUIRED)
find_package(glm REQUIRED)
find_package(tinyobjloader REQUIRED)
find_package(lodepng REQUIRED)

add_executable(BombGame
        src/main.cpp
        src/core/Input.cpp
        src/core/Input.h
        src/graphics/Camera.cpp
        src/graphics/Camera.h
        src/game/Player.cpp
        src/game/Player.h
        src/graphics/MainShader.cpp
        src/graphics/MainShader.h
        src/graphics/ObjLoader.cpp
        src/graphics/ObjLoader.h
        src/graphics/TextureLoader.cpp
        src/graphics/TextureLoader.h
        src/graphics/Mesh.cpp
        src/graphics/Mesh.h
        src/graphics/Model.cpp
        src/graphics/Model.h
        src/game/Arena.cpp
        src/game/Arena.h
        src/game/LightTower.cpp
        src/game/LightTower.h
        src/game/LightPoint.cpp
        src/game/LightPoint.h
        src/game/Block.cpp
        src/game/Block.h
        src/game/ArenaSeats.cpp
        src/game/ArenaSeats.h
        src/graphics/SkyBox.cpp
        src/graphics/SkyBox.h
        src/game/CollisionSystem.cpp
        src/game/CollisionSystem.h
        src/game/Bot.cpp
        src/game/Bot.h
        src/game/FirstPersonHands.cpp
        src/game/FirstPersonHands.h
        src/game/PlayerModel.cpp
        src/game/PlayerModel.h
        src/game/Bomb.cpp
        src/game/Bomb.h
        src/game/BombManager.cpp
        src/game/BombManager.h
        src/game/ExplosionSystem.cpp
        src/game/ExplosionSystem.h
        src/ui/UiRenderer.cpp
        src/ui/UiRenderer.h
        src/ui/MenuSystem.cpp
        src/ui/MenuSystem.h
        src/ui/Button.cpp
        src/ui/Button.h
        src/ui/TextBox.cpp
        src/ui/TextBox.h
        src/network/EOSConfig.h
        src/network/EOSManager.cpp
        src/network/EOSManager.h
        src/network/EOSLobbyManager.cpp
        src/network/EOSLobbyManager.h
        src/network/EOSP2PTransport.cpp
        src/network/EOSP2PTransport.h
        src/network/NetworkPacket.cpp
        src/network/NetworkPacket.h
        src/network/RemotePlayer.cpp
        src/network/RemotePlayer.h
        src/network/NetworkGameManager.cpp
        src/network/NetworkGameManager.h)

add_custom_command(TARGET BombGame POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:BombGame>/assets
)

target_include_directories(BombGame PRIVATE
        ${EOS_INCLUDE_DIR}
)

target_link_libraries(BombGame
        PRIVATE
        OpenGL::GL
        glfw
        GLEW::GLEW
        glm::glm
        tinyobjloader::tinyobjloader
        lodepng
)
if (MINGW)
    target_link_options(BombGame PRIVATE
            -static
            -static-libgcc
            -static-libstdc++
    )
endif()
if (WIN32)
    if (MINGW)
        target_link_libraries(BombGame PRIVATE ${EOS_WINDOWS_MINGW_LIBRARY})
    else()
        target_link_libraries(BombGame PRIVATE ${EOS_WINDOWS_LIBRARY})
    endif()

    add_custom_command(TARGET BombGame POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${EOS_WINDOWS_DLL}
            $<TARGET_FILE_DIR:BombGame>/EOSSDK-Win64-Shipping.dll
    )
elseif (UNIX AND NOT APPLE)
    target_link_libraries(BombGame PRIVATE ${EOS_LINUX_LIBRARY})

    set_target_properties(BombGame PROPERTIES
            BUILD_RPATH "\$ORIGIN;${EOS_LINUX_BIN_DIR}"
    )

    add_custom_command(TARGET BombGame POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${EOS_LINUX_LIBRARY}
            $<TARGET_FILE_DIR:BombGame>/libEOSSDK-Linux-Shipping.so
    )
else()
    message(FATAL_ERROR "EOS SDK path is configured only for Linux and Windows")
endif()