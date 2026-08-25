#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <math.h>
#include <threads.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <assert.h>
#include "conio.h"
#include "MyUtils.h"
#include "VTS_table.h"

#define BombField_VERSION_MAJOR 1
#define BombField_VERSION_MINOR 0
#define true 1
#define false 0

// ENUMS
// ----------------------------
typedef enum EGridState {
	WON,
	LOST,
	QUIT,
	NONE
} EGridState;


// STUCTS
// ----------------------------
typedef struct FCell {
	int screen_space_row;
	int screen_space_column;
	int near_bombs;
	int isBomb;
	int isHidden;
} FCell;


typedef struct FGrid {
	
	int start_counter; //bool
	int pause_cursor_and_counter;
	int hasTimer;
	int time_elapsed;

	EGridState grid_state;

	int total_cells;
	int total_revealed;
	
	int num_of_rows;
	int num_of_columns;
	int row_stride;
	int column_stride;

	int start_row;
	int start_column;

	int top_border_size;
	int left_border_size;
	int outer_width;
	int total_bombs;
	float bombs_ratio;

	FCell cells[50][50];

	thrd_t thrd_cursor_and_counter_updater;

} FGrid;


typedef struct FGameSettings {
	int id;
	char name[16];
	int number_of_rows;
	int number_of_columns;
	float bombs_ratio;
	int isTimed;
	int time_elapsed;
} FGameSettings;


typedef struct FMenu {
	FGameSettings *save_presets;
	FGameSettings current_preset;
	size_t max_saves;
} FMenu;


// PROTOTYPES
// ----------------------------
void InitCell(FCell *cell);
void DrawCell(FCell cell);
void InitGrid(FGrid *grid, int start_row, int start_column, int num_of_rows, int num_of_columns, float bombs_ratio, int hasTimer, int time_elapsed);
void DestroyGrid(FGrid *grid);

void RevealGridCell(FGrid *grid, int x, int y);
void DrawGrid(FGrid *grid);
void RevealGrid(FGrid *grid);
void EndGameMessage(const char *msg, FGrid *grid);
void EndGameConditions(FGrid *grid, int x, int y);
void StopGridCounter(FGrid *grid);
int UpdateCursorAndCounter(void *grid);

void MainMenu(FMenu *menu);
FGrid *NewGame(FMenu *menu, const char *presets_path);
FGrid *LoadGame(FMenu *menu);
int SaveGame(FMenu *menu, FGrid *grid, FGameSettings *preset);

FGameSettings *LoadSaveGameList(const char *path, size_t *list_lenght);
int LoadPresets(const char *path, FGameSettings *presets);
FGrid *LoadGrid(const FGameSettings *preset);

void InitGameSettings(
		FGameSettings *game_settings, 
		int id, 
		const char *name, 
		int num_of_rows, 
		int num_of_columns, 
		float bombs_ratio, 
		int isTimed, 
		int time_elapsed);

void PrintGameSettings(FGameSettings game_settings);
void PoolInputs(FMenu *menu, FGrid *grid);

// INLINES
// ----------------------------
inline void DefaultGrid(FGrid *grid) { InitGrid(grid, 1, 1, 5, 5, 0.1f, false, 999); }
inline void PauseCursorAndCounter(FGrid *grid) { grid->pause_cursor_and_counter = grid->pause_cursor_and_counter == true ? false : true ; }

