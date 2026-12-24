# Terminal-Notepad-Dos
Terminal-Notepad-DOS is a text editor inspired by Windows Notepad, built entirely from scratch in C++, compiled with Borland Turbo C and DJGPP, and with the help of Google Gemini for classic MS-DOS environments. It brings a modern, Windows-like GUI experience into a pure text-mode terminal, and since version 3.0 into graphics modes too. Yes, I know that the whole program is made with the help of AI. Because I'm not good at coding at this level, I only know how to design the user interface, and I love a DOS and retro-futuristic aesthetic.

For version 3.0, Claude helped me find bugs and add new features.

**Download:** [the latest version](https://github.com/rajeevt2001/Terminal-Notepad-Dos/releases/latest). Unzip it and start `NOTEPAD.EXE`. It picks the 16-bit engine (8086 to 286) or the 32-bit engine (386 and newer) by itself.

Designed mainly for mouse-based usage, but keyboard navigation is completely supported.

Main Screen, running under DOSBox

![Main Screen, running under DOSBox](Screenshots/Screenshot2026-03-04115757.png)

Preview with demo text

![Preview with demo text](Screenshots/Screenshot2026-03-04151329.png)

Menus preview

![Menus](Screenshots/Screenshot2026-03-04115805.png) ![Menus](Screenshots/Screenshot2026-03-04115808.png) ![Menus](Screenshots/Screenshot2026-03-04115811.png)

# What's new in version 3.0

 - Graphics modes: Notepad now also runs where only graphics modes are available, from CGA to VESA. It draws the text with the PC's own font.

 - Start switches: `NOTEPAD /G` starts in the best standard graphics mode, `NOTEPAD /G:101` in one particular mode, `NOTEPAD BOOK.TXT` opens a file. They can be combined.

 - Safer saving: the original file is kept until the new one is completely on the disk. A full disk or a read-only file gives a clear message instead of a damaged file.

 - Partly loaded files can no longer be saved over the complete original.

 - New, Open and Exit ask about unsaved changes first, and Save As asks before it replaces an existing file.

 - 286 computers now get the 16-bit engine. The launcher used to take them for a 386.

The philosophy: no PC is obsolete as long as you can read books on it.

Graphics mode on VGA

![Notepad in a VGA graphics mode](Screenshots/NotepadV3-graphics-VGA.png)

Graphics mode on CGA (640x200)

![Notepad in a CGA graphics mode](Screenshots/NotepadV3-graphics-CGA.png)

# Features of the application:

Core Engine & Architecture:

 - Direct VRAM Rendering: Bypasses standard printf I/O to write directly to video memory (0xB800, or 0xB000 on monochrome cards), resulting in instant, flicker-free screen updates.

 - Graphics Mode Rendering: In CGA, EGA, VGA and VESA graphics modes the same screen is drawn as pixels with the PC's own font. Only the characters that changed are drawn again.

 - Two Engines in One File: NOTEPAD.EXE contains a 16-bit and a 32-bit engine and starts the right one for the processor.

 - Large Files: Disk Streaming mode (Settings, Other) reads only the needed parts of a file into memory.

 - Low-Level Hardware Polling: Uses BIOS memory peeking to track Shift, Alt, and Ctrl modifier keys in real-time without blocking the main program loop.

 - Custom Mouse Driver Integration: Communicates directly with INT 33h to provide full left/right click, double-click, and click-and-drag support.

 - Cross-Compatible Configs: Reads and writes to a config.txt file that is 100% interchangeable with the modern Windows version.

Advanced Editing Capabilities:

 - Dynamic Word Wrap: A highly optimised layout engine that wraps text in real-time, with a toggle to respect whole words or break mid-word.

 - Safe Saving: The new file is written completely before it takes the place of the old one, so a full disk does not cost you your text.

 - Undo/Redo Time Machine: Features a robust state snapshot system, grouped smartly by typing bursts and manual actions.

 - Text Selection & Clipboard: Hold Shift with arrow keys or click-and-drag the mouse to highlight text. Includes full Cut, Copy, Paste, and Delete mechanics via an internal memory clipboard.

 - Decoupled Camera System: Independent horizontal and vertical scrolling allows you to view text far beyond the edges of the screen. Text modes from 40x25 to 132x60 are supported.

Modern UI/UX in Text Mode:

 - Interactive File Browser: A completely custom open/save dialog that reads DOS directories. Includes live search filtering, file size formatting, and address path history (Back/Forward).

 - Keyboard Navigable: True to classic DOS software, the entire GUI can be used without a mouse (Except settings page). Press Alt to drop down menus, use Arrow Keys to navigate, and use Tab to cycle focus through dialog boxes.

 - Context Menus: Right-click anywhere on the text canvas to open a modern context menu at the cursor's location.

 - Dynamic Theming: Change background, foreground, selection, and critical warning colors in real-time.

 - Visual Polish: Includes modern UX touches like mouse hover effects, custom extended ASCII borders, and a "dimmed" background overlay when modal dialogs (like the Exit Warning) appear.

# Settings page

Display information

![Settings](Screenshots/Screenshot2026-06-29-145704.png)

Graphics settings with theme settings

![Settings](Screenshots/Screenshot2026-06-29-145718.png)

Other settings

![Settings](Screenshots/Screenshot2026-06-29-145732.png)

# Some preview screenshots with different themes 

![Settings](Screenshots/Screenshot2026-06-29-145803.png) ![Settings](Screenshots/Screenshot2026-06-29-145822.png)

## Recommended System Requirements

 - OS: MS-DOS 6.22+, FreeDOS, or modern emulators (DOSBox, DOSBox-X, PCem)

 - CPU: Intel 386

 - RAM: 8 MB

 - Video: VGA Compatible Graphics Card

 - Input: Microsoft Compatible Mouse (Serial or PS/2) and Standard Keyboard

## Absolute Minimum System Requirements

 - OS: MS-DOS 5.0+

 - CPU: Intel 8086
   
 - RAM: 1 MB

 - Video: CGA, EGA, VGA or MDA (Monochrome Display Adapter), in a text mode or a graphics mode
   
 - Input: Standard Keyboard [Mouse is required for changing settings, otherwise, use config.txt to edit settings]

# Tested on
DOS version 7.10 on DOSBox-X, from 1 MB to 16 MB RAM

Version 3.0: DOSBox-X only, set up as an 8086 with CGA, a 286 and a 486 with VGA and VESA modes. It has not been tested on real hardware yet.

# Building from the source

The sources are in `DOS Sources`. `GFXTEXT.H` is the graphics part of both engines.

 - NOTE16.EXE: Turbo C++ 3.0, `tcc -ml NOTE16.CPP`

 - NOTE32.EXE: DJGPP, `gcc -O2 -std=gnu++98 -nostdinc++ -fno-exceptions -fno-rtti -s -o NOTE32.EXE NOTE32.CPP`

 - NLOADER.EXE and BINDER.EXE: Turbo C++ 3.0, `tcc NLOADER.CPP` and `tcc BINDER.CPP`. BINDER puts the loader and both engines together into NOTEPAD.EXE.
