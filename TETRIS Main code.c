#include <stdio.h>
#include <conio.h>	 // Added for _kbhit() (non-blocking key check) and getch() 
#include <stdlib.h>	 // Added for system(), rand(), and srand() 
#include <time.h>	 // Added for time() and difftime() timer functions 
#include <windows.h> // Added for Sleep(), COORD, and console cursor functions 


#define ROWS 20
#define COLUMNS 10
#define BOMB_PRICE 300
#define TBOMB_PRICE 500

// Windows console colour codes (0-15). Background colour = code * 16
#define BLACK 0
#define GREY 7
#define GREEN 10
#define CYAN 11
#define RED 12
#define MAGENTA 13
#define YELLOW 14
#define WHITE 15

#define P1_COLOR CYAN	   // Player 1 text and board border
#define P2_COLOR MAGENTA   // Player 2 text and board border


int board[2][ROWS][COLUMNS]; // 3D array: [player 0/1][row][column] storing locked blocks
int board_color[2][ROWS][COLUMNS]; // Colour of each locked block (same layout as board)
int cur[2][4][4];			 //  3D array: [player 0/1][4][4] current falling piece grid
int ptype[2];				 //  Current shape index (0 to 4) for each player
int next_piece[2][4][4];	 //  Upcoming 4x4 piece grid for each player
int next_ptype[2];			 //  Upcoming shape index (0 to 4) for each player
int px[2];					 //  Current column (x) of top-left of falling piece
int py[2];					 //  Current row (y) of top-left of falling piece
int playerScore[2] = {0, 0}; //  Score for Player 0 and Player 1, starting at 0
int dead[2] = {0, 0};		 //  1 if player topped out, 0 if still alive
int gameover = 0;			 //  1 when game ends due to top-out, 0 otherwise


int high_score = 0;		 //  Tracks highest score achieved across matches
int difficulty = 1;		 //  Score multiplier factor (default 1)
time_t start_time = 0;	 //  Stores start timestamp of current timer
int time_limit = 0;		 //  Total allowed match time in seconds
int two_player_mode = 0; // 0 for 1-player mode, 1 for 2-player mode
int quit_game = 0;		 // 1 if player presses Q to quit current match
int active_player = 0;	 //  Tracks which player (0 or 1) is earning/using points
int sudden_death = 0;	 // 1 during 60-second tiebreaker round in 2-player mode


int playerBlocks[2] = {10, 10}; //  Block counter for each player used in shop/power-ups
int slowPlayer[2] = {0, 0};		// 1 if player is slowed down by Time Bomb
int stopPoints[2] = {0, 0};		// 1 if player cannot earn points due to Time Bomb



int shapes[5][4][4] = {
	// 5 Tetris shapes stored inside 4x4 grids (1 = block, 0 = empty)
	{{0, 0, 0, 0}, // I piece (straight line)
	 {1, 1, 1, 1},
	 {0, 0, 0, 0},
	 {0, 0, 0, 0}},
	{{0, 1, 1, 0}, // O piece (2x2 square)
	 {0, 1, 1, 0},
	 {0, 0, 0, 0},
	 {0, 0, 0, 0}},
	{{0, 1, 0, 0}, //  L piece
	 {0, 1, 1, 1},
	 {0, 0, 0, 0},
	 {0, 0, 0, 0}},
	{{0, 1, 1, 0}, // S piece
	 {1, 1, 0, 0},
	 {0, 0, 0, 0},
	 {0, 0, 0, 0}},
	{{0, 1, 0, 0}, // T piece
	 {1, 1, 1, 0},
	 {0, 0, 0, 0},
	 {0, 0, 0, 0}}};

char shape_names[5] = {'I', 'O', 'L', 'S', 'T'}; //  Character array for display names */
int shape_colors[5] = {CYAN, YELLOW, RED, GREEN, MAGENTA}; // Colour of each shape, same order as shape_names



int collides(int p, int nx, int ny);		// Checks if piece at (nx, ny) hits wall/blocks
void init_next_piece(int p);				// Generates next random shape for player p
void newpiece(int p);						// Spawns next piece at top for player p
void moveleft(int p);						// Moves player p's piece 1 column left
void moveright(int p);						// Moves player p's piece 1 column right
void movedown(int p);						// Moves piece down 1 row or locks it
void rotatepiece(int p);					// Rotates player p's piece 90 deg clockwise
void lockpiece(int p);						// Copies active piece onto board array
void clearlines(int p);						// Clears full rows and shifts upper rows down
int filled(int p, int r, int c);			// Returns 1 if cell (r, c) has a block
void gotoxy(int x, int y);					// Moves console cursor to column x, row y
void hide_cursor(int visible);				// Shows (1) or hides (0) blinking cursor
void draw(void);							// Draws score bar, next piece, and boards
void controls(int ch);						// Handles keyboard input for movement/shop
void start_timer(int minutes);				// Starts countdown timer in minutes
void start_timer_seconds(int seconds);		// Starts countdown timer in seconds
int time_left(void);						// Returns remaining seconds in current timer
void add_lines(int lines, int level);		// Adds points based on cleared line count
int choose_time_menu(void);					// Lets user choose match length in minutes
void reduceBlocks(int player);				// Reduces opponent's block count randomly
void apply_powerup(int player, int choice); // Applies Bomb (1) or Time Bomb (2) effect
void showShop(int player);					// Displays power-up shop for selected player
void showScores(void);						// Prints current scores and block counts
void clearEffects(void);					// Resets slow and score-stop effects
void handle_simultaneous_keys(void);        // Prototype for polling both players keys in one frame
void setcolor(int color);					// Sets colour of all text printed after it
void print_color(int color, const char *text); // Prints text in a colour, then goes back to grey
int cell_color(int p, int r, int c);		// Returns the colour of the block at cell (r, c)
void draw_cell(int p, int r, int c);		// Draws one coloured (or empty) board cell
void draw_status(int left);					// Draws the coloured score/time bar under the board


int collides(int p, int nx, int ny) // Function header for collision check
{									// Start of collides body
	int i, j, r, c;					// Loop counters and board coordinates
	for (i = 0; i < 4; i++)			// Loop through 4 rows of current piece
	{
		for (j = 0; j < 4; j++) // Loop through 4 columns of current piece
		{
			if (cur[p][i][j] == 1)						// Check only filled cells of the piece
			{											// Start filled-cell check
				r = ny + i;								// Target board row coordinate
				c = nx + j;								// Target board column coordinate
				if (c < 0 || c >= COLUMNS || r >= ROWS) // Check left, right, bottom walls
				{										// Start wall hit check
					return 1;							// Collision detected with boundary
				} // End wall hit check
				
				if (r >= 0 && board[p][r][c] == 1) // Check if inside board and hitting block
				{								   // Start existing-block check
					return 1;					   // Collision detected with locked block
				} // End existing-block check
			} // End filled-cell check
		}
	}
	return 0; // No collision found; position is valid
} 


void init_next_piece(int p)									   // Picks a random upcoming piece for player p
{															   // Start of init_next_piece
	int i, j;												   // Grid row and column loop indices
	next_ptype[p] = rand() % 5;								   // Random shape index from 0 to 4
	for (i = 0; i < 4; i++)									   // Loop over 4 rows
	{														   // Start row loop
		for (j = 0; j < 4; j++)								   // Loop over 4 columns
		{													   // Start column loop
			next_piece[p][i][j] = shapes[next_ptype[p]][i][j]; // Copy shape into preview grid
		} 
	} 
} 


void newpiece(int p)							// Spawns a new piece at top of board
{											
	int i, j;									// Grid row and column loop indices
	ptype[p] = next_ptype[p];					// Promote upcoming shape to active shape
	for (i = 0; i < 4; i++)						// Loop over 4 rows
	{											
		for (j = 0; j < 4; j++)					// Loop over 4 columns
		{										
			cur[p][i][j] = next_piece[p][i][j]; // Copy preview grid into active piece
		} // End column loop
	} // End row loop
	init_next_piece(p);					// Generate a new upcoming piece for next turn
	px[p] = 3;							// Start piece near horizontal center (col 3)
	py[p] = 0;							// Start piece at top row (row 0)
	if (collides(p, px[p], py[p]) == 1) // Check if new piece immediately collides
	{									// Start top-out check
		dead[p] = 1;					// Mark player p as dead
		gameover = 1;					// Trigger game over state
	} // End top-out check
} 


void moveleft(int p)						// Moves active piece left by 1 column
{	
	if (collides(p, px[p] - 1, py[p]) == 0) // Only move left if no collision occurs
	{										// Start valid-move block
		px[p]--;							// Decrement x coordinate by 1
	} // End valid-move block
}


void moveright(int p)						// Moves active piece right by 1 column
{	
	if (collides(p, px[p] + 1, py[p]) == 0) // Only move right if no collision occurs
	{										// Start valid-move block
		px[p]++;							// Increment x coordinate by 1
	} // End valid-move block
}


void movedown(int p)						// Moves active piece down or locks it
{											
	if (collides(p, px[p], py[p] + 1) == 0) // Check if space directly below is free
	{										// Start downward-move block
		py[p]++;							// Move piece down by 1 row
	} // End downward-move block
	
	else			  // Piece cannot move further down
	{				  // Start lock block
		lockpiece(p); // Lock piece onto board and check lines
	} // End lock block
} 


void rotatepiece(int p) // Rotates 4x4 piece 90 degrees clockwise
{						
	int old[4][4];		// Backup copy of current 4x4 piece
	int i, j;			// Loop indices for 4x4 grid
	if (ptype[p] == 1)	// Shape 1 is O (square); rotation changes nothing
	{					// Start square skip
		return;			// Exit early for O piece
	} // End square skip
	
	for (i = 0; i < 4; i++)			  // Copy current piece into old[][]
	{								  // Start backup row loop
		for (j = 0; j < 4; j++)		  // Loop over columns for backup
		{							  // Start backup column loop
			old[i][j] = cur[p][i][j]; // Save cell (i, j)
		} // End backup column loop
	} // End backup row loop
	
	for (i = 0; i < 4; i++)				  // Rotate matrix 90 degrees clockwise
	{									  // Start rotation row loop
		for (j = 0; j < 4; j++)			  // Loop over columns for rotation
		{								  // Start rotation column loop
			cur[p][j][3 - i] = old[i][j]; // Formula for 90-degree clockwise rotation
		} // End rotation column loop
	} // End rotation row loop
	
	if (collides(p, px[p], py[p]) == 1)	  // Check if rotated shape overlaps wall/blocks
	{									  // Start invalid-rotation check
		for (i = 0; i < 4; i++)			  // Restore original piece from old[][]
		{								  // Start restore row loop
			for (j = 0; j < 4; j++)		  // Loop over columns for restore
			{							  // Start restore column loop
				cur[p][i][j] = old[i][j]; // Revert cell (i, j)
			} // End restore column loop
		} // End restore row loop
	} // End invalid-rotation check
}


void lockpiece(int p) // Permanently places active piece onto board
{
	int i, j, r, c;			// Loop variables and board row/column
	for (i = 0; i < 4; i++) // Loop over 4 rows of active piece
	{
		for (j = 0; j < 4; j++) // Loop over 4 columns of active piece
		{
			if (cur[p][i][j] == 1)								 // Only transfer occupied piece blocks
			{													 // Start occupied-block check
				r = py[p] + i;									 // Convert piece row to board row
				c = px[p] + j;									 // Convert piece col to board col
				if (r >= 0 && r < ROWS && c >= 0 && c < COLUMNS) // Ensure inside valid board
				{												 // Start bounds check
					board[p][r][c] = 1;							 // Store locked block on board
					board_color[p][r][c] = shape_colors[ptype[p]]; // Remember its colour after it locks
				} // End boards check
			} // End occupied-block check
		} 
	} 
	clearlines(p); // Check and clear any completed horizontal lines
	newpiece(p);   // Spawn the next piece for player p
}


void clearlines(int p)									// Removes full rows and shifts upper rows down
{														
	int r, c, shift_r, shift_c, full, linescleared = 0; // Loop and line-count variables
	for (r = ROWS - 1; r >= 0; r--)						// Scan rows from bottom (19) up to top (0)
	{													// Start row scan
		full = 1;										// Assume row r is full until proven empty
		for (c = 0; c < COLUMNS; c++)					// Check every column in row r
		{												// Start column scan
			if (board[p][r][c] == 0)					// If any cell in row r is empty
			{											// Start empty-cell check
				full = 0;								// Mark row r as not full
				break;									// Stop checking remaining columns in row r
			} // End empty-cell check */
		} // End column scan */
	
		if (full == 1)															 // If all columns in row r had blocks
		{																		 // Start full-row clear
			for (shift_r = r; shift_r > 0; shift_r--)							 // Shift rows above down by 1
			{																	 // Start shift loop
				for (shift_c = 0; shift_c < COLUMNS; shift_c++)					 // Copy each cell down
				{																 // Start shift column loop
					board[p][shift_r][shift_c] = board[p][shift_r - 1][shift_c]; // Move row down
					board_color[p][shift_r][shift_c] = board_color[p][shift_r - 1][shift_c]; // Move colours down too
				} // End shift column loop
			} // End shift loop
			for (shift_c = 0; shift_c < COLUMNS; shift_c++) // Clear top row (row 0)
			{												// Start top-row clear loop
				board[p][0][shift_c] = 0;					// Set top row cell to 0
			} // End top-row clear loop
			linescleared++; // Increment count of lines cleared this turn
			r++;			// Re-check same row index after shifting down
		} // End full-row clear
	}
	
	if (linescleared > 0)			// Award points if at least 1 line cleared
	{								// Start scoring block
		active_player = p;			// Set active player to whoever cleared lines
		add_lines(linescleared, 1); // Add score for cleared lines at level 1
	}
}

void gotoxy(int x, int y)											  // Places console cursor at (x, y)
{																	  // Start of gotoxy
	COORD coord;													  // Windows struct holding X and Y coordinates
	coord.X = (SHORT)x;												  // Set horizontal coordinate
	coord.Y = (SHORT)y;												  // Set vertical coordinate
	SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord); // Move cursor
}


void hide_cursor(int visible)									  // Toggles visibility of blinking cursor
{																  // Start of hide_cursor
	CONSOLE_CURSOR_INFO info;									  // Windows struct for cursor size and visibility
	info.dwSize = 10;											  // Cursor thickness percentage
	info.bVisible = visible ? TRUE : FALSE;						  // Set TRUE to show or FALSE to hide
	SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info); // Apply cursor setting
}


int filled(int p, int r, int c) // Checks if board cell (r, c) is occupied
{
	int i = r - py[p];		 // Relative row inside 4x4 active piece
	int j = c - px[p];		 // Relative col inside 4x4 active piece
	if (board[p][r][c] != 0) // Check if already locked on board
	{						 // Start locked-block check
		return 1;			 // Cell is filled by locked block
	}
	
	if (i >= 0 && i < 4 && j >= 0 && j < 4 && cur[p][i][j] == 1) // Check falling piece
	{
		return 1; // Cell is filled by active piece
	}
	return 0; // Cell is empty
}


void setcolor(int color) // Sets console text colour (text + background * 16)
{
	static int current = -1; // Last colour used
	if (color != current)	 // Skip if already this colour (keeps drawing fast)
	{
		fflush(stdout); // Print anything still waiting in the old colour first
		SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), (WORD)color);
		current = color;
	}
}


void print_color(int color, const char *text) // Prints text in one colour
{
	setcolor(color);	// Switch to the wanted colour
	printf("%s", text); // Print the text
	setcolor(GREY);		// Go back to normal colour
}


int cell_color(int p, int r, int c) // Finds the colour of a filled cell
{
	if (board[p][r][c] != 0) // Locked block keeps the colour it landed with
	{
		return board_color[p][r][c];
	}
	return shape_colors[ptype[p]]; // Otherwise it is part of the falling piece
}


void draw_cell(int p, int r, int c) // Draws one cell (2 characters wide)
{
	if (filled(p, r, c))
	{
		setcolor(cell_color(p, r, c) * 16 + BLACK); // Coloured background, black dots
		printf("::");
	}

	else
	{
		setcolor(GREY); // Normal black background
		printf("  ");
	}
}


void draw(void) // Renders game board
{
	int r, c;			 // Row and column loop counters
	gotoxy(0, 0);		 // Return cursor to top-left instead of cls
	if (two_player_mode) // Draw side-by-side boards for 2 players
	{
		setcolor(P1_COLOR);
		printf("              P1 Score: %-6d     ", playerScore[0]); // P1 score
		setcolor(P2_COLOR);
		printf("          P2 Score: %-6d          \n", playerScore[1]); // P2 score

		setcolor(P1_COLOR);
		printf("              P1 Next: ");
		setcolor(shape_colors[next_ptype[0]]); // Show next shape in its own colour
		printf("%c (%d)", shape_names[next_ptype[0]], next_ptype[0]); // P1 next shape info
		setcolor(P2_COLOR);
		printf("                 P2 Next: ");
		setcolor(shape_colors[next_ptype[1]]);
		printf("%c (%d)            \n", shape_names[next_ptype[1]], next_ptype[1]); // P2 next shape info

		for (r = 0; r < ROWS; r++) // Loop over all 20 board rows
		{						   // Start board row draw
			setcolor(P1_COLOR);
			printf("              |");	  // Left border of Player 1 board
			for (c = 0; c < COLUMNS; c++) // Loop over 10 columns of Player 1
			{							  // Start P1 column loop
				draw_cell(0, r, c);		  // Print coloured block or 2 spaces
			} // End P1 column loop
			setcolor(P1_COLOR);
			printf("|      "); // Right border of P1
			setcolor(P2_COLOR);
			printf("|");				  // Left border of P2
			for (c = 0; c < COLUMNS; c++) // Loop over 10 columns of Player 2
			{							  // Start P2 column loop
				draw_cell(1, r, c);		  // Print coloured block or 2 spaces
			} // End P2 column loop
			setcolor(P2_COLOR);
			printf("|          \n"); // Right border of P2 plus trailing spaces
		} // End P2 row loop
		setcolor(P1_COLOR);
		printf("              +--------------------+      "); // P1 bottom border
		setcolor(P2_COLOR);
		printf("+--------------------+          \n"); // P2 bottom border
		setcolor(YELLOW);
		printf("                               B: Shop   Q/q: Quit                          \n"); // 2P shortcuts
	}
	
	else // Draw single centered board for 1 player
	{	 // Start 1-player draw
		setcolor(P1_COLOR);
		printf("                           P1 Score: %-6d                               \n", // P1 score line
			   playerScore[0]);																 // Pass Player 1 score
		printf("                           Next Shape: ");									 // Next piece line
		setcolor(shape_colors[next_ptype[0]]);												 // Show next shape in its own colour
		printf("%c (%d)                            \n",
			   shape_names[next_ptype[0]], next_ptype[0]); // Pass next piece char & index
		for (r = 0; r < ROWS; r++)						   // Loop over all 20 board rows
		{												   // Start 1P row loop
			setcolor(P1_COLOR);
			printf("                           |"); // Left wall of board
			for (c = 0; c < COLUMNS; c++)			// Loop over 10 columns
			{										// Start 1P column loop
				draw_cell(0, r, c);					// Draw coloured or empty cell
			} // End P1 column loop */
			setcolor(P1_COLOR);
			printf("|                              \n"); // Right wall plus padding
		} // End P1 row loop
		printf("                           +--------------------+                               \n");
		setcolor(YELLOW);
		printf("                                  Q/q: Quit                                       \n");
	}
	setcolor(GREY); // Back to normal colour
}


void draw_status(int left) // Draws the score/time bar under the board
{
	int mins = left / 60;					 // Minutes portion of clock
	int secs = left % 60;					 // Seconds portion of clock
	int time_color = left <= 10 ? RED : GREEN; // Clock turns red in the last 10 seconds

	if (sudden_death) // Show Sudden Death status bar
	{
		print_color(RED, "               [SUDDEN DEATH] ");
		setcolor(YELLOW);
		printf("High: %-6d", high_score);
		print_color(GREY, " | ");
		setcolor(time_color);
		printf("Time: %02d:%02d          \n", mins, secs);
	}

	else if (two_player_mode) // Display both P1 and P2 scores on status bar
	{
		setcolor(P1_COLOR);
		printf("               P1: %-6d", playerScore[0]);
		print_color(GREY, " | ");
		setcolor(P2_COLOR);
		printf("P2: %-6d", playerScore[1]);
		print_color(GREY, " | ");
		setcolor(YELLOW);
		printf("High: %-6d", high_score);
		print_color(GREY, " | ");
		setcolor(time_color);
		printf("Time: %02d:%02d     \n", mins, secs);
	}

	else // Show standard score and timer bar
	{
		setcolor(P1_COLOR);
		printf("                  Score: %-7d", playerScore[0]);
		print_color(GREY, " | ");
		setcolor(YELLOW);
		printf("High: %-7d", high_score);
		print_color(GREY, " | ");
		setcolor(time_color);
		printf("Time: %02d:%02d          \n", mins, secs);
	}
	setcolor(GREY); // Back to normal colour
}


void controls(int ch) // Processes a pressed key character
{
	if (ch == 'q' || ch == 'Q') // Check if user wants to quit match
	{
		quit_game = 1; // Set quit flag to exit match loop
	}
	
	else if ((ch == 'b' || ch == 'B') && two_player_mode)
	{
		int shop_player = 0; // Stores user choice of which player shop to open
		time_t shop_start = time(NULL); // Save time when entering shop to pause match clock 
		hide_cursor(1);		 // Show cursor while reading menu input
		system("cls");		 // Clear screen for clean shop menu
		showScores();		 // Display current scores and block counts
		print_color(P1_COLOR, "\n1. Player 1 Shop");
		print_color(P2_COLOR, "\n2. Player 2 Shop");
		print_color(RED, "\n3. Back");
		print_color(YELLOW, "\nENTER YOUR CHOICE (1-4): ");
		if (scanf("%d", &shop_player) == 1)
		{
			if (shop_player == 1)
			{
				showShop(0); // Player index 0
				Sleep(1500); // Keep the result message on screen for 1.5 seconds
			} // End P1 shop
			
			else if (shop_player == 2) // Open shop for Player 2
			{						 
				showShop(1);		   // Player index 1
				Sleep(1500);		   // Keep the result message on screen for 1.5 seconds
			} // End P2 shop
		}
		
		else						  // Handle non-numeric input
		{							  // Start invalid input block
			while (getchar() != '\n') // Flush bad characters until newline
			{						  // Empty loop body
			}
		} // End invalid input block
		start_time += (time_t)difftime(time(NULL), shop_start); // Shift start_time forward by shop duration 
		system("cls");	// use to clear screen
		hide_cursor(0); // Hide cursor again for gameplay
	}
	
	else if (ch == 'a' || ch == 'A') // Player 1 move left
	{							
		moveleft(0);				 // Move P1 piece left
	}
	
	else if (ch == 'd' || ch == 'D') // Player 1 move right
	{								
		moveright(0);				 // Move P1 piece right
	}
	
	else if (ch == 'w' || ch == 'W') // Player 1 rotate piece
	{								 
		rotatepiece(0);				 // Rotate P1 piece clockwise
	}
	
	else if (ch == 's' || ch == 'S') // Player 1 soft drop (move down)
	{								
		movedown(0);				 // Move P1 piece down 1 step
	}
	
	else if (ch == 'e' || ch == 'E')			   // Player 1 hard drop
	{											  
		while (collides(0, px[0], py[0] + 1) == 0) // Drop until just above collision
		{										   
			py[0]++;							   // Advance row downward
		}
		lockpiece(0); // Lock piece immediately at bottom
	}
	else if (two_player_mode)
	{								
		if (ch == 'j' || ch == 'J') // Player 2 move left
		{							
			moveleft(1);			// Move P2 piece left
		}
		
		else if (ch == 'l' || ch == 'L') // Player 2 move right
		{								 
			moveright(1);				 // Move P2 piece right
		}
		
		else if (ch == 'i' || ch == 'I') // Player 2 rotate piece
		{								
			rotatepiece(1);				 // Rotate P2 piece clockwise
		}
		
		else if (ch == 'k' || ch == 'K') // Player 2 soft drop
		{								 
			movedown(1);				 // Move P2 piece down 1 step
		}
		
		else if (ch == 'o' || ch == 'O')			   // Player 2 hard drop
		{											   
			while (collides(1, px[1], py[1] + 1) == 0) // Drop until just above collision
			{										   
				py[1]++;							   // Advance P2 row downward
			}
			lockpiece(1);
		}
	}
}


// Checks independent key states so P1 and P2 can move/rotate/drop together
void handle_simultaneous_keys(void)
{
	static int prev_w = 0, prev_e = 0, prev_i = 0, prev_o = 0; // Track tap state for rotation and hard drop 
	int now_w = (GetAsyncKeyState('W') & 0x8000) != 0;         // Check P1 rotate key 
	int now_e = (GetAsyncKeyState('E') & 0x8000) != 0;         // Check P1 hard-drop key 
	int now_i = (GetAsyncKeyState('I') & 0x8000) != 0;         // Check P2 rotate key 
	int now_o = (GetAsyncKeyState('O') & 0x8000) != 0;         // Check P2 hard-drop key 

	if (GetAsyncKeyState('A') & 0x8000) // P1 left 
		moveleft(0);
	
	if (GetAsyncKeyState('D') & 0x8000) // P1 right 
		moveright(0);
	
	if (GetAsyncKeyState('S') & 0x8000) // P1 soft drop 
		movedown(0);
	
	if (now_w && !prev_w) // Rotate P1 once per press 
		rotatepiece(0);
	
	if (now_e && !prev_e) // Hard-drop P1 once per press 
	{
		while (collides(0, px[0], py[0] + 1) == 0)
			py[0]++;
		lockpiece(0);
	}

	if (two_player_mode) // Independent P2 keys checked in the same tick 
	{
		if (GetAsyncKeyState('J') & 0x8000) // P2 left
			moveleft(1);
	
		if (GetAsyncKeyState('L') & 0x8000) // P2 right 
			moveright(1);

		if (GetAsyncKeyState('K') & 0x8000) // P2 soft drop 
			movedown(1);
	
		if (now_i && !prev_i) // Rotate P2 once per press 
			rotatepiece(1);
		
		if (now_o && !prev_o) // Hard-drop P2 once per press 
		{
			while (collides(1, px[1], py[1] + 1) == 0)
				py[1]++;
			lockpiece(1);
		}
	}

	prev_w = now_w; // Save previous W state 
	prev_e = now_e; // Save previous E state 
	prev_i = now_i; // Save previous I state 
	prev_o = now_o; // Save previous O state 
}


void start_timer(int minutes)  // Sets match timer from minutes
{							   
	time_limit = minutes * 60; // Convert minutes to seconds
	start_time = time(NULL);   // Record current time as start
}


void start_timer_seconds(int seconds) // Sets match timer directly in seconds
{									 
	time_limit = seconds;			  // Store exact seconds limit
	start_time = time(NULL);		  // Record current time as start
}


int time_left(void)										// Calculates remaining seconds
{													
	int passed = (int)difftime(time(NULL), start_time); // Elapsed seconds since start
	int left = time_limit - passed;						// Remaining seconds
	if (left < 0)										// Prevent negative remaining time
	{													// Start clamp check
		return 0;										// Return 0 when time is up
	}
	return left; // Return remaining seconds
}


void add_lines(int lines, int level) // Updates score for cleared lines
{
	int base = 0;						// Base points before multipliers
	if (stopPoints[active_player] == 1) // Block scoring if Time Bomb hit player
	{									// Start stop-points check
		return;							// Exit without adding points
	}
	
	if (lines == 1)
	{
		base = 100;
	}
	
	else if (lines == 2) // Double line clear
	{				
		base = 300;		 // 300 base points
	}
	
	else if (lines == 3) // Triple line clear
	{					
		base = 500;		 // 500 base points
	}
	
	else if (lines == 4) // Tetris (4 lines) clear
	{					
		base = 800;		 // 800 base points
	}
	
	if (base > 0)													   // Apply multiplier if valid line count
	{																  
		playerScore[active_player] += base * (level + 1) * difficulty; // Add score
		
		if (playerScore[active_player] > high_score)				   // Update record high score
		{															   // Start new high score block
			high_score = playerScore[active_player];				   // Save new high score
		}
	}
}


int choose_time_menu(void)
{
	int choice = 0;
	int custom_mins = 0; // Custom minutes entered by user
	print_color(YELLOW, "\n--- SELECT GAME TIME ---\n");
	print_color(CYAN, "1. 1 Minute\n");
	print_color(CYAN, "2. 2 Minutes\n");
	print_color(CYAN, "3. 3 Minutes\n");
	print_color(CYAN, "4. Custom Minutes\n");
	print_color(YELLOW, "Enter choice (1-4): ");
	if (scanf("%d", &choice) != 1) // Validate integer input
	{							   
		while (getchar() != '\n')  // Clear invalid characters from buffer
		{
		}
		return 2; // Default to 2 minutes 
	}
	
	if (choice == 1)
	{
		return 1; // Return 1 minute 
	}
	
	if (choice == 2)
	{
		return 2; // Return 2 minutes
	}
	
	if (choice == 3)
	{
		return 3; // Return 3 minutes
	}
	
	if (choice == 4)																 // Custom minutes selected
	{																				
		print_color(YELLOW, "Enter minutes (1-30): ");											 // Ask for custom range
		if (scanf("%d", &custom_mins) == 1 && custom_mins >= 1 && custom_mins <= 30) // Validate
		{																		
			return custom_mins;														 // Return chosen custom minutes
		} // End valid custom minutes */
		while (getchar() != '\n') // Flush bad input if out of range
		{
		}
	}
	return 2; // Fallback default of 2 minutes
}


void reduceBlocks(int player)				// Reduces target player's block count
{										
	int target = (rand() % 5) + 1; // Pick 1 to 5 blocks to remove from opponent board
    int removed = 0; // Count how many actual board blocks were cleared 
    int r, c; // Row and column indices for scanning opponent board 
    for (r = ROWS - 1; r >= 0 && removed < target; r--) // Scan from bottom row up
        {
			for (c = 0; c < COLUMNS && removed < target; c++) // Scan columns left to right
        	{
				if (board[player][r][c] == 1) // Find a locked block on opponent board 
            {
                board[player][r][c] = 0; // Clear the locked block on opponent board 
                removed++; // Increment cleared block count
            }
        }
    }
	
	if (playerBlocks[player] >= removed) // Keep playerBlocks counter in sync
    {
        playerBlocks[player] -= removed;  
    }
	
	else
    {
        playerBlocks[player] = 0;
    }
	setcolor(GREEN);
	printf("\n%d blocks destroyed on Player %d's board!", removed, player + 1); // Inform user of blocks removed
	setcolor(GREY);
}


void apply_powerup(int player, int choice)
{
	int enemy = 1 - player; // Other player index (0 <-> 1)
	if (choice == 1)		// Bomb power-up selected
	{
		if (playerScore[player] >= BOMB_PRICE) // Check if buyer has enough points
		{									   
			playerScore[player] -= BOMB_PRICE; // Deduct Bomb cost
			reduceBlocks(enemy);			   // Reduce opponent's block counter
			playerScore[player] += 200;
			print_color(GREEN, "\nBomb used! Opponent lost blocks and you got +200 points.\n");
		}
		
		else
		{
			print_color(RED, "\nNot enough points for Bomb!\n");
		}
	}
	
	else if (choice == 2)						// Time Bomb power-up selected
	{											
		if (playerScore[player] >= TBOMB_PRICE) // Check if buyer has enough points
		{								
			playerScore[player] -= TBOMB_PRICE; // Deduct Time Bomb cost
			slowPlayer[enemy] = 1;				// Slow opponent's gravity speed
			stopPoints[enemy] = 1;				// Prevent opponent from scoring
			print_color(GREEN, "\nTime Bomb used! Opponent is slowed and cannot earn points.\n");
		}
		
		else
		{
			print_color(RED, "\nNot enough points for Time Bomb!\n");
		} // End insufficient points
	} // End Time Bomb logic
}


