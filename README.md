# BombGame

**C++20 · OpenGL 3.3 · GLSL · CMake · Epic Online Services**

A first-person 3D arena game built around a custom OpenGL rendering pipeline, destructible voxel-like environments, throwable bomb physics, AI behavior, and two-player online matches. The project emphasizes **graphics programming, real-time simulation, and multiplayer state synchronization** rather than relying on a game engine. Was an university project

## Technical highlights

- **Custom rendering pipeline:** OpenGL Core Profile, GLSL vertex/geometry/fragment shaders, OBJ model loading, mesh and material abstractions, and a separate UI renderer.
- **Data-driven materials and lighting:** multiple texture maps, tangent-space normal mapping, layered parallax mapping, and an array of attenuated point lights.
- **Efficient arena rendering:** GPU instancing for repeated block geometry, with instance transformations rebuilt when destructible blocks change.
- **Physics and AI:** first-person motion and collision handling; bombs with gravity, bouncing, timed detonation, and explosion-radius hit detection; a state-driven AI opponent.
- **Networked gameplay:** EOS lobbies and P2P transport, a host-authoritative simulation, serialized state packets, chunked arena snapshots, acknowledgments, and periodic state updates.

## Architecture and implementation

### Rendering and material system

The graphics layer is organized around [`Mesh`](src/graphics/Mesh.cpp), [`Model`](src/graphics/Model.cpp), [`ObjLoader`](src/graphics/ObjLoader.cpp), [`TextureLoader`](src/graphics/TextureLoader.cpp), and [`MainShader`](src/graphics/MainShader.cpp).

- Meshes use vertex array and vertex buffer objects with attributes for position, normal, UV coordinates, and tangent. Model transforms are sent as matrices rather than fixed-function OpenGL transformations.
- **Instanced rendering** uploads a matrix per instance and uses attribute divisors to draw multiple copies of the same mesh with `glDrawArraysInstanced`. This is especially useful for the arena's repeated blocks.
- The material system supports **diffuse, normal, height, specular, ambient occlusion, emission, and roughness maps**, plus configurable material lighting parameters.
- The [`fragment shader`](assets/shaders/main.frag) constructs a **TBN basis** for normal mapping and converts the view direction into tangent space for **layered parallax mapping**. Lighting combines ambient, diffuse, specular, and emission contributions from multiple point lights, including temporary explosion lights.
- A dedicated [`UiRenderer`](src/ui/UiRenderer.cpp) handles menu elements and text separately from the 3D scene.

### Arena generation, collisions, and bomb simulation

[`Arena`](src/game/Arena.cpp) builds an enclosed environment with a permanent floor and walls, destructible block layers, and randomly placed structures. Active blocks are indexed by their grid coordinates for fast lookup. Destruction updates both the block data and the corresponding instance buffers.

[`CollisionSystem`](src/game/CollisionSystem.cpp) resolves player movement against the environment. The [`Player`](src/game/Player.cpp) implementation adds acceleration, jumping, crouching, gravity, and a first-person camera.

[`BombManager`](src/game/BombManager.cpp) manages spawning, pickup/throw interactions, fuse timers, and bomb trajectories. Bombs bounce against the arena and use **explosion-volume checks**, not direct bomb–player contact, to determine hits. The [`ExplosionSystem`](src/game/ExplosionSystem.cpp) manages explosion effects and block destruction.

### AI and procedural character animation

The [`Bot`](src/game/Bot.cpp) uses gameplay states to search for bombs, approach pickups, decide when to throw, dodge incoming threats, and escape explosions. Movement decisions include obstacle avoidance and evasive directions.

[`PlayerModel`](src/game/PlayerModel.cpp) animates separate body parts using per-part transformation matrices and time-dependent rotations. The model supports idle, running, jumping, crouching, and crouch-walking poses without pre-recorded skeletal animation clips. First-person hands are rendered separately.

### Multiplayer and synchronization

The networking layer is split into distinct responsibilities:

| Component | Responsibility |
| --- | --- |
| [`EOSManager`](src/network/EOSManager.cpp) | EOS initialization and device-ID login |
| [`EOSLobbyManager`](src/network/EOSLobbyManager.cpp) | Lobby creation, joining, and member discovery |
| [`EOSP2PTransport`](src/network/EOSP2PTransport.cpp) | Peer-to-peer packet transport |
| [`NetworkPacket`](src/network/NetworkPacket.cpp) | Explicit serialization and deserialization |
| [`NetworkGameManager`](src/network/NetworkGameManager.cpp) | Match lifecycle, authority, and synchronization |
| [`RemotePlayer`](src/network/RemotePlayer.cpp) | Rendering and animation of the remote character |

The **host is authoritative** over the arena, bomb simulation, and match outcome. At match start, the generated arena is transferred in **chunks**, with snapshot acknowledgments and retransmission handling. During the match, player/world state is exchanged at a configured **30 Hz** interval; block-destruction and explosion events are also synchronized. A handshake is used to establish the P2P connection before the host starts a match.

## Technologies

| Area | Technologies |
| --- | --- |
| Language and build | C++20, CMake |
| Graphics | OpenGL 3.3 Core Profile, GLSL, GLEW |
| Window and input | GLFW |
| Mathematics | GLM |
| Assets | tinyobjloader (OBJ), lodepng (PNG) |
| Networking | Epic Online Services SDK: Connect, Lobbies, P2P |
| Platforms configured | Linux, Windows |

## Build and configuration

The repository's [`CMakeLists.txt`](CMakeLists.txt) specifies **CMake 4.2+**, a C++20 toolchain, and development packages for OpenGL, GLFW, GLEW, GLM, tinyobjloader, and lodepng. Platform-specific EOS SDK files are expected under `third_party/eos/`.

**EOS credentials are intentionally excluded.** You must create `src/network/EOSConfig.h` locally with the configuration values required by [`EOSManager.cpp`](src/network/EOSManager.cpp), using an EOS application you control. Never commit private credentials.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

Run the resulting `BombGame` executable from the build output directory. CMake copies the `assets/` directory and the required EOS runtime library alongside it. A correctly configured EOS application is required for online features.

## Controls

`WASD` move · Mouse look · `Space` jump · `Ctrl` / `C` crouch · Left click pick up/throw bomb · `F3` debug/free-camera mode.

## Code map

```text
src/
├── core/       Input handling
├── graphics/   Meshes, models, materials, shaders, camera
├── game/       Arena, player, physics, bot, bombs, animation
├── network/    EOS integration, packets, state synchronization
├── ui/         Menus, buttons, text, interface rendering
└── main.cpp    Initialization and game loop
assets/         GLSL shaders, models, textures, fonts
third_party/    EOS SDK distribution
```

**Asset credits:** third-party bleacher and portable light tower models are documented in [`CREDITS.txt`](CREDITS.txt). Third-party libraries and SDK components retain their own licenses.