// MAIN
// ----------------------------
int main(int argc, char **argv) {
	
	char presetsPath[64];
	memset(presetsPath, '\0', 64);

	if(argc == 2) {
		memcpy(presetsPath, argv[1], strnlen(argv[1], 64));
	} else {
		memcpy(presetsPath, "./Data/presets_default.ini", sizeof("./Data/presets_default.ini"));
	}

	int mainQuit = false;

	FMenu menu = {};
	
	do {

		FGrid *grid = NULL;

		printf( 
			CUR_HIDE 
			CLEAR_DISPLAY 
			CLEAR_SCROLL_BACK 
			CUR_TO_ORIGIN 
			BUF_ALTR_SCR 
			CUR_SHAPE_BLOCK_STEADY
			);
		
		printf(WINDOW_TITLE("BombField v%d.%d"), BombField_VERSION_MAJOR, BombField_VERSION_MINOR);
		
		printf(DEC_MODE);
	
		MainMenu(&menu);

		int choice = _getch() - '0';
		switch(choice) {

			// NEW GAME
			case 1:
				grid = NewGame(&menu, presetsPath);
				break;

			// LOAD GAME
			case 2:
				grid = LoadGame(&menu);
				break;

			// QUIT
			case 'q'-'0':
			case 'Q'-'0':
				mainQuit = true;
				continue;

			default:
				break;
		}

		if(!grid) continue;

		printf(CUR_SHOW);
		
		int cursorRow = 1;
		int cursorColumn = 1;

		printf(
			CLEAR_DISPLAY 
			CLEAR_SCROLL_BACK 
			CUR_TO_ORIGIN
			);


		// GRID
		DrawGrid(grid);

		printf(DEC_MODE);

		// Main Loop inside here
		PoolInputs(&menu, grid);
		
		EGridState gridState = grid->grid_state;
		if(gridState == WON || gridState == LOST) {

			printf(CUR_HIDE);
			printf(CUR_MOVE_TO, grid->num_of_rows * grid->row_stride + grid->start_row + grid->top_border_size, 1);

			for(size_t i=0; i<8; i++) {

				printf(DEC_LINE_VERT "%-*s" COL_F_YELLOW "%-*.*s" COL_BF_YELLOW "%-*.*s" COL_DEFAULT DEC_LINE_VERT "\r",
						grid->outer_width - 9,
						" ",
						i < 4 ? 3 : 0,
						(int)i,
						"[M]",
						5,
						i < 4 ? 0 : (int)i-3,
						"MENU"
					  );

				thrd_sleep(&(struct timespec){.tv_nsec=100000000}, NULL);

			}

			_getch();
			// Yeah, press M is a lie.
		}

		DestroyGrid(grid);
		free(grid);

	}while(!mainQuit);


	printf(
		ASCII_MODE
		CUR_SHAPE_DEFAULT 
		BUF_MAIN_SCR 
		CUR_SHOW
		);

	return 0;
}


// FUNCTIONS IMPLEMENTATIONS
// ----------------------------
void InitCell(FCell *cell) {
	cell->screen_space_row = -1;
	cell->screen_space_column = -1;
	cell->near_bombs = 0;
	cell->isHidden = true;
	cell->isBomb = false;
}


void DrawCell(FCell cell) {
	if(!cell.isHidden) {
		if(cell.isBomb) {
			printf(COL_BF_RED "*" COL_DEFAULT);
		} else if(cell.near_bombs > 0) {
			printf(COL_BF_YELLOW "%d" COL_DEFAULT, cell.near_bombs); 
		} else {
			printf(COL_B_BLACK " " COL_DEFAULT);
		}
	} else {
		printf(COL_B_WHITE " " COL_DEFAULT);
	}
}