void showShop(int player) // power up shop for both players
{
	int option;
	setcolor(player == 0 ? P1_COLOR : P2_COLOR);
	printf("\n------ PLAYER %d SHOP ------\n", player + 1);
	setcolor(GREY);
	setcolor(GREEN);
	printf("Your Points: %d\n", playerScore[player]);
	setcolor(GREY);
	print_color(RED, "\n1. Bomb");
	setcolor(YELLOW);
	printf("\n   Price: %d points", BOMB_PRICE);
	setcolor(GREY);
	printf("\n   Removes opponent blocks"); // effect description
	printf("\n   Gives 200 bonus points");
	print_color(MAGENTA, "\n2. Time Bomb");
	setcolor(YELLOW);
	printf("\n   Price: %d points", TBOMB_PRICE);
	setcolor(GREY);
	printf("\n   Slows opponent"); // effect description
	printf("\n   Stops opponent scoring");
	print_color(CYAN, "\n3. Exit Shop");
	print_color(YELLOW, "\n\nChoose a power-up: ");
	if (scanf("%d", &option) != 1) // Validate integer input
	{							   
		while (getchar() != '\n')  // Clear invalid characters
		{						   // Empty loop body
		}
		print_color(RED, "\nInvalid option!\n"); // Inform user
		return;						   // Return to caller
	} // End invalid input handling
	
	if (option == 1 || option == 2)	   // Valid power-up selection
	{								   
		apply_powerup(player, option); // Apply chosen power-up
	} // End power-up call
	
	else if (option == 3)			   // User chose to exit shop
	{								   
		print_color(CYAN, "\nLeaving shop...\n"); // Exit message
	} // End exit block
	
	else							   // Any other number
	{								   // Start out-of-range block
		print_color(RED, "\nInvalid option!\n"); // Error message
	} // End out-of-range block
} 


void showScores(void)									// Displays scores and block counts
{														
	setcolor(P1_COLOR);
	printf("\nPlayer 1 Score: %d", playerScore[0]);		// Print Player 1 score
	setcolor(GREY);
	setcolor(P2_COLOR);
	printf("\nPlayer 2 Score: %d", playerScore[1]);		// Print Player 2 score
	setcolor(GREY);
	setcolor(P1_COLOR);
	printf("\nPlayer 1 Blocks: %d", playerBlocks[0]);	// Print Player 1 blocks
	setcolor(GREY);
	setcolor(P2_COLOR);
	printf("\nPlayer 2 Blocks: %d\n", playerBlocks[1]); // Print Player 2 blocks
	setcolor(GREY);
}

void clearEffects(void) // Clears active slow and no-score flags
{						
	slowPlayer[0] = 0;	// Reset Player 1 slow flag
	slowPlayer[1] = 0;	// Reset Player 2 slow flag
	stopPoints[0] = 0;	// Reset Player 1 stop-points flag
	stopPoints[1] = 0;	// Reset Player 2 stop-points flag
}

// ------------------- END OF FUNCTIONS -----------------

// ---------------- START OF MAIN FUNCTIONS -------------

