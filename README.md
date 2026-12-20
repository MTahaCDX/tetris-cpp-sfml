# Tetris in C++ and SFML

**1stS Project | Air University Islamabad | BS Software Engineering**

We built a falling-block game with two difficulty levels, a piece you can hold in reserve, and a shadow that shows where your next move will land.

<p align="center">
  <img src="docs/menu.png" alt="Game menu with Beginner, Advanced, High Scores, Help and Exit buttons over a star field" width="630">
</p>

## Play a round

Choose a mode with the mouse or press its number on the keyboard. Both modes use a 10 × 20 board. The **Next** panel shows the upcoming piece, and **Hold** lets you save the current one for later. You can hold once per turn.

| Mode | Piece selection | Automatic drop | Line score |
| --- | --- | --- | --- |
| 1 · Beginner | I, O, T, S | Every 0.5 seconds | 1× |
| 2 · Advanced | All seven shapes | Every 0.3 seconds | 2× |

Clearing one, two, three or four rows in a single move earns **100, 300, 500 or 800** base points. A successful manual step down adds one point. The game saves the ten highest scores locally in `highscores.txt`.

### Controls

| Key | Action |
| --- | --- |
| ← / → | Move sideways |
| ↓ | Move down faster |
| ↑ or Space | Rotate clockwise |
| C | Hold or swap a piece |
| P or Esc | Pause or resume |
| M / Q | Return to the menu or quit while paused |
| 3 / 4 | Open high scores or help from the main menu |

## Run on Windows

Use **Visual Studio 2022 or 2026** with the **Desktop development with C++** workload and the Windows SDK.

1. If `SFML-2.6.1` is already beside `Tetris.sln`, skip to step 3.
2. Download [SFML 2.6.1](https://www.sfml-dev.org/download/sfml/2.6.1/) using the **Visual C++ 17 (2022) / 64-bit** link. Extract the folder beside the solution. Check that `SFML-2.6.1/include/SFML/Graphics.hpp` exists and that the same SDK folder contains `bin` and `lib`.
3. Open `Tetris.sln`. Select **Release** and **x64**, then press **Ctrl+F5**. The project copies the required SFML and OpenAL DLLs to the output folder.
4. Press **1** to start a beginner round. Try **C** to hold the first piece and **P** to pause.

The game uses the system Arial font on Windows. The public source runs without music. To use your own music or font, see [optional local assets](assets/README.md).

## How it works

The game logic and SFML drawing code live in [src/main.cpp](src/main.cpp).

- **Movement** — `canMove` tests each occupied cell of a 4 × 4 shape against the board. The landing shadow uses the same check to find the last valid row.
- **Rotation** — `rotate` tries the new orientation in place, then one column to either side if the first position is blocked.
- **Line clearing** — `clearRows` removes a completed row, adds an empty row at the top, and checks the same position again so consecutive rows clear together.

## Credits

**Muhammad Taha Yousaf** ([MTaha-CDX](https://github.com/MTaha-CDX)) and **M. Ali Abbasi**

Built with [SFML](https://www.sfml-dev.org/). This is an independent student project.