void InitGrid(FGrid *grid, int startRow, int _startColumn, int _numOfRows, int _numOfColumns, float _bombsRatio, int _hasTimer, int _timeElapsed) {
	
	srand(time(NULL));

	grid->grid_state = NONE;
	grid->total_cells = _numOfRows * _numOfColumns;
	grid->total_revealed = 0;
	grid->num_of_rows = _numOfRows;
	grid->num_of_columns = _numOfColumns;
	grid->row_stride = 2;
	grid->column_stride = 4;
	grid->start_row = startRow;
	grid->top_border_size = 1;
	grid->left_border_size = 2;
	grid->bombs_ratio = _bombsRatio;
	grid->total_bombs = ceil(grid->total_cells * _bombsRatio);
	grid->hasTimer = _hasTimer;
	grid->time_elapsed = _timeElapsed;
	grid->start_counter = false;
	grid->pause_cursor_and_counter = true;
	
	grid->outer_width = 
		grid->num_of_columns < 6 
		? 6 * grid->column_stride
		: grid->num_of_columns * grid->column_stride;

	grid->start_column = 
		grid->num_of_columns < 6
		? ((grid->outer_width / 2) - ((grid->num_of_columns * grid->column_stride) / 2)) + 1
		: _startColumn;

	for(size_t i=0; i<grid->num_of_rows; i++) {
		for(size_t j=0; j<grid->num_of_columns; j++) {
			InitCell(&grid->cells[i][j]);
			grid->cells[i][j].screen_space_row = (i * grid->row_stride) + grid->start_row + grid->top_border_size;
			grid->cells[i][j].screen_space_column = (j * grid->column_stride) + grid->start_column + grid->left_border_size;
		}
	}

	for(size_t b=0; b<grid->total_bombs; b++){
		
		int x, y;
		while(true) {
			x = rand() % grid->num_of_rows;
			y = rand() % grid->num_of_columns;
			if(grid->cells[x][y].isBomb == false) {
				break;
			}
		}

		grid->cells[x][y].isBomb = true;
		
		// Top Left
		if(x == 0 && y == 0) {
			grid->cells[x+1][y].near_bombs++;
			grid->cells[x][y+1].near_bombs++;
			grid->cells[x+1][y+1].near_bombs++;
		}else 
		// Top Right
		if(x == 0 && y == grid->num_of_columns-1) {
			grid->cells[x+1][y].near_bombs++;
			grid->cells[x][y-1].near_bombs++;
			grid->cells[x+1][y-1].near_bombs++;
		}else
		// Top Row
		if(x == 0) {
			grid->cells[x][y-1].near_bombs++;
			grid->cells[x][y+1].near_bombs++;
			grid->cells[x+1][y-1].near_bombs++;
			grid->cells[x+1][y].near_bombs++;
			grid->cells[x+1][y+1].near_bombs++;
		}else
		// Bottom Left
		if(x == grid->num_of_rows-1 && y == 0) {
			grid->cells[x-1][y].near_bombs++;
			grid->cells[x][y+1].near_bombs++;
			grid->cells[x-1][y+1].near_bombs++;
		}else
		// Bottom Right
		if(x == grid->num_of_rows-1 && y == grid->num_of_columns-1) {
			grid->cells[x-1][y].near_bombs++;
			grid->cells[x][y-1].near_bombs++;
			grid->cells[x-1][y-1].near_bombs++;
		}else
		// Bottom Row
		if(x == grid->num_of_rows-1) {
			grid->cells[x][y-1].near_bombs++;
			grid->cells[x][y+1].near_bombs++;
			grid->cells[x-1][y-1].near_bombs++;
			grid->cells[x-1][y].near_bombs++;
			grid->cells[x-1][y+1].near_bombs++;
		}else
		// Left Column
		if(y == 0) {
			grid->cells[x-1][y].near_bombs++;
			grid->cells[x+1][y].near_bombs++;
			grid->cells[x-1][y+1].near_bombs++;
			grid->cells[x][y+1].near_bombs++;
			grid->cells[x+1][y+1].near_bombs++;
		}else
		// Right Column
		if(y == grid->num_of_columns-1) {
			grid->cells[x-1][y].near_bombs++;
			grid->cells[x+1][y].near_bombs++;
			grid->cells[x-1][y-1].near_bombs++;
			grid->cells[x][y-1].near_bombs++;
			grid->cells[x+1][y-1].near_bombs++;
		} else {
			// If none of above the bomb is in the middle
			grid->cells[x-1][y-1].near_bombs++;
			grid->cells[x-1][y].near_bombs++;
			grid->cells[x-1][y+1].near_bombs++;
			grid->cells[x][y-1].near_bombs++;
			grid->cells[x][y+1].near_bombs++;
			grid->cells[x+1][y-1].near_bombs++;
			grid->cells[x+1][y].near_bombs++;
			grid->cells[x+1][y+1].near_bombs++;
		}
	}
	
	int result = thrd_create(&grid->thrd_cursor_and_counter_updater,
			&UpdateCursorAndCounter,
			grid);
}


void DestroyGrid(FGrid *grid) {
	//if (grid->m_cursorAndCounterUpdater.joinable()) {
		grid->grid_state = QUIT;
		thrd_join(grid->thrd_cursor_and_counter_updater, NULL);
	//}
}


void RevealGridCell(FGrid *grid, int _x, int _y) {
	
	FCell *cell = &grid->cells[_x][_y];
	if(cell->isHidden == false) return;
	
	grid->total_revealed++;

	cell->isHidden = false;
	printf(CUR_MOVE_TO, cell->screen_space_row, cell->screen_space_column);
	DrawCell(*cell);

	if(cell->near_bombs == 0) {
		
		// Top Left
		if(_x == 0 && _y == 0) {
			RevealGridCell(grid, _x+1, _y);
			RevealGridCell(grid, _x, _y+1);
			RevealGridCell(grid, _x+1, _y+1);
		}else 
		// Top Right
		if(_x == 0 && _y == grid->num_of_columns-1) {
			RevealGridCell(grid, _x+1, _y);
			RevealGridCell(grid, _x, _y-1);
			RevealGridCell(grid, _x+1, _y-1);
		}else
		// Top Row
		if(_x == 0) {
			RevealGridCell(grid, _x, _y-1);
			RevealGridCell(grid, _x, _y+1);
			RevealGridCell(grid, _x+1, _y-1);
			RevealGridCell(grid, _x+1, _y);
			RevealGridCell(grid, _x+1, _y+1);
		}else
		// Bottom Left
		if(_x == grid->num_of_rows-1 && _y == 0) {
			RevealGridCell(grid, _x-1, _y);
			RevealGridCell(grid, _x, _y+1);
			RevealGridCell(grid, _x-1, _y+1);
		}else
		// Bottom Right
		if(_x == grid->num_of_rows-1 && _y == grid->num_of_columns-1) {
			RevealGridCell(grid, _x-1, _y);
			RevealGridCell(grid, _x, _y-1);
			RevealGridCell(grid, _x-1, _y-1);
		}else
		// Bottom Row
		if(_x == grid->num_of_rows-1) {
			RevealGridCell(grid, _x, _y-1);
			RevealGridCell(grid, _x, _y+1);
			RevealGridCell(grid, _x-1, _y-1);
			RevealGridCell(grid, _x-1, _y);
			RevealGridCell(grid, _x-1, _y+1);
		}else
		// Left Column
		if(_y == 0) {
			RevealGridCell(grid, _x-1, _y);
			RevealGridCell(grid, _x+1, _y);
			RevealGridCell(grid, _x-1, _y+1);
			RevealGridCell(grid, _x, _y+1);
			RevealGridCell(grid, _x+1, _y+1);
		}else
		// Right Column
		if(_y == grid->num_of_columns-1) {
			RevealGridCell(grid, _x-1, _y);
			RevealGridCell(grid, _x+1, _y);
			RevealGridCell(grid, _x-1, _y-1);
			RevealGridCell(grid, _x, _y-1);
			RevealGridCell(grid, _x+1, _y-1);
		} else {
			// Middle
			RevealGridCell(grid, _x-1, _y-1);
			RevealGridCell(grid, _x-1, _y);
			RevealGridCell(grid, _x-1, _y+1);
			RevealGridCell(grid, _x, _y-1);
			RevealGridCell(grid, _x, _y+1);
			RevealGridCell(grid, _x+1, _y-1);
			RevealGridCell(grid, _x+1, _y);
			RevealGridCell(grid, _x+1, _y+1);
		}
	}
}


void DrawGrid(FGrid *grid) {

	printf(DEC_MODE);

	grid->pause_cursor_and_counter = false;

	// HEADER
	printf(DEC_CORNER_UL);
	for(size_t hs = 0; hs < grid->outer_width-1; hs++) { printf(DEC_LINE_HOR);	}
	printf(DEC_CORNER_UR);
	printf("\n");

	printf("%-*s " COL_BF_RED "[%03d]" COL_DEFAULT "  %2s  " COL_BF_GREEN "[%03d]" COL_DEFAULT " %*s\n",
			grid->num_of_columns < 6
			? 3
			: grid->outer_width/2 - 8,
			DEC_LINE_VERT, 
			grid->total_bombs, 
			":)", 
			grid->hasTimer == true ? grid->time_elapsed : 999,
			grid->num_of_columns < 6
			? 4
			: grid->outer_width/2 - 9,
			DEC_LINE_VERT
		  );

	printf(DEC_CORNER_BL);
	for(size_t hs = 0; hs < grid->outer_width-1; hs++) { printf(DEC_LINE_HOR); }
	printf(DEC_CORNER_BR);
	printf("\n");

	// GRID
	printf(CUR_MOVE_TO, grid->start_row, grid->start_column);
	
	// Top Rows divisor
	printf(DEC_CORNER_UL DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR);
	for(size_t k=0; k<grid->num_of_columns-2; k++) {
		printf(DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR);
	}
	printf(DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR DEC_CORNER_UR);

	printf("\n");
	for(size_t j=0; j<grid->num_of_rows-1; j++){				

		// Row
		printf(CUR_MOVE_HOR_ABS, grid->start_column);
		printf(DEC_LINE_VERT);
		for(size_t c=0; c<grid->num_of_columns; c++) {
			printf(" ");
			DrawCell(grid->cells[j][c]);
			printf(" " DEC_LINE_VERT);
		}

		// Middle Rows divisor
		printf("\n");
		printf(CUR_MOVE_HOR_ABS, grid->start_column);
		printf(DEC_LINE_VERT);
		for(size_t k=0; k<grid->num_of_columns-1; k++) {
			printf(" " DEC_LINE_HOR "  ");
		}
		printf(" " DEC_LINE_HOR " " DEC_LINE_VERT);
		printf("\n");
	}

	// Last Row
	printf(CUR_MOVE_HOR_ABS, grid->start_column);
	printf(DEC_LINE_VERT);
	for(size_t c=0; c<grid->num_of_columns; c++) {
			printf(" ");
			DrawCell(grid->cells[grid->num_of_rows-1][c]);
			printf(" " DEC_LINE_VERT);
	}
	printf("\n");
	
	// Bottom row divisor
	printf(CUR_MOVE_HOR_ABS, grid->start_column);
	printf(DEC_CORNER_BL DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR);
	for(size_t k=0; k<grid->num_of_columns-2; k++) {
		printf(DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR);
	}
	printf(DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR DEC_CORNER_BR);

	printf("\n");

	// FOOTER
	printf( DEC_LINE_VERT " %s %*s " DEC_LINE_VERT "\n",
			COL_F_YELLOW "[S]" COL_BF_YELLOW "SAVE" COL_DEFAULT,
			grid->outer_width + 3,
			COL_F_YELLOW "[M]" COL_BF_YELLOW "MENU" COL_DEFAULT
		  );

	printf(ASCII_MODE);

}


void RevealGrid(FGrid *grid) {
	for(size_t i=0; i<grid->num_of_rows; i++) {
		for(size_t j=0; j<grid->num_of_columns; j++) {
			RevealGridCell(grid, i, j);
		}
	}
}


void EndGameMessage(const char *_msg, FGrid *grid) {
	StopGridCounter(grid);
	int width = grid->num_of_columns < 6
		? 6 * grid->column_stride 
		: grid->num_of_columns * grid->column_stride;

	printf(CUR_MOVE_TO_(2, 1));
	printf("%*s", width, " ");
	printf(CUR_MOVE_TO_(2, 1));
	printf("%-*s%s%*s\n",
			grid->num_of_columns < 6
			? 8
			: width/2 - 4, 
			DEC_LINE_VERT, 
			_msg, 
			grid->num_of_columns < 6
			? 9
			: width/2 - 3, 
			DEC_LINE_VERT
		  );
};


void EndGameConditions(FGrid *grid, int _x, int _y) {

	_x = (_x - grid->start_row) / grid->row_stride;
	_y = (_y - grid->start_column) / grid->column_stride;

	EGridState grid_state = NONE;
	if(grid->cells[_x][_y].isBomb) {
		RevealGrid(grid);
		grid->grid_state = LOST;
	} else {

		RevealGridCell(grid, _x, _y);

		if(grid->total_revealed == grid->total_cells - grid->total_bombs) {
			RevealGrid(grid);	
			grid->grid_state = WON;
		}
	}	

	switch (grid->grid_state) {
		case WON:
			EndGameMessage(WINDOW_TITLE("YOU WON!") COL_BF_GREEN "YOU WON!" COL_DEFAULT, grid);
			break;
		case LOST:
			EndGameMessage(WINDOW_TITLE("BOOOOOM!") COL_BF_RED "BOOOOOM!" COL_DEFAULT, grid);
			break;
		case QUIT:
		case NONE:
		default:
			break;
	}
}


void StopGridCounter(FGrid *grid) {
	thrd_join(grid->thrd_cursor_and_counter_updater, NULL);
}


int UpdateCursorAndCounter(void *grid) {

	FGrid *_grid = (FGrid*)grid;

	int flip_flop = true;
	while(_grid->grid_state == NONE) {
		if(_grid->pause_cursor_and_counter) {
			printf(CUR_HIDE);
			continue;
		}
		printf("%s", flip_flop ? CUR_SHOW : CUR_HIDE);
		flip_flop = flip_flop == 1 ? 0 : 1;
		thrd_sleep(&(struct timespec) { .tv_nsec=500000000 }, NULL);
		if(_grid->hasTimer && _grid->start_counter && flip_flop) {
			printf(CUR_SAVE CUR_HIDE);
			printf(CUR_MOVE_TO COL_BF_GREEN "%03d" COL_DEFAULT, 
					2, 
					_grid->num_of_columns < 6
					? (_grid->outer_width/2)+5
					: (_grid->outer_width/2)+6, 
					++_grid->time_elapsed
				  );

			printf(CUR_LOAD CUR_SHOW);
		}
	}

	return 0;
}


void InitGameSettings(
		FGameSettings *gameSettings, 
		int id, 
		const char *name, 
		int numOfRows, 
		int numOfColumns, 
		float bombsRatio, 
		int isTimed, 
		int timeElapsed) {
	
	gameSettings->id = id;
	assert("Game Settings name MUST be <= 16 bytes!" && strlen(name)<=16);
	strcpy_s(gameSettings->name, 16, name);
	gameSettings->number_of_rows = numOfRows;
	gameSettings->number_of_columns = numOfColumns;
	gameSettings->bombs_ratio = bombsRatio;
	gameSettings->isTimed = isTimed;
	gameSettings->time_elapsed = timeElapsed;
};


void PrintGameSettings(FGameSettings game_settings) {
	printf("%-16s %2dx%-2d %3.0f%% %6s",
			game_settings.name,
			game_settings.number_of_rows,
			game_settings.number_of_columns,
			game_settings.bombs_ratio*100,
			game_settings.isTimed ? "Yes" : "No"
			);
}


void MainMenu(FMenu *menu) {

	if(menu->save_presets != NULL) {
		free(menu->save_presets);
		menu->save_presets = NULL;
	}
	menu->save_presets = LoadSaveGameList("./Data/save_game_list.dat", &menu->max_saves);

	printf(DEC_CORNER_UL);
	for(size_t i=0; i<41; i++){printf(DEC_LINE_HOR);}
	printf(DEC_CORNER_UR);

	printf("\n");
	printf(DEC_LINE_VERT "                " COL_BF_RED "BOMBFIELD" COL_DEFAULT "                " DEC_LINE_VERT "\n");

	printf(DEC_CROSS_HL);
	for(size_t i=0; i<41; i++){printf(DEC_LINE_HOR);}
	printf(DEC_CROSS_HR);
	printf("\n");

	printf(DEC_LINE_VERT" %s %s %38s " DEC_LINE_VERT "\n",
			COL_F_YELLOW "[1]" COL_BF_YELLOW "NEW" COL_DEFAULT,
			menu->save_presets ? COL_F_YELLOW "[2]" COL_BF_YELLOW "LOAD" : COL_F_EXTENDED_(100, 75, 0) "[2]LOAD",
			COL_F_YELLOW "[Q]" COL_BF_YELLOW "QUIT" COL_DEFAULT);

	printf(DEC_CORNER_BL);
	for(size_t i=0; i<41; i++){printf(DEC_LINE_HOR);}
	printf(DEC_CORNER_BR);
}


FGrid *NewGame(FMenu *menu, const char *_presetsPath) {

	printf(CUR_MOVE_UP "\r");
	printf(DEC_LINE_VERT " %s %44s " DEC_LINE_VERT "\n", 
			COL_BF_YELLOW "NEW GAME", 
			COL_F_YELLOW "[B]" COL_BF_YELLOW "BACK" COL_DEFAULT);

	printf(DEC_CROSS_HL CUR_MOVE_FORWARD_(41) DEC_CROSS_HR);

	printf( 
		"\n" DEC_LINE_VERT " " 
		COL_BF_YELLOW 
		ASCII_MODE "[ID] name             size  ratio  time" DEC_MODE
		COL_DEFAULT 
		" " DEC_LINE_VERT "\n");

	printf(DEC_LINE_VERT " ");
	for(size_t i=0; i<39; i++){printf(DEC_LINE_HOR);}
	printf(" " DEC_LINE_VERT "\n");

	FGameSettings gamePresets[10];
	int hasPresets = LoadPresets(_presetsPath, gamePresets);
	
	if(hasPresets) {

		for(size_t i=0; i<10; i++) {
			printf( 
				DEC_LINE_VERT 
				" " 
				COL_BF_YELLOW ASCII_MODE "[0" "%zu" "] ", i);
			PrintGameSettings(gamePresets[i]);
			printf(DEC_MODE COL_DEFAULT " " DEC_LINE_VERT "\n");
		}

	} else {
		printf(
			DEC_LINE_VERT 
			"        " 
			COL_BF_RED ASCII_MODE "ERROR: can't find presets" DEC_MODE COL_DEFAULT 
			"        " 
			DEC_LINE_VERT 
			"\n");
	}

	printf(DEC_CORNER_BL);
	for(size_t i=0; i<41; i++){printf(DEC_LINE_HOR);}
	printf(DEC_CORNER_BR);

	int value = 0;
	FGrid *tmpGrid = NULL;
	do{
		value = _getch();
		if(hasPresets && value >= '0' && value <= '9'){
			menu->current_preset = gamePresets[value-'0'];
			tmpGrid = (FGrid*)malloc(sizeof(FGrid));
	
			InitGrid(
					tmpGrid, 
					4, 
					1, 
					menu->current_preset.number_of_rows, 
					menu->current_preset.number_of_columns, 
					menu->current_preset.bombs_ratio, 
					menu->current_preset.isTimed, 
					menu->current_preset.time_elapsed
					);
			break;
		}
	}while(value != 'b');

	return tmpGrid;
}


FGrid *LoadGame(FMenu *menu) {

	FGrid *tmpGrid = NULL;
	
	if(menu->save_presets) {
		printf(CUR_MOVE_UP "\r");
		printf(DEC_LINE_VERT " %s %43s " DEC_LINE_VERT "\n", 
				COL_BF_YELLOW "LOAD GAME", 
				COL_F_YELLOW "[B]" COL_BF_YELLOW "BACK" COL_DEFAULT
			  );

		printf(DEC_CROSS_HL CUR_MOVE_FORWARD_(41) DEC_CROSS_HR);

		printf("\n");
		printf( 
			DEC_LINE_VERT 
			" " 
			COL_BF_YELLOW ASCII_MODE "[ID] name             size  ratio  time" DEC_MODE COL_DEFAULT 
			" "
			DEC_LINE_VERT
			"\n");

		printf(DEC_LINE_VERT " ");
		for(size_t i=0; i<39; i++){printf(DEC_LINE_HOR);}
		printf(" " DEC_LINE_VERT "\n");

		for(size_t i=0; i<menu->max_saves; i++) {
			printf(DEC_LINE_VERT " " COL_BF_YELLOW ASCII_MODE "[%02zu] ", i);
			PrintGameSettings(menu->save_presets[i]);
			printf(DEC_MODE COL_DEFAULT " " DEC_LINE_VERT "\n");
		}

		printf(DEC_CORNER_BL);
		for(size_t i=0; i<41; i++){printf(DEC_LINE_HOR);}
		printf(DEC_CORNER_BR);

		int value = 0;
		do{
			value = _getch();
			if(value >= '0' && value < (char)(menu->max_saves+'0')){
				menu->current_preset = menu->save_presets[value-'0'];
				tmpGrid = LoadGrid(&menu->current_preset);
				break;
			}
		}while(value != 'b');
	}

	return tmpGrid;
}


int SaveGame(FMenu *menu, FGrid *grid, FGameSettings *_preset /* = nullptr */) {
	
	int width =	grid->num_of_columns < 6 
		? 6 * grid->column_stride + 3 
		: grid->num_of_columns * grid->column_stride + 3;
	
	int height = grid->num_of_rows * grid->row_stride + grid->start_row + grid->top_border_size;

	printf(CUR_SAVE CUR_HIDE);

	printf(CUR_MOVE_TO, height, 1);
	
	for(size_t i=0; i<7; i++) {

		printf(DEC_LINE_VERT " " COL_F_YELLOW "[]" COL_BF_YELLOW "%.*s %*s " DEC_LINE_VERT "\r",
					(int)i,
					"SAVING",
					width+5-(int)i,
					COL_F_YELLOW "[M]" COL_BF_YELLOW "MENU" COL_DEFAULT
				);

		thrd_sleep(&(struct timespec){.tv_nsec=100000000}, NULL);
	}


	FILE *data = fopen("./Data/save_game_list.dat", "rb+");
	if(!data) {
		data = fopen("./Data/save_game_list.dat", "wb+");
		if(!data) {
			printf( COL_BF_RED "ERROR: can't create %s\n" COL_DEFAULT, "./Data/save_game_list.dat");
			return false;
		}
	}
	
	long offset = 0;
	fseek(data, 0, SEEK_END);
	size_t fileSize = ftell(data);
	int numSaves = fileSize/sizeof(FGameSettings);
	if(!_preset) _preset = &menu->current_preset;
	if(numSaves < _preset->id + 1) {
		_preset->id = numSaves;
	}
	offset = _preset->id;

	fseek(data, sizeof(FGameSettings)*offset, SEEK_SET);
	fwrite(_preset, sizeof(FGameSettings), 1, data);
	fclose(data);

	char path[256];
	sprintf(path, "./Data/save_%d.dat", _preset->id);

	data = fopen(path, "wb");
	if(!data) {
		printf(COL_BF_RED "ERROR: can't create %s\n" COL_DEFAULT, path);
		return false;
	}

	fwrite(grid, sizeof(FGrid) - sizeof(thrd_t), 1, data);
	fclose(data);

	thrd_sleep(&(struct timespec){.tv_nsec=500000000}, NULL);
	
	printf( DEC_LINE_VERT " %s %*s " DEC_LINE_VERT "\n",
			COL_F_YELLOW "[S]" COL_BF_YELLOW "SAVE" COL_DEFAULT,
			width,
			COL_F_YELLOW "[M]" COL_BF_YELLOW "MENU" COL_DEFAULT
			);

	printf(CUR_LOAD CUR_SHOW);
	
	return true;
}

