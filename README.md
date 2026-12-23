# Gravity Flip Platformer

A space-themed 2D gravity-reversing platformer game developed in **C using the Raylib graphics library**.

## About the Project

Gravity Flip Platformer is an interactive game where players navigate through challenging levels by reversing gravity. Players must collect all the stars, avoid dangerous spikes, and reach the exit door to complete each level.

The game features three themed worlds with progressively increasing difficulty and a user account system that saves individual player progress.

## Features

- **User Authentication:** Register and log in with individual user accounts.
- **Gravity Flip Mechanic:** Reverse gravity to move between the floor and ceiling.
- **Three Themed Worlds:** Lunar Drift, Solar Surge, and Void Descent.
- **Nine Levels:** Three handcrafted levels in each theme.
- **Collectibles:** Collect stars to earn bonus points and unlock the exit.
- **Obstacles:** Avoid floor spikes, ceiling spikes, and falling outside the screen.
- **Leaderboard:** View player rankings based on cumulative scores.
- **In-game Chat:** Communicate through a shared chat room.
- **Theme Guide:** Explore the different themes through an interactive demo arena.
- **Sound Effects:** Procedurally generated sound effects with adjustable volume.
- **Data Persistence:** Automatically save player accounts, scores, and progress.

## Technologies Used

- C
- Raylib
- Standard C Libraries:
  - `stdio.h`
  - `stdlib.h`
  - `string.h`
  - `math.h`
  - `time.h`

## Controls

| Key | Action |
|---|---|
| Left Arrow | Move left |
| Right Arrow | Move right |
| Space / Up Arrow | Flip gravity |
| Up / Down Arrows | Navigate menus |
| Enter | Select menu options |
| Mouse | Interact with buttons and menus |

## Game Rules

1. Collect all the stars in a level.
2. Reach the glowing exit door after collecting every star.
3. Avoid red spikes and do not fall outside the screen boundaries.
4. Complete all three levels to finish a theme.
5. Unlock the next theme by completing the previous one.

Each death deducts 50 points from the score.

## Data Storage

The game uses binary file handling to store user accounts, scores, progress, and chat messages.

The data is stored locally in a file named `gravdata.dat`, allowing players to resume their progress across sessions.

## Getting Started

### Prerequisites

- A C compiler (such as GCC).
- Raylib graphics library installed and configured.

### Running the Project

1. Clone or download this repository.
2. Make sure Raylib is installed and configured on your system.
3. Compile the C source file using your compiler and the appropriate Raylib linking options.
4. Run the generated executable.

## Project Structure

```text
Gravity-Flip-Platformer/
│
├── src/
│   └── main.c
│
├── screenshots/
│
├── README.md
└── .gitignore
```

## Learning Outcomes

This project demonstrates the practical application of:

- C programming and structured programming.
- Structures, arrays, and functions.
- File handling and data persistence.
- Physics simulation and gravity mechanics.
- Collision detection.
- Event handling and keyboard input.
- Real-time graphics and animation.
- Procedural sound generation.

## Conclusion

Gravity Flip Platformer combines interactive gameplay, physics-based mechanics, graphics, sound, and file handling into a single C application using Raylib. It demonstrates how fundamental programming concepts can be used to develop a complete 2D game.