int main(void)
{
	int main_menu;
	srand((unsigned int)time(NULL));
	printf("\n\n");
	print_color(WHITE, "               W E L C O M E   T O\n\n");
	print_color(RED, "      _____ _____ _____ ____  ___ ____  \n");
	print_color(YELLOW, "     |_   _| ____|_   _|  _ \\|_ _/ ___| \n");
	print_color(GREEN, "       | | |  _|   | | | |_) || |\\___ \\ \n");
	print_color(CYAN, "       | | | |___  | | |  _ < | | ___) |\n");
	print_color(MAGENTA, "       |_| |_____| |_| |_| \\_\\___|____/ \n\n");
	print_color(YELLOW, "         T W O   P L A Y E R   B A T T L E\n\n");
	printf("      ");

	do
	{
		print_color(GREEN, "\n1. START GAME \n");
		print_color(CYAN, "2. TWO PLAYER (1 VS 1)\n");
		print_color(MAGENTA, "3. HOW TO PLAY\n");
		print_color(RED, "4. EXIT\n");
		print_color(YELLOW, "\nENTER YOUR CHOICE (1-4): ");
		if (scanf("%d", &main_menu) != 1) // Check if input is an integer
		{								  
			while (getchar() != '\n')	  // Discard invalid input characters
			{							  // Empty loop body
			}
			print_color(RED, "\nInvalid choice! Enter 1-4.\n"); // Error message
			continue;								  // Jump back to next menu iteration
		}

		switch (main_menu)
		{
		case 1:										   // Start single-player match
		case 2:										   // Start two-player match
		{											   // Start match setup block
			int p, r, c, tick = 0;					   // Loop counters and gravity tick counter
			int selected_minutes = choose_time_menu(); // Get match duration in minutes
			two_player_mode = (main_menu == 2);		   // Set 2P mode if choice 2 picked
			gameover = 0;							   // Reset gameover flag
			quit_game = 0;							   // Reset quit flag
			sudden_death = 0;						   // Reset sudden death flag
			clearEffects();							   // Clear any leftover status effects

			for (p = 0; p < 2; p++)				  // Initialize state for both players
			{									  // Start player init loop
				dead[p] = 0;					  // Mark player alive
				playerScore[p] = 0;				  // Reset player score to 0
				playerBlocks[p] = 10;			  // Reset player block count to 10
				for (r = 0; r < ROWS; r++)		  // Loop through all board rows
				{								  // Start board row reset
					for (c = 0; c < COLUMNS; c++) // Loop through all board columns
					{							  // Start board col reset
						board[p][r][c] = 0;		  // Clear board cell to empty
					} // End board col reset
				} // End board row reset
				init_next_piece(p); // Prepare first upcoming piece
			}

			newpiece(0);		 // Spawn first active piece for Player 1
			if (two_player_mode) // Spawn piece for Player 2 in 2P mode
			{					 // Start P2 initial piece
				newpiece(1);	 // Spawn first piece for Player 2
			}

			start_timer(selected_minutes); // Start countdown timer
			system("cls");				   // clear screen
			hide_cursor(0);				   // Hide cursor for smooth display

			while (1)											   // Outer match loop (handles sudden death)
			{													   // Start outer match loop
				while (!gameover && !quit_game && time_left() > 0) // Active round loop
				{												   // Start active round loop
					int left = time_left();						   // Remaining seconds in round

					draw();			   // Redraw boards and piece previews
					draw_status(left); // Draw coloured score and timer bar
					fflush(stdout); // Flush output buffer immediately

					handle_simultaneous_keys(); // Read P1 and P2 movement/rotation/drop together 
					while (_kbhit())            // Drain shop (B) and quit (Q) keys without blocking 
					{
						int ch = getch();
						if (ch == 'b' || ch == 'B' || ch == 'q' || ch == 'Q')
							controls(ch);
					}

					Sleep(50); // Short 50ms pause so loop runs continuously
					tick++;	   // Advance tick counter for automatic gravity

					if (tick % (slowPlayer[0] ? 16 : 10) == 0) // Drop P1 piece automatically
					{										   // Start P1 automatic fall
						movedown(0);						   // Move P1 piece down 1 row
					} // End P1 automatic fall
					
					if (two_player_mode && tick % (slowPlayer[1] ? 16 : 10) == 0) // Drop P2 piece automatically
					{															  // Start P2 automatic fall
						movedown(1);											  // Move P2 piece down 1 row
					} // End P2 automatic fall
				} // End active round loop

				if (two_player_mode && !gameover && !quit_game && !sudden_death && playerScore[0] == playerScore[1]) // Tie at end of 2P match
				{																									 // Start sudden death trigger
					sudden_death = 1;																				 // Enable sudden death mode
					tick = 0;																						 // Reset tick counter for new round
					clearEffects();																					 // Clear power-up effects for tiebreaker
					start_timer_seconds(60);																		 // Start 60-second sudden death clock
					system("cls");																					 // Refresh screen for sudden death
					continue;																						 // Run sudden death round
				}
				break;
			}

			hide_cursor(1);										// Restore cursor after match ends
			system("cls");										// Clear board for game-over summary
			print_color(RED, "GAME OVER\n");								// Game over banner
			setcolor(P1_COLOR);
			printf("Player 1 Score: %d\n", playerScore[0]);		// Final P1 score
			setcolor(GREY);
			
			if (two_player_mode)								// Show P2 score and winner in 2P mode
			{													// Start 2P summary
				setcolor(P2_COLOR);
				printf("Player 2 Score: %d\n", playerScore[1]); // Final P2 score
				setcolor(GREY);
				
				if (playerScore[0] > playerScore[1])			// Player 1 has higher score
				{												// Start P1 win block
					print_color(GREEN, "Winner: Player 1!\n");				// Announce Player 1 win
				} // End P1 win block
				
				else if (playerScore[1] > playerScore[0]) // Player 2 has higher score
				{										  // Start P2 win block
					print_color(GREEN, "Winner: Player 2!\n");		  // Announce Player 2 win
				} // End P2 win block
				
				else						   // Scores are equal
				{							   // Start draw block
					print_color(YELLOW, "Result: Draw!\n"); // Announce tie/draw
				} // End draw block
			} // End 2P summary
			print_color(YELLOW, "\nPress Any Key To Return To Main-menu\n");
			getch();
			break;
		}

		case 3:
			print_color(P1_COLOR, "FOR PLAYER 1:\n");
			print_color(WHITE, "\nPress \"S\" to Speed up The Shape \t\t\t\t Press \"E\" for Shape to Fall All At Once\n");
			print_color(WHITE, "Press \"A Or D\" to Change The Direction of Shape\n");
			print_color(WHITE, "Press \"W\" to Rotate The Shape\n");
			print_color(P2_COLOR, "\nFOR PLAYER 2:\n");
			print_color(WHITE, "\nPress \"K\" to Speed up The Shape \t\t\t\t Press \"O\" for Shape to Fall All At Once\n");
			print_color(WHITE, "Press \"J Or L\" to Change The Direction of Shape\n");
			print_color(WHITE, "Press \"I\" to Rotate The Shape\n");
			print_color(YELLOW, "\nPress Any Key To Return To Main-menu\n");
			getch();
			break;

		case 4:
			system("cls"); // used to clear screen
			printf("\n\n");
			print_color(RED, "      _____ _  _   _   _  _ _  __   __   _____  _   _ \n");
			print_color(YELLOW, "       | | | || | /_\\ | \\| | |/ /   \\ \\ / / _ \\| | | |\n");
			print_color(GREEN, "       | | | __ |/ _ \\| .` | ' <     \\ V / (_) | |_| |\n");
			print_color(CYAN, "       |_| |_||_/_/ \\_\\_|\\_|_|\\_\\     |_| \\___/ \\___/ \n\n");
			print_color(WHITE, "             ====== FOR PLAYING OUR TETRIS ======       :)            \n");
			print_color(RED, " >> TETRIS V2 WILL RETURN IN SEMESTER 2 WITH MORE FEATURES <<  :D                    \n");
			break;

		default:
			print_color(RED, "\nInvalid choice! Enter 1-4.\n");
			break;
		}
	} while (main_menu != 4);
	return 0;
}