// About save_game_list.dat content:
// No more than 10 saves and we assume that ID go from 0 to 9
// So the first entry in the list has ID = 0 and refer to 
// file save_00.dat
FGameSettings *LoadSaveGameList(const char *_path, size_t *_listLenght) {

	FGameSettings *gs = NULL;
	FILE *data = fopen(_path, "rb");
	if(data) {	

		fseek(data, 0, SEEK_END);

		*_listLenght = ftell(data)/sizeof(FGameSettings);
		if(_listLenght > 0) {

			gs = (FGameSettings*)malloc(sizeof(FGameSettings)*(*_listLenght));
			fseek(data,0, SEEK_SET);

			for(size_t i=0; i<*_listLenght; i++) {
				fread(&gs[i], sizeof(FGameSettings), 1, data);
			}
		}

		fclose(data);
	}

	return gs;
}


int LoadPresets(const char *_path, FGameSettings *_presets) {

	FILE *data = fopen(_path, "r");
	if(!data) {
		return false;
	}

	for(size_t i=0; i<10; i++) {
		char name[16];
		int rows, columns, timed;
		float ratio;
		fscanf(data, "%15s %d %d %f %d", name, &rows, &columns, &ratio, &timed);
		if(name[0] == '#') {
			fscanf(data, "%*[^\n]\n");
			i--;
			continue;
		}
		if(_presets) {
				InitGameSettings(&_presets[i],
						i, 
						name, 
						Clamp(rows, 2, 24), 
						Clamp(columns, 2, 45),
						Clampf(ratio, 0.0f, 1.0f), 
						timed,
						0
						);
		} else {
			// if preset is nullptr just print as debug.
			printf("%s %d %d %f %d\n", name, rows, columns, ratio, timed);
		}

	} 	

	fclose(data);
	return true;
}


FGrid *LoadGrid(const FGameSettings *_preset) {

	printf(
		CUR_SAVE 
		CUR_TO_ORIGIN 
		CUR_MOVE_DOWN_(3)
		);

	for(size_t i=0; i<11; i++) {

		printf(DEC_LINE_VERT " " COL_BF_YELLOW "%.*s %*s " DEC_LINE_VERT "\r",
					(int)i,
					"LOADING...",
					52-(int)i,
					COL_F_YELLOW "[B]" COL_BF_YELLOW "BACK" COL_DEFAULT
					);

		thrd_sleep(&(struct timespec){.tv_nsec=100000000}, NULL);
	}
	
	char path[256];
	sprintf(path, "./Data/save_%d.dat", _preset->id);
	
	FGrid *tmpGrid = NULL;
	FILE *data = fopen(path, "rb");
	if(data) {
		tmpGrid = (FGrid*)malloc(sizeof(FGrid));
		DefaultGrid(tmpGrid);
		fread(tmpGrid, sizeof(FGrid)-sizeof(thrd_t), 1, data);
		fclose(data);
		tmpGrid->start_counter = false;
	}

	thrd_sleep(&(struct timespec){.tv_nsec=500000000}, NULL);
	printf(CUR_LOAD);

	return tmpGrid;
}


void PoolInputs(FMenu *menu, FGrid *grid) {

	int _curX = grid->start_row + grid->top_border_size;
	int _curY = grid->start_column + grid->left_border_size;
	printf(CUR_MOVE_TO, _curX, _curY);

	while(grid->grid_state == NONE) {

		switch (_getch()) {

			case 224:

				switch(_getch()) {
					case 72:
						// UP
						if(_curX > grid->start_row + grid->top_border_size) {
							_curX-=grid->row_stride;
						}
						break;

					case 75:
						// LEFT
						if(_curY > grid->start_column + grid->left_border_size) {
							_curY-=grid->column_stride;
						}
						break;

					case 77:
						// RIGHT
						if(_curY < grid->num_of_columns * grid->column_stride + grid->start_column - grid->column_stride) {
							_curY+=grid->column_stride;
						}
						break;

					case 80:
						// DOWN
						if(_curX < grid->num_of_rows * grid->row_stride + grid->start_row - grid->row_stride) {
							_curX+=grid->row_stride;
						}
						break;
				}
				break;

			case 13:
				// ENTER
				printf(CUR_SAVE);
				EndGameConditions(grid, _curX, _curY);
				printf(CUR_LOAD);
				grid->start_counter = true;
				break;

			case 's':
			case 'S':
				PauseCursorAndCounter(grid);
				SaveGame(menu, grid, NULL);
				PauseCursorAndCounter(grid);
				break;

			case 'm':
			case 'M':
				grid->grid_state = QUIT;
				break;

			default:
				// OTHER
				break;
		}

		printf(CUR_MOVE_TO, _curX, _curY);
	}
}


