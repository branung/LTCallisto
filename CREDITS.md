Credits
=======

Contributors
------------

- **branung**: LTCallisto itself - the LithTech compatibility layers and engine variables as well the conversion of LT1 and 2 games to Jupiter.
- **Katana-Steel**: Maintained the Linux fork this repository grew from. Moved the renderer onto DXVK, made Unix versions of the resource lookups, and made many GCC, Clang and memory safety fixes.
- **Rohit Nirmal**: Brought No One Lives Forever 2 up on Linux with retail data: the DXVK renderer path, SDL input and events, resolution changes, OpenAL sound fixes, Linux music backend, and case and path fixes.
- **penenin**: Created the repository from the GPL release. Built the engine and No One Lives Forever 2 in a single CMake tree, and got 64 bit and other compilers building.
- **MWisBest**: Visual Studio 2015 support, repo fixes, and general cleanup.


Third party code in this repository
-----------------------------------

| Code | Where | Author | License |
|---|---|---|---|
| JSON for Modern C++ | `json/` | Niels Lohmann | MIT |
| cppcodec | `cppcodec/` | Jakob Petsovits | MIT |
| zlib | `libs/zlib/` | Jean-loup Gailly and Mark Adler | zlib |
| FreeType 2.0.1 | `runtime/ui/src/freetype-2.0.1/` | The FreeType Project | FreeType License |
| FFmpeg, the Bink decoder only | `libs/ffmpeg/` | The FFmpeg developers, trimmed by bibendovsky's LTJS | LGPL 2.1 |
| libsmacker | `libs/libsmacker/` | Greg Kennedy | LGPL 2.1 |
| dmusic | `libs/dmusic/` | GothicKit contributors | MIT |
| TinySoundFont | `libs/dmusic/vendor/TinySoundFont/` | Bernhard Schelling | MIT |
| IMA music sequencer | `libs/IMASeq/` | A transcription of OpenBlood2's IMA engine by demonixis | MIT |

Libraries and drivers used by the builds
----------------------------------------

- **SDL2**, by Sam Lantinga and the SDL contributors, for windows, input and controllers.
- **DXVK**, by Philip Rebohle and contributors, runs the Direct3D 9 renderer over Vulkan on Linux and macOS. **dxvk-native**, by Joshua Ashton, was the first native build of it.
- **KosmicKrisp**, LunarG's Vulkan driver over Metal in Mesa, runs DXVK on macOS.
- **OpenAL Soft**, by Chris Robinson, for sound on Windows, Linux and macOS. The Windows packages include its library under the LGPL.
- **mpg123**, for decoding MP3s on Linux and macOS.
- **libcurl**, by Daniel Stenberg and contributors, which the launcher uses to check for updates.
- **Microsoft's DirectX SDK** headers and libraries, for the Windows build.

Outside references
------------------

- **haekb** (HeyThereCoffee): LithFix, the nolf2-modernizer, LTEL and the LithTech 1.0 music player (the working reference for Shogo's and Blood 2's IMA music), the io_scene_lithtech Blender addon, the Godot DAT and ABC readers, and LithTools. These were invaluable when first researching LithTech 1.0.
- **Five-Damned-Dollarz**: d_ren, a prototype LithTech 1.0 renderer whose interface work documents how the 1.0 renderer and worlds behave.
- **demonixis**: OpenBlood2, whose IMA engine the music sequencer follows.
- **bibendovsky**: LTJS, another port of the same Jupiter release, used as a second opinion for No One Lives Forever 2.
- **lemiur**: AVP2 Reconstructed, a function matching decompile of the Aliens versus Predator 2 engine and renderer, used as a reference for the LithTech 2 line.
- **nolffan**: the function matching rebuilds of No One Lives Forever, No One Lives Forever 2, Contract J.A.C.K. and Tron 2.0, and their tools.
- **cmbasnett**: io_scene_abc, the Blender addon io_scene_lithtech grew from.
- **AkvenJan**: DTX Meta Transfer, for texture format research.
- **Ghidra**, **Capstone**, **radare2**, **angr** and **pefile**, which were used to read the original binaries.
