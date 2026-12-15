# **CIRCUIT CASCADE**

### Connect the source to the battery. TRIGGER CASCADE!

Circuit Cascade is a C++ console-based puzzle game in which players rotate and swap wire tiles to create electrical connections between a power source and batteries. The objective is to activate batteries, earn points, and reach the target score before running out of moves.

## 🎮 Game Features

- **8×8 Game Grid:** Play on an 8×8 board filled with different wire tiles.
- **Three Levels:** Choose between First Spark, Twin Cells, and Power Grid.
- **Different Wire Types:** Straight wires, corner wires, T-junctions, and cross connections.
- **Rotate Tiles:** Change the direction of wire connections.
- **Swap Tiles:** Exchange the positions of two tiles to build a circuit.
- **Hint System:** Get suggestions when you are stuck.
- **Cascade Scoring:** Activate batteries to trigger additional stages and increase your score multiplier.
- **Move Limit:** Complete each level using the available moves.
- **High Scores:** Save and view the top five scores.

## 🧩 How to Play

1. Select **Play** from the main menu.
2. Enter your player name.
3. Select one of the three available levels.
4. Examine the 8×8 grid and identify possible electrical connections.
5. Rotate or swap tiles to connect the source to the batteries.
6. Activate batteries to earn points and trigger cascades.
7. Reach the target score before running out of moves.

## 🎯 Controls

| Command | Description |
|---|---|
| `R row col` | Rotate a tile at the specified position. |
| `S row col dir` | Swap a tile with its neighbouring tile in the specified direction. |
| `H` | Get a hint. |
| `HELP` | Display the game instructions. |
| `Q` | Quit the current game. |

**Direction shortcuts:**
- `U` = Up
- `R` = Right
- `D` = Down
- `L` = Left

## ⚡ Levels

| Level | Name | Moves | Target Score | Hints |
|---|---|---:|---:|---:|
| 1 | First Spark | 25 | 400 | 3 |
| 2 | Twin Cells | 22 | 1000 | 3 |
| 3 | Power Grid | 20 | 1800 | 2 |

## 🏆 Scoring System

- Each powered wire tile earns **10 points** multiplied by the current cascade multiplier.
- Each activated battery earns **100 points**.
- The cascade multiplier increases with each stage, up to **×3**.
- Completing a level gives an additional **10 points for every remaining move**.

## 💻 Technologies Used

- **Programming Language:** C++
- **Libraries:** iostream, fstream, iomanip, string, cstring, ctime, cstdlib, and cctype.
- **Concepts Used:**
  - Two-dimensional arrays
  - Functions
  - Loops and conditional statements
  - Strings and character arrays
  - File handling
  - Input validation
  - Random number generation
  - Queue-based traversal for circuit connections

## 🚀 How to Run

1. Download or clone this repository.
2. Open the project in **Microsoft Visual Studio**.
3. Create or open the C++ source file.
4. Build the project.
5. Run the program through the console.

The game uses `highscores.txt` to store high-score information. The file is read when the game starts and updated when a qualifying score is achieved.

## 👨‍💻 Project Purpose

Circuit Cascade was developed as a programming project to demonstrate the practical use of fundamental C++ concepts. It combines arrays, file handling, functions, input validation, and problem-solving in an interactive puzzle game.

**Connect the wires, power the batteries, and trigger the cascade!**
