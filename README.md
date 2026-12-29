<h1 align="center">LTCallisto</h1>

<p align="center">
<img src=".\tools\launcher\ltcallisto.png" alt="Alt text" width="150">
</p>

<p align="center">
<a href="https://branung.github.io/ltcallisto/">Website and downloads</a>
</p>

LTCallisto is a source port of the Lithtech Jupiter engine (PC Enterprise Edition Build 69) that focuses on compatability with prior iterations of Lithtech. This is done through compatibility libraries that let LT1 and LT2 game code build and run within the engine. It also adds support for older texture, model and world formats by converting them over to Jupiter's equivalents in memory.

Several compatibility variables have been added to enable LithTech 1 and 2 behaviors, and these are all gating those differences at the engine level. Only a select few of these have been defaulted to on as they actually serve as decent engine fixes for all games, but these can be easily toggled off and applied to specific games if needed.

Currently Supported Games
----

- Shogo: Mobile Armor Division
- Blood II: The Chosen and its Nightmares Expansion
- The Operative: No One Lives Forever
- Die Hard: Nakatomi Plaza
- No One Lives Forever 2: A Spy in H.A.R.M.'s Way*

*NOLF2 support is still expiremental.

How to install
----

Note: You'll need your own copy of each game.

    1. Download LTCallisto for your system and extract it.
    2. Open LTCallisto and pick a game.
    3. Press Browse and choose the folder that holds the game's .rez files, then launch it.

macOS: the app isn't notarized by Apple, so macOS may block it the first time. If it does, go to System Settings > Privacy & Security and choose Open Anyway.

Linux: SDL2, OpenAL, mpg123 and a Vulkan driver need to be installed on your system.

Credits
----

For full credits list please see [Credits](CREDITS.md).

Disclosure
----

AI assistance was used during the decompilation process for older Lithtech engine iterations in order to understand their differences, as well helping in the reverse engineering process for games that never had their game side source code released (ie Die Hard).