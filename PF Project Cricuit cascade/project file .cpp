#define _CRT_SECURE_NO_WARNINGS 
#include<iostream>
#include<fstream>
#include<iomanip>
#include<string>
#include<cstring>
#include<ctime>
#include<cstdlib>
#include<cctype>
using namespace std;
// ---------- Board ----------
const int ROWS = 8;
const int COLS = 8;
const int CELLS = ROWS * COLS;          // 64

// ---------- Tile types ----------
const int STRAIGHT = 0;
const int CORNER = 1;
const int TEE = 2;                 // T-junction
const int CROSS = 3;
const int SOURCE = 4;                 // fixed
const int BATTERY = 5;                 // fixed
const int TILE_TYPES = 6;
const char TILE_CODE[TILE_TYPES] = { 'I', 'L', 'T', 'X', 'S', 'B' };

// ---------- Directions ----------
const int DIRS = 4;
const int UP = 0, RIGHT = 1, DOWN = 2, LEFT = 3;
const int ROW_STEP[DIRS] = { -1, 0, 1, 0 };
const int COL_STEP[DIRS] = { 0, 1, 0, -1 };
const char DIR_LETTER[DIRS] = { 'U', 'R', 'D', 'L' };

// Open sides of each tile at rotation 0, in the order UP, RIGHT, DOWN, LEFT.
// A tile with rotation rot is open toward dir when BASE_OPEN[type][(dir - rot + 4) % 4] is true.
const bool BASE_OPEN[TILE_TYPES][DIRS] = {
    { true,  false, true,  false },   // STRAIGHT (rotation 0 = vertical)
    { true,  true,  false, false },   // CORNER   (rotation 0 = up and right)
    { true,  true,  true,  false },   // TEE      (rotation 0 = closed on the left)
    { true,  true,  true,  true  },   // CROSS
    { true,  true,  true,  true  },   // SOURCE
    { true,  true,  true,  true  }    // BATTERY
};

// ---------- Random tiles: chance out of 100 for STRAIGHT, CORNER, TEE, CROSS ----------
const int GEN_WEIGHT[4] = { 30, 35, 25, 10 };

// ---------- Rules ----------
const int MAX_STAGES = 10;         // at most 10 cascade stages after one move
const int MAX_MULTIPLIER = 3;          // stage multiplier: 1, 2, then 3 at most
const int POINTS_PER_TILE = 10;
const int POINTS_BATTERY = 100;
const int BONUS_PER_MOVE = 10;         // victory bonus for each move left
const int START_TRIES = 500;        // attempts to build a start board with no circuit

// ---------- Levels ----------
const int LEVELS = 3;
const char LEVEL_NAME[LEVELS][20] = { "First Spark", "Twin Cells", "Power Grid" };
const int LEVEL_MOVES[LEVELS] = { 25, 22, 20 };
const int LEVEL_TARGET[LEVELS] = { 400, 1000, 1800 };
const int LEVEL_HINTS[LEVELS] = { 3, 3, 2 };
// '?' = random tile, 'S' = source, 'B' = battery
const char LEVEL_LAYOUT[LEVELS][ROWS][COLS + 1] = {
    { "????????", "????????", "????????", "S??????B", "????????", "????????", "????????", "????????" },
    { "???????B", "????????", "????????", "????????", "S???????", "????????", "????????", "???????B" },
    { "B??????B", "????????", "????????", "???S????", "????????", "????????", "????????", "???B????" }
};

// ---------- High scores ----------
const int MAX_SCORES = 5;
const int NAME_SIZE = 21;              // 20 characters + '\0'

// ---------- Text input ----------
const int LINE_SIZE = 200;
const int MAX_TOKENS = 6;
const int TOKEN_SIZE = 20;

// ---------- Test boards (for testing only) ----------
// Set DEV_TEST to 1, 2, 3 or 4 to start every level with test board V1 to V4
// instead of random tiles. Set it back to 0 before you submit.
// Each cell is 2 characters: the tile code, then its rotation (0 to 3).
const int DEV_TEST = 0;
const char TEST_BOARD[4][ROWS][2 * COLS + 1] = {
    { // V1
        "I0I2I2L1T0T1L3X2",
        "T3L2I0L3L3L1T1L1",
        "I1L1I2T1L3X2T2L3",
        "S0I1I1I0I1I1I1B0",
        "L1L1T2X3L2X3L1L2",
        "T0L0I0I0L1T0X1L1",
        "I0L0I2L1L0I0I0I0",
        "L2I1X1T0L0L1I0L0" },
    { // V2
        "I0I2I2L1T0T1L3X2",
        "T3L2I0L3L3L1T1L1",
        "I1L1I2I1L3X2T2L3",
        "S0I1I1I0I1I1I1B0",
        "L1L1T2X3L2X3L1L2",
        "T0L0I0I0L1T0X1L1",
        "I0L0I2L1L0I0I0I0",
        "L2I1X1T0L0L1I0L0" },
    { // V3
        "L3T3L3L3I1L3B0L1",
        "I3X3T1X3L1I2I0X3",
        "I3X3L0I1L3I1I0L3",
        "S0I1I1I0I1I1T2T3",
        "I3T1T3L0L1T2I0X1",
        "I1L0T3L2T0I1I0I0",
        "I1L2L1T0I2I3I0X1",
        "T1T1I0T3L2I0B0L1" },
    { // V4
        "T0L3T0I3L2T1I3B0",
        "L2I3I2L3L2L1T2T2",
        "I3X1L3I0L1I2T2X1",
        "L3L3I2L1I3L0I3L0",
        "S0I1L1T1I0L1I2L3",
        "L1T2I0I2L2I1X1L2",
        "L3I1L3L2L0L3L1L3",
        "T1X2T3T3I1L3L1L2" }
};

int main()
{
    int cname = 0, menu = 0, level = 0, row = 0, cols = 0, poweredbatteries = 0, poweredtiles = 0;
    string name;
    bool special = false;
    string command, quit, commandupper, quitupper;
    string dirword, dirupper, actionmessage = "";
    int dirIndex, row2, col2, temp;
    bool same;
    bool validmove = false;
    bool hintmessage = false;
    char hsName[MAX_SCORES][NAME_SIZE];
    int hsScore[MAX_SCORES];
    int hsLevel[MAX_SCORES];
    int hsCount = 0;
    int pos = 0;

    // ===== LOAD HIGH SCORES FROM FILE =====
    ifstream inFile("highscores.txt");
    if (inFile)   // if the file is missing, we just keep the empty table
    {
        char tName[MAX_SCORES][NAME_SIZE];   // temporary arrays: all or nothing
        int tScore[MAX_SCORES];
        int tLevel[MAX_SCORES];
        int n = 0;
        bool bad = false;

        inFile >> n;
        if (inFile.fail() || n < 0 || n > MAX_SCORES)
        {
            bad = true;
        }
        else
        {
            inFile.ignore(1000, '\n');       // skip the rest of the count line
        }

        for (int i = 0; i < n && !bad; i++)
        {
            inFile.getline(tName[i], NAME_SIZE);
            if (inFile.fail())
            {
                bad = true;
            }
            else
            {
                int len = (int)strlen(tName[i]);
                int letters = 0;

                if (len < 1)
                {
                    bad = true;
                }
                for (int k = 0; k < len; k++)
                {
                    char ch = tName[i][k];
                    if (isalpha((unsigned char)ch))
                    {
                        letters++;
                    }
                    else if (!isdigit((unsigned char)ch) && ch != ' ')
                    {
                        bad = true;
                    }
                }
                if (letters < 1)
                {
                    bad = true;
                }
            }

            if (!bad)
            {
                inFile >> tScore[i] >> tLevel[i];
                if (inFile.fail() || tScore[i] < 0 || tLevel[i] < 1 || tLevel[i] > LEVELS)
                {
                    bad = true;
                }
                else
                {
                    inFile.ignore(1000, '\n');
                }
            }
        }

        if (bad)
        {
            cout << "Warning: highscores.txt is damaged. Starting with an empty high-score table." << endl;
        }
        else
        {
            // everything was good, so now fill the real table one by one
            for (int i = 0; i < n; i++)
            {
                // DUPLICATE 1 of 2: insert a score into the table
                pos = hsCount;
                for (int k = 0; k < hsCount; k++)
                {
                    if (tScore[i] > hsScore[k])    // after equal scores, so only ">"
                    {
                        pos = k;
                        break;
                    }
                }
                if (pos < MAX_SCORES)
                {
                    int last = hsCount;
                    if (last == MAX_SCORES)
                    {
                        last = MAX_SCORES - 1;
                    }
                    for (int k = last; k > pos; k--)
                    {
                        strcpy(hsName[k], hsName[k - 1]);
                        hsScore[k] = hsScore[k - 1];
                        hsLevel[k] = hsLevel[k - 1];
                    }
                    strcpy(hsName[pos], tName[i]);
                    hsScore[pos] = tScore[i];
                    hsLevel[pos] = tLevel[i];
                    if (hsCount < MAX_SCORES)
                    {
                        hsCount++;
                    }
                }
            }
        }
        inFile.close();
    }

    cout << "=======================================================" << endl;
    cout << "    \033[1;33mC I R C U I T    C A S C A D E\033[0m" << endl;
    cout << "    Connect the source to the battery. TRIGGER CASCADE" << endl;
    cout << "=======================================================" << endl;

    cout << "Enter your name:";
    getline(cin, name);

    // Check the initially entered name
    for (int i = 0; i < (int)name.length(); i++)
    {
        if ((name[i] >= 97 && name[i] <= 122) ||
            (name[i] >= 65 && name[i] <= 90))
        {
            cname++; // to make sure it consist of one character
        }

        if (!((name[i] >= 97 && name[i] <= 122) ||
            (name[i] >= 65 && name[i] <= 90) ||
            (name[i] >= 48 && name[i] <= 57) ||
            name[i] == ' '))
        {
            special = true;
        }
    }

    while (name.length() < 1 || name.length() > 20 || cname < 1 || special == true)
    {
        cname = 0;
        special = false;

        cout << "Invalid name. Use 1 to 20 letters, digits or spaces, with at least one letter." << endl;
        cout << "Enter your name:";
        getline(cin, name);

        for (int i = 0; i < (int)name.length(); i++)
        {
            if ((name[i] >= 97 && name[i] <= 122) ||
                (name[i] >= 65 && name[i] <= 90))
            {
                cname++;
            }

            if (!((name[i] >= 97 && name[i] <= 122) ||
                (name[i] >= 65 && name[i] <= 90) ||
                (name[i] >= 48 && name[i] <= 57) ||
                name[i] == ' '))
            {
                special = true;
            }
        }
    }

    for (int i = 0; i < (int)name.length(); i++)
    {
        if (name[i] == ' ' && i == 0)
        {
            name.erase(i, 1);
            i--;
        }
        else
        {
            break;
        }
    }

    for (int i = (int)name.length() - 1; i >= 0; i--)
    {
        if (name[i] == ' ' && i == (int)name.length() - 1)
        {
            name.erase(i, 1);
        }
        else
        {
            break;
        }
    }

    cout << "Welcome, " << name << "!" << endl;

    do    //----menu-----
    {
    start:
        cout << "MAIN MENU" << endl;
        cout << "1  Play a level" << endl;
        cout << "2  How to play" << endl;
        cout << "3  High scores" << endl;
        cout << "0  Exit" << endl;
        cout << "Choice:";
        cin >> menu;
        while (cin.fail() || menu < 0 || menu > 3)
        {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "Invalid. Enter a number from (0 to 3):";
            cin >> menu;
        }

        if (menu == 2)
        {
            cout << "HOW TO PLAY\n"
                << "The board is an 8 x 8 grid of wire tiles. Energy leaves the source S and\n"
                << "flows along wires. Two tiles connect only when both have an arm on the shared side.\n"
                << "Rotate or swap tiles to build a path from S to a battery B.\n\n"

                << "When a battery is powered you complete a CIRCUIT:\n"
                << "    - every powered wire tile is removed and replaced by a new random tile;\n"
                << "    - points = tiles x 10 x stage multiplier + 100 for each powered battery;\n"
                << "    - if the new tiles form another circuit, it is a CASCADE: the next stage\n"
                << "      scores again with a bigger multiplier (x2, then x3 at most), up to 10 stages.\n\n"

                << "Each rotate or swap uses one move. Hints and help are free.\n"
                << "Reach the target score before your moves run out to win the level.\n"
                << "Moves you have left give a bonus of 10 points each.\n\n"

                << "COMMANDS (capital or small letters both work)\n"
                << "R row col          Rotate a tile a quarter turn clockwise. Example: R 4 2\n"
                << "S row col dir      Swap a tile with its neighbour U, D, L or R. Example: S 4 2 R\n"
                << "H                  Hint: suggests a good move (limited, does not use a move)\n"
                << "HELP               Show this list\n"
                << "Q                  Quit the level (asks to confirm)\n\n"

                << "SYMBOLS\n"
                << "S = source (energy starts here)     B = battery (connect it to score)\n"
                << "| and - = straight wire   + = corner, T-junction or cross   * = powered wire\n"
                << "Yellow = powered. White = connected, no power. Red arm = powered but leads nowhere.\n"
                << "Two tiles connect only when BOTH have an arm on the side they share.\n";
        }
        if (menu == 3)
        {
            cout << "HIGH SCORES" << endl;
            if (hsCount == 0)
            {
                cout << "No levels completed yet." << endl;
            }
            else
            {
                for (int i = 0; i < hsCount; i++)
                {
                    cout << i + 1 << ". " << hsName[i] << "   "
                        << hsScore[i] << "   level " << hsLevel[i] << endl;
                }
            }
        }
        if (menu == 0)
        {
            return 0;
        }


    } while (menu == 2 || menu == 3);

    if (menu == 1)
    {
        cout << "CHOOSE A LEVEL\n"
            << "  1  First Spark   moves 25   target  400   hints 3\n"
            << "  2  Twin Cells    moves 22   target 1000   hints 3\n"
            << "  3  Power Grid    moves 20   target 1800   hints 2\n"
            << "  0  Back\n";

        cout << "Choice:";
        cin >> level;

        while (cin.fail() || level < 0 || level > 3)
        {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "Invalid.Enter a number from (0 to 3):";
            cin >> level;
        }

        if (level == 0)
        {
            goto start;
        }
    }

    // ---------- COMMON GAMEPLAY FOR ALL LEVELS ----------

    if (level >= 1 && level <= LEVELS)
    {
        int grid[ROWS][COLS] = { 0 };
        int rot[ROWS][COLS];              // rotation of every tile, 0 to 3
        bool powered[ROWS][COLS];         // true if energy flows through the tile
        int pick, total;
        const int PERCENT = 100;

        // These values are selected according to the chosen level
        int move = LEVEL_MOVES[level - 1];
        int totalmove = LEVEL_MOVES[level - 1];
        int totalscore = LEVEL_TARGET[level - 1];
        int score = 0;
        int hint = LEVEL_HINTS[level - 1];
        int multiplier = 0, stage = 0, stagescore = 0, bonus = 0;

        srand((unsigned)time(0));         // different random tiles every run
        bool startHasCircuit = true;
        for (int tries = 0; tries < START_TRIES && startHasCircuit; tries++)
        {
            // ----- fill the board: grid holds the tile type of every cell -----
            // The selected level decides where the source and batteries are placed
            for (int i = 0; i < ROWS; i++)
            {
                for (int j = 0; j < COLS; j++)
                {
                    powered[i][j] = false;
                    rot[i][j] = 0;

                    if (LEVEL_LAYOUT[level - 1][i][j] == 'S')
                    {
                        grid[i][j] = SOURCE;
                    }
                    else if (LEVEL_LAYOUT[level - 1][i][j] == 'B')
                    {
                        grid[i][j] = BATTERY;
                    }
                    else
                    {
                        pick = rand() % PERCENT;
                        total = GEN_WEIGHT[0];
                        grid[i][j] = STRAIGHT;

                        while (pick >= total && grid[i][j] < CROSS)
                        {
                            grid[i][j]++;
                            total = total + GEN_WEIGHT[grid[i][j]];
                        }

                        if (grid[i][j] != CROSS)
                        {
                            rot[i][j] = rand() % DIRS;
                        }
                    }
                }
            }

            // ----- find the powered tiles of the start board, so the first screen is coloured -----
            {
                int sourceRow = 0, sourceCol = 0;
                for (int i = 0; i < ROWS; i++)
                {
                    for (int j = 0; j < COLS; j++)
                    {
                        if (grid[i][j] == SOURCE)
                        {
                            sourceRow = i;
                            sourceCol = j;
                        }
                    }
                }

                int queueRow[CELLS];
                int queueCol[CELLS];
                int front = 0, rear = 0;

                powered[sourceRow][sourceCol] = true;
                queueRow[rear] = sourceRow;
                queueCol[rear] = sourceCol;
                rear++;

                while (front < rear)
                {
                    int currentRow = queueRow[front];
                    int currentCol = queueCol[front];
                    front++;

                    for (int d = 0; d < DIRS; d++)
                    {
                        int nr = currentRow + ROW_STEP[d];
                        int nc = currentCol + COL_STEP[d];

                        if (nr >= 0 && nr < ROWS && nc >= 0 && nc < COLS)
                        {
                            bool currentOpen = BASE_OPEN[grid[currentRow][currentCol]][(d - rot[currentRow][currentCol] + DIRS) % DIRS];
                            bool neighbourOpen = BASE_OPEN[grid[nr][nc]][((d + 2) % DIRS - rot[nr][nc] + DIRS) % DIRS];

                            if (currentOpen && neighbourOpen && !powered[nr][nc])
                            {
                                powered[nr][nc] = true;
                                queueRow[rear] = nr;
                                queueCol[rear] = nc;
                                rear++;
                            }
                        }
                    }
                }
            }
            // does the new board already have a powered battery?
            startHasCircuit = false;
            for (int i = 0; i < ROWS; i++)
            {
                for (int j = 0; j < COLS; j++)
                {
                    if (powered[i][j] && grid[i][j] == BATTERY)
                    {
                        startHasCircuit = true;
                    }
                }
            }
        }

        do {
            for (int i = 0; i < 55; i++)
            {
                cout << "=";
            }

            cout << endl << "Level " << level << ": " << LEVEL_NAME[level - 1]
                << "           Player :" << name << endl;

            cout << "Moves left: " << move << "/" << totalmove
                << "     score :" << "\033[93m" << score << "/" << totalscore << "\033[0m"
                << " Hints :" << hint << endl;

            for (int i = 0; i < 55; i++)
            {
                cout << "=";
            }
            cout << endl;

            // ----- column numbers above the board -----
            cout << endl << "    ";
            for (int j = 0; j < COLS; j++)
            {
                cout << "\033[96m" << "  " << j + 1 << "  " << "\033[0m";
            }
            cout << endl;

            // ----- the board: every row is drawn with 3 text lines -----
            for (int i = 0; i < ROWS; i++)
            {
                for (int k = 0; k < 3; k++)
                {
                    if (k == 1)
                    {
                        cout << "\033[96m" << setw(3) << i + 1 << " " << "\033[0m";
                    }
                    else
                    {
                        cout << "    ";
                    }

                    for (int j = 0; j < COLS; j++)
                    {
                        // which sides of this tile are open
                        bool up = BASE_OPEN[grid[i][j]][(UP - rot[i][j] + DIRS) % DIRS];
                        bool right = BASE_OPEN[grid[i][j]][(RIGHT - rot[i][j] + DIRS) % DIRS];
                        bool down = BASE_OPEN[grid[i][j]][(DOWN - rot[i][j] + DIRS) % DIRS];
                        bool left = BASE_OPEN[grid[i][j]][(LEFT - rot[i][j] + DIRS) % DIRS];

                        // the colour of every arm of this tile
                        bool isOpen[DIRS] = { up, right, down, left };
                        string armColour[DIRS];
                        for (int d = 0; d < DIRS; d++)
                        {
                            bool connected = false;                  // does the neighbour also have an arm on the shared side?
                            int nr = i + ROW_STEP[d];
                            int nc = j + COL_STEP[d];
                            if (isOpen[d] && nr >= 0 && nr < ROWS && nc >= 0 && nc < COLS)
                            {
                                connected = BASE_OPEN[grid[nr][nc]][((d + 2) % DIRS - rot[nr][nc] + DIRS) % DIRS];
                            }

                            if (powered[i][j] && connected)
                            {
                                armColour[d] = "\033[93m";           // yellow: energy flows through this arm
                            }
                            else if (powered[i][j] && grid[i][j] != SOURCE && grid[i][j] != BATTERY)
                            {
                                armColour[d] = "\033[91m";           // red: powered wire, but this side leads nowhere
                            }
                            else if (connected)
                            {
                                armColour[d] = "\033[97m";           // white: connects, but no energy flows
                            }
                            else
                            {
                                armColour[d] = "\033[90m";           // grey: an open side that does not connect
                            }
                        }

                        // the symbol in the middle of the tile, and its colour
                        char centre;
                        string centreColour = "\033[97m";            // white by default (unpowered wire)

                        if (grid[i][j] == SOURCE)
                        {
                            centre = 'S';
                            centreColour = "\033[1;97;45m";          // white letter on purple
                        }
                        else if (grid[i][j] == BATTERY)
                        {
                            centre = 'B';
                            if (powered[i][j])
                            {
                                centreColour = "\033[30;42m";        // green when powered
                            }
                            else
                            {
                                centreColour = "\033[90;46m";        // blue when not powered
                            }
                        }
                        else if (powered[i][j])
                        {
                            centre = '*';
                            centreColour = "\033[93m";               // yellow: powered wire
                        }
                        else if (grid[i][j] == STRAIGHT)
                        {
                            if (rot[i][j] % 2 == 0)
                            {
                                centre = '|';
                            }
                            else
                            {
                                centre = '-';
                            }
                        }
                        else
                        {
                            centre = '+';
                        }

                        // the 5 characters of this text line, each arm in its own colour
                        if (k == 0)
                        {
                            cout << "  " << armColour[UP] << (up ? '|' : ' ') << "\033[0m" << "  ";
                        }
                        else if (k == 1)
                        {
                            cout << armColour[LEFT] << (left ? "--" : "  ") << "\033[0m";
                            cout << centreColour << centre << "\033[0m";
                            cout << armColour[RIGHT] << (right ? "--" : "  ") << "\033[0m";
                        }
                        else
                        {
                            cout << "  " << armColour[DOWN] << (down ? '|' : ' ') << "\033[0m" << "  ";
                        }
                    }

                    if (k == 1)
                    {
                        cout << "\033[96m" << " " << i + 1 << "\033[0m";
                    }
                    cout << endl;
                }
            }

            // ----- column numbers below the board -----
            cout << "    ";
            for (int j = 0; j < COLS; j++)
            {
                cout << "\033[96m" << "  " << j + 1 << "  " << "\033[0m";
            }
            cout << endl;

            if (actionmessage != "")
            {
                if (hintmessage)
                {
                    cout << "\033[94m" << actionmessage << "\033[0m" << endl;      // hint messages are blue
                }
                else
                {
                    cout << actionmessage << endl;
                }
                actionmessage = "";
                hintmessage = false;
            }
            else
            {
                cout << " OK. Build a path from S to a battery B." << endl;
            }

            cout << " Commands: R row col | S row col U/D/L/R | H = hint | HELP | Q = quit" << endl << ">";

            // Reset validmove for every new player turn
            validmove = false;

            cin >> command;
            commandupper = "";

            for (int i = 0; i < (int)command.length(); i++)
            {
                commandupper = commandupper + (char)toupper(command[i]);
            }

            if (commandupper == "ROTATE")
            {
                commandupper = "R";
            }
            if (commandupper == "QUIT")
            {
                commandupper = "Q";
            }
            if (commandupper == "SWAP")
            {
                commandupper = "S";
            }
            if (commandupper == "HINT")
            {
                commandupper = "H";
            }

            if (commandupper == "R")
            {
                cin >> row >> cols;

                if (cin.fail())
                {
                    cin.clear();
                    cin.ignore(1000, '\n');
                    actionmessage = "Usage: R row col    Example(R 4 2)";
                }
                else if (row < 1 || row > ROWS || cols < 1 || cols > COLS)
                {
                    actionmessage = "Row and column must be 1 to 8.";
                }
                else if (grid[row - 1][cols - 1] == SOURCE || grid[row - 1][cols - 1] == BATTERY)
                {
                    actionmessage = "That tile is fixed and cannot be rotated.";
                }
                else if (grid[row - 1][cols - 1] == CROSS)
                {
                    actionmessage = "A cross looks the same in every direction, so rotating it does nothing.";
                }
                else
                {
                    rot[row - 1][cols - 1] = (rot[row - 1][cols - 1] + 1) % DIRS;
                    move = move - 1;
                    validmove = true;

                    actionmessage = "OK. Rotated the tile at row " + to_string(row)
                        + " and column " + to_string(cols) + ".";
                }
            }
            else if (commandupper == "S")
            {
                cin >> row >> cols >> dirword;

                if (cin.fail())
                {
                    cin.clear();
                    cin.ignore(1000, '\n');
                    actionmessage = "Usage: S row col U/D/L/R";
                }
                else
                {
                    cin.ignore(1000, '\n');
                    dirupper = "";

                    for (int i = 0; i < (int)dirword.length(); i++)
                    {
                        dirupper = dirupper + (char)toupper(dirword[i]);
                    }

                    if (dirupper == "UP")
                    {
                        dirupper = "U";
                    }
                    if (dirupper == "RIGHT")
                    {
                        dirupper = "R";
                    }
                    if (dirupper == "DOWN")
                    {
                        dirupper = "D";
                    }
                    if (dirupper == "LEFT")
                    {
                        dirupper = "L";
                    }

                    dirIndex = -1;

                    for (int i = 0; i < DIRS; i++)
                    {
                        if (dirupper.length() == 1 && dirupper[0] == DIR_LETTER[i])
                        {
                            dirIndex = i;
                        }
                    }

                    if (dirIndex == -1)
                    {
                        actionmessage = "Usage: S row col U/D/L/R";
                    }
                    else
                    {
                        row2 = row + ROW_STEP[dirIndex];
                        col2 = cols + COL_STEP[dirIndex];

                        if (row < 1 || row > ROWS || cols < 1 || cols > COLS ||
                            row2 < 1 || row2 > ROWS || col2 < 1 || col2 > COLS)
                        {
                            actionmessage = "Both tiles must be on the board.";
                        }
                        else if (grid[row - 1][cols - 1] == SOURCE ||
                            grid[row - 1][cols - 1] == BATTERY ||
                            grid[row2 - 1][col2 - 1] == SOURCE ||
                            grid[row2 - 1][col2 - 1] == BATTERY)
                        {
                            actionmessage = "Fixed tiles (S and B) cannot be swapped.";
                        }
                        else
                        {
                            // identical = all four open sides are equal
                            same = true;

                            for (int i = 0; i < DIRS; i++)
                            {
                                if (BASE_OPEN[grid[row - 1][cols - 1]]
                                    [(i - rot[row - 1][cols - 1] + DIRS) % DIRS] !=
                                    BASE_OPEN[grid[row2 - 1][col2 - 1]]
                                    [(i - rot[row2 - 1][col2 - 1] + DIRS) % DIRS])
                                {
                                    same = false;
                                }
                            }

                            if (same)
                            {
                                actionmessage = "The two tiles are identical, so swapping them does nothing.";
                            }
                            else
                            {
                                temp = grid[row - 1][cols - 1];
                                grid[row - 1][cols - 1] = grid[row2 - 1][col2 - 1];
                                grid[row2 - 1][col2 - 1] = temp;

                                temp = rot[row - 1][cols - 1];
                                rot[row - 1][cols - 1] = rot[row2 - 1][col2 - 1];
                                rot[row2 - 1][col2 - 1] = temp;

                                move = move - 1;
                                validmove = true;

                                actionmessage = "OK. Swapped row " + to_string(row)
                                    + ", column " + to_string(cols)
                                    + " with its neighbour " + DIR_LETTER[dirIndex] + ".";
                            }
                        }
                    }
                }
            }
            else if (commandupper == "H")
            {
                hintmessage = true;

                if (hint <= 0)
                {
                    actionmessage = "No hints remaining!";
                }
                else
                {
                    int bestrow = -1;
                    int bestcol = -1;
                    int bestturns = 0;
                    int bestvalue = 0;

                    // Find the source on the current board
                    int sourcerow = -1;
                    int sourcecol = -1;

                    for (int i = 0; i < ROWS; i++)
                    {
                        for (int j = 0; j < COLS; j++)
                        {
                            if (grid[i][j] == SOURCE)
                            {
                                sourcerow = i;
                                sourcecol = j;
                            }
                        }
                    }

                    // Find the current number of powered wires and batteries
                    bool currentpowered[ROWS][COLS] = { false };
                    int currentqueuerow[CELLS];
                    int currentqueuecol[CELLS];
                    int currenthead = 0;
                    int currenttail = 0;

                    if (sourcerow >= 0 && sourcecol >= 0)
                    {
                        currentpowered[sourcerow][sourcecol] = true;
                        currentqueuerow[currenttail] = sourcerow;
                        currentqueuecol[currenttail] = sourcecol;
                        currenttail++;
                    }

                    while (currenthead < currenttail)
                    {
                        int currentrow = currentqueuerow[currenthead];
                        int currentcol = currentqueuecol[currenthead];
                        currenthead++;

                        for (int d = 0; d < DIRS; d++)
                        {
                            int newrow = currentrow + ROW_STEP[d];
                            int newcol = currentcol + COL_STEP[d];

                            if (newrow >= 0 && newrow < ROWS &&
                                newcol >= 0 && newcol < COLS)
                            {
                                bool currentopen =
                                    BASE_OPEN[grid[currentrow][currentcol]]
                                    [(d - rot[currentrow][currentcol] + DIRS) % DIRS];

                                bool neighbouropen =
                                    BASE_OPEN[grid[newrow][newcol]]
                                    [((d + 2) % DIRS - rot[newrow][newcol] + DIRS) % DIRS];

                                if (currentopen && neighbouropen &&
                                    !currentpowered[newrow][newcol])
                                {
                                    currentpowered[newrow][newcol] = true;
                                    currentqueuerow[currenttail] = newrow;
                                    currentqueuecol[currenttail] = newcol;
                                    currenttail++;
                                }
                            }
                        }
                    }

                    int currentwires = 0;
                    int currentbatteries = 0;

                    for (int i = 0; i < ROWS; i++)
                    {
                        for (int j = 0; j < COLS; j++)
                        {
                            if (currentpowered[i][j])
                            {
                                if (grid[i][j] == BATTERY)
                                {
                                    currentbatteries++;
                                }
                                else if (grid[i][j] != SOURCE)
                                {
                                    currentwires++;
                                }
                            }
                        }
                    }

                    int currentvalue = currentbatteries * (CELLS + 1) + currentwires;
                    bestvalue = currentvalue;

                    // Test every possible rotation of every rotatable tile
                    for (int r = 0; r < ROWS; r++)
                    {
                        for (int c = 0; c < COLS; c++)
                        {
                            if (grid[r][c] == SOURCE || grid[r][c] == BATTERY ||
                                grid[r][c] == CROSS)
                            {
                                continue;
                            }

                            int originalrotation = rot[r][c];

                            for (int turns = 1; turns <= 3; turns++)
                            {
                                // Temporarily rotate this tile
                                rot[r][c] = (originalrotation + turns) % DIRS;

                                // Find the powered tiles after this test rotation
                                bool testpowered[ROWS][COLS] = { false };
                                int testqueuerow[CELLS];
                                int testqueuecol[CELLS];
                                int testhead = 0;
                                int testtail = 0;

                                if (sourcerow >= 0 && sourcecol >= 0)
                                {
                                    testpowered[sourcerow][sourcecol] = true;
                                    testqueuerow[testtail] = sourcerow;
                                    testqueuecol[testtail] = sourcecol;
                                    testtail++;
                                }

                                while (testhead < testtail)
                                {
                                    int currentrow = testqueuerow[testhead];
                                    int currentcol = testqueuecol[testhead];
                                    testhead++;

                                    for (int d = 0; d < DIRS; d++)
                                    {
                                        int newrow = currentrow + ROW_STEP[d];
                                        int newcol = currentcol + COL_STEP[d];

                                        if (newrow >= 0 && newrow < ROWS &&
                                            newcol >= 0 && newcol < COLS)
                                        {
                                            bool currentopen =
                                                BASE_OPEN[grid[currentrow][currentcol]]
                                                [(d - rot[currentrow][currentcol] + DIRS) % DIRS];

                                            bool neighbouropen =
                                                BASE_OPEN[grid[newrow][newcol]]
                                                [((d + 2) % DIRS - rot[newrow][newcol] + DIRS) % DIRS];

                                            if (currentopen && neighbouropen &&
                                                !testpowered[newrow][newcol])
                                            {
                                                testpowered[newrow][newcol] = true;
                                                testqueuerow[testtail] = newrow;
                                                testqueuecol[testtail] = newcol;
                                                testtail++;
                                            }
                                        }
                                    }
                                }

                                // Count the powered wires and batteries for this test
                                int testwires = 0;
                                int testbatteries = 0;

                                for (int checkrow = 0; checkrow < ROWS; checkrow++)
                                {
                                    for (int checkcol = 0; checkcol < COLS; checkcol++)
                                    {
                                        if (testpowered[checkrow][checkcol])
                                        {
                                            if (grid[checkrow][checkcol] == BATTERY)
                                            {
                                                testbatteries++;
                                            }
                                            else if (grid[checkrow][checkcol] != SOURCE)
                                            {
                                                testwires++;
                                            }
                                        }
                                    }
                                }

                                int testvalue = testbatteries * (CELLS + 1) + testwires;

                                if (testvalue > bestvalue)
                                {
                                    bestvalue = testvalue;
                                    bestrow = r;
                                    bestcol = c;
                                    bestturns = turns;
                                }
                            }

                            // Restore the tile so asking for a hint does not change the board
                            rot[r][c] = originalrotation;
                        }
                    }

                    if (bestrow == -1)
                    {
                        actionmessage = "No single-tile rotation improves the current connections.";
                    }
                    else
                    {
                        actionmessage = "Hint: rotate row " + to_string(bestrow + 1)
                            + ", column " + to_string(bestcol + 1) + " clockwise "
                            + to_string(bestturns) + " quarter-turn(s).";
                        hint--;
                    }
                }

                // Hints do not use a move or trigger a cascade
                continue;
            }
            else if (commandupper == "HELP")
            {
                cout << "R row col       Rotate a tile clockwise." << endl;
                cout << "S row col dir   Swap a tile with its neighbour (U/D/L/R)." << endl;
                cout << "H               Get a hint (does not use a move)." << endl;
                cout << "HELP            Show this command list." << endl;
                cout << "Q               Quit the level." << endl;
                continue;
            }
            else if (commandupper == "Q")
            {
                cout << " Quit this level? Your score will not be saved. (Y/N): ";
                cin >> quit;
                quitupper = "";

                for (int i = 0; i < (int)quit.length(); i++)
                {
                    quitupper = quitupper + (char)toupper(quit[i]);
                }

                if (quitupper == "Y" || quitupper == "YES")
                {
                    goto start;
                }
                else
                {
                    cout << " OK. Back to the game." << endl;
                }
            }
            else
            {
                cout << "Unknown command. Type HELP for the list." << endl;
                cin.ignore(1000, '\n');
            }

            // Run cascade only if the player made a successful move
            if (validmove == true)
            {
                stage = 0;

                do
                {
                    // Reset all powered values
                    for (int i = 0; i < ROWS; i++)
                    {
                        for (int j = 0; j < COLS; j++)
                        {
                            powered[i][j] = false;
                        }
                    }

                    // Find the source
                    int sourceRow = 0, sourceCol = 0;

                    for (int i = 0; i < ROWS; i++)
                    {
                        for (int j = 0; j < COLS; j++)
                        {
                            if (grid[i][j] == SOURCE)
                            {
                                sourceRow = i;
                                sourceCol = j;
                            }
                        }
                    }

                    // Create the queue
                    int queueRow[CELLS];
                    int queueCol[CELLS];
                    int front = 0, rear = 0;

                    // Power the source
                    powered[sourceRow][sourceCol] = true;

                    // Add source to queue
                    queueRow[rear] = sourceRow;
                    queueCol[rear] = sourceCol;
                    rear++;

                    // Spread electricity
                    while (front < rear)
                    {
                        int currentRow = queueRow[front];
                        int currentCol = queueCol[front];
                        front++;

                        // Check all four directions
                        for (int d = 0; d < DIRS; d++)
                        {
                            int nr = currentRow + ROW_STEP[d];
                            int nc = currentCol + COL_STEP[d];

                            // Check board boundary
                            if (nr >= 0 && nr < ROWS &&
                                nc >= 0 && nc < COLS)
                            {
                                // Check open sides of both tiles
                                bool currentOpen =
                                    BASE_OPEN[grid[currentRow][currentCol]]
                                    [(d - rot[currentRow][currentCol] + DIRS) % DIRS];

                                bool neighbourOpen =
                                    BASE_OPEN[grid[nr][nc]]
                                    [((d + 2) % DIRS - rot[nr][nc] + DIRS) % DIRS];

                                // If connected and not already powered
                                if (currentOpen && neighbourOpen &&
                                    !powered[nr][nc])
                                {
                                    powered[nr][nc] = true;

                                    queueRow[rear] = nr;
                                    queueCol[rear] = nc;
                                    rear++;
                                }
                            }
                        }
                    }

                    poweredbatteries = 0;
                    poweredtiles = 0;

                    for (int i = 0; i < ROWS; i++)
                    {
                        for (int j = 0; j < COLS; j++)
                        {
                            if (powered[i][j] == true)
                            {
                                if (grid[i][j] == BATTERY)
                                {
                                    poweredbatteries++;
                                }
                                else if (grid[i][j] != SOURCE)
                                {
                                    poweredtiles++;
                                }
                            }
                        }
                    }

                    if (poweredbatteries > 0)
                    {
                        stage++;

                        if (stage == 1)
                        {
                            multiplier = 1;
                        }
                        else if (stage == 2)
                        {
                            multiplier = 2;
                        }
                        else
                        {
                            multiplier = MAX_MULTIPLIER;
                        }

                        stagescore = (poweredtiles * POINTS_PER_TILE * multiplier) + (poweredbatteries * POINTS_BATTERY);

                        score += stagescore;

                        cout << "CIRCUIT!  STAGE  " << stage << ":"
                            << poweredtiles << " tiles " << POINTS_PER_TILE
                            << " X" << multiplier << "x "
                            << POINTS_BATTERY << "=" << stagescore
                            << " points" << endl;

                        for (int i = 0; i < ROWS; i++)
                        {
                            // randomise the tile after a powered battery
                            for (int j = 0; j < COLS; j++)
                            {
                                if (powered[i][j] && grid[i][j] != BATTERY &&
                                    grid[i][j] != SOURCE)
                                {
                                    grid[i][j] = STRAIGHT;
                                    rot[i][j] = 0;

                                    pick = rand() % PERCENT;
                                    total = GEN_WEIGHT[0];

                                    while (pick >= total && grid[i][j] < CROSS)
                                    {
                                        grid[i][j]++;
                                        total = total + GEN_WEIGHT[grid[i][j]];
                                    }

                                    if (grid[i][j] != CROSS)
                                    {
                                        rot[i][j] = rand() % DIRS;
                                    }
                                }
                            }
                        }
                    }

                } while (poweredbatteries > 0 && stage < MAX_STAGES &&
                    score < totalscore);

                // Reset all powered values
                for (int i = 0; i < ROWS; i++)
                {
                    for (int j = 0; j < COLS; j++)
                    {
                        powered[i][j] = false;
                    }
                }

                // Find the source again
                int sourceRow = 0, sourceCol = 0;

                for (int i = 0; i < ROWS; i++)
                {
                    for (int j = 0; j < COLS; j++)
                    {
                        if (grid[i][j] == SOURCE)
                        {
                            sourceRow = i;
                            sourceCol = j;
                        }
                    }
                }

                // Create the queue again
                int queueRow[CELLS];
                int queueCol[CELLS];
                int front = 0, rear = 0;

                // Power the source
                powered[sourceRow][sourceCol] = true;

                // Add source to queue
                queueRow[rear] = sourceRow;
                queueCol[rear] = sourceCol;
                rear++;

                // Spread electricity again
                while (front < rear)
                {
                    int currentRow = queueRow[front];
                    int currentCol = queueCol[front];
                    front++;

                    // Check all four directions
                    for (int d = 0; d < DIRS; d++)
                    {
                        int nr = currentRow + ROW_STEP[d];
                        int nc = currentCol + COL_STEP[d];

                        // Check board boundary
                        if (nr >= 0 && nr < ROWS &&
                            nc >= 0 && nc < COLS)
                        {
                            bool currentOpen =
                                BASE_OPEN[grid[currentRow][currentCol]]
                                [(d - rot[currentRow][currentCol] + DIRS) % DIRS];

                            bool neighbourOpen =
                                BASE_OPEN[grid[nr][nc]]
                                [((d + 2) % DIRS - rot[nr][nc] + DIRS) % DIRS];

                            // If connected and not already powered
                            if (currentOpen && neighbourOpen &&
                                !powered[nr][nc])
                            {
                                powered[nr][nc] = true;

                                queueRow[rear] = nr;
                                queueCol[rear] = nc;
                                rear++;
                            }
                        }
                    }
                }
            }

        } while (move > 0 && score < totalscore);
        if (score >= totalscore)
        {
            cout << endl << "***LEVEL COMPLETE***" << endl;

            bonus = move * BONUS_PER_MOVE;
            score = score + bonus;

            cout << "SCORE  " << totalscore << "+" << "bonus " << bonus << "(" << move << "moves left X 10 )=" << score << endl;

            // DUPLICATE 2 of 2: insert a score into the table
            pos = hsCount;
            for (int k = 0; k < hsCount; k++)
            {
                if (score > hsScore[k])
                {
                    pos = k;
                    break;
                }
            }
            if (pos < MAX_SCORES)
            {
                int last = hsCount;
                if (last == MAX_SCORES)
                {
                    last = MAX_SCORES - 1;
                }
                for (int k = last; k > pos; k--)
                {
                    strcpy(hsName[k], hsName[k - 1]);
                    hsScore[k] = hsScore[k - 1];
                    hsLevel[k] = hsLevel[k - 1];
                }
                strcpy(hsName[pos], name.c_str());
                hsScore[pos] = score;
                hsLevel[pos] = level;
                if (hsCount < MAX_SCORES)
                {
                    hsCount++;
                }
                cout << "Your score is in the high-score table!" << endl;
            }

            // ===== SAVE HIGH SCORES TO FILE =====
            ofstream outFile("highscores.txt");
            if (outFile)
            {
                outFile << hsCount << "\n";
                for (int i = 0; i < hsCount; i++)
                {
                    outFile << hsName[i] << "\n" << hsScore[i] << " " << hsLevel[i] << "\n";
                }
                outFile.close();
            }
        }
        else
        {
            cout << endl << "OUT OF MOVES. Final score " << score << " / target " << totalscore << endl;
        }
        actionmessage = "";
        goto start;     // back to the main menu (a lost level is not saved)
    }

    return 0;
}
