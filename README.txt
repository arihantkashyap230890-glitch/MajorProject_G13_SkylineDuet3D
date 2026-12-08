SKYLINE DUET 3D — WINDOWS PORTABLE RELEASE CANDIDATE
Version 0.1.2+20261126.3
STATUS: Candidate qualification is incomplete. See the accompanying release work report before promotion.

START
Run SkylineDuet3D.exe. This folder is self-contained for compatible Windows systems.

CONTROLS
At HOME, Enter or Play continues. C opens Customize, K opens Skills, and O opens Audio Settings. Escape backs out of menus.
During rooftop play, A/D or Left/Right run, W/S or Up/Down shift lanes, Space jumps or wall-kicks, Shift dashes, Q swaps the lead runner, E performs a sync leap when sync is high, P pauses, R restarts, and Escape quits. Hold the right mouse button and move the mouse to orbit the camera.

VOICE
Offline voice control uses the Windows SAPI recognizer and the included command grammar. In a campaign mission, commands include Run, Jump, Go/Move left, Go/Move right, Jump left/right, Move left/right and jump, and Left/Right then jump. Left/right voice commands steer across the roof while campaign forward momentum continues. F4 toggles voice control. The HUD shows microphone and recognition status. Voice input requires a working microphone and Windows speech recognition support.

SAVES AND SETTINGS
Settings and portable saves are stored beside the game when the folder is writable. In protected locations, the game uses %LOCALAPPDATA%\SkylineDuet3D. Existing user data in the original project was not copied into this distribution.

PACKAGE CONTENTS
GraphicsPack, Sfx, AudioPack, character models, voice grammar, configuration, and the MinGW runtime DLLs required by this executable are included. The legacy multi-gigabyte res\graphics_pack data files are retained in the development project and are not used by this manifest-driven release package.

TROUBLESHOOTING
Review logs\game_startup.log for startup diagnostics. The MinGW runtime license texts are in licenses\. Third-party notices are in THIRD-PARTY-NOTICES.txt.
