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

//-----------------------------------------------------------------------------
// {
// ============ //
// === GRID === //
// ============ //
typedef enum EGridState {
	WON,
	LOST,
	QUIT,
	NONE
} EGridState;

// Single cell
typedef struct FCell {
	//FCell();
	//~FCell();

	int m_screenSpaceRow;
	int m_screenSpaceColumn;
	int m_nearBombs;
	int m_isBomb;
	int m_isHidden;

	//friend std::ostream& operator<<(std::ostream& _os, const FCell &_cell);
} FCell;

void InitCell(FCell *cell);

// Grid
typedef struct FGrid {
/*
	Grid(
		int _startRow = 1, 
		int _startColumn = 1,
		int _numOfRows = 5,
		int _numOfColumns = 5,
		float _bombsRatio = 0.1,
		bool _hasTimer = false,
		int _timeElapsed = 999
		);

	~Grid();
*/
	
	int m_startCounter;
	int m_pauseCursorAndCounter;
	int m_hasTimer;
	int m_timeElapsed;

	EGridState m_state;


	int m_totalCells;
	int m_totalRevealed;
	
	int m_numOfRows;
	int m_numOfColumns;
	int m_rowStride;
	int m_columnStride;

	int m_startRow;
	int m_startColumn;

	int m_topBorderSize;
	int m_leftBorderSize;
	int m_outerWidth;
	int m_totalBombs;
	float m_bombsRatio;

	FCell m_cells[50][50];

	thrd_t m_cursorAndCounterUpdater;

} FGrid;

	void InitGrid(FGrid *grid, int _startRow, int _startColumn, int _numOfRows, int _numOfColumns, float _bombsRatio, int _hasTimer, int _timeElapsed);
	void DestroyGrid(FGrid *grid);
	
	void RevealGridCell(FGrid *grid, int _x, int _y);
	void DrawGrid(FGrid *grid);
	void EndGameConditions(int _x, int _y) {printf(COL_BF_RED "EndGameCondition() MUST be implemented!!\n" COL_DEFAULT);}; // TODO implement
	void StopGridCounter(FGrid *grid);

	inline EGridState GetGridState(FGrid grid) { return grid.m_state; }
	inline void QuitGrid(FGrid *grid) { grid->m_state = QUIT; }
	inline int GetNumOfRows(FGrid grid) { return grid.m_numOfRows; }
	inline int GetNumOfColumns(FGrid grid) { return grid.m_numOfColumns; }
	inline int GetRowStride(FGrid grid) { return grid.m_rowStride; }
	inline int GetColumnStride(FGrid grid) { return grid.m_columnStride; }
	inline int GetStartRow(FGrid grid) { return grid.m_startRow; }
	inline int GetStartColumn(FGrid grid) { return grid.m_startColumn; }
	inline int GetTopBorderSize(FGrid grid) { return grid.m_topBorderSize; }
	inline int GetLeftBorderSize(FGrid grid) { return grid.m_leftBorderSize; }
	inline int GetOuterWidth(FGrid grid) { return grid.m_outerWidth; }

	inline int GetTotalBombs(FGrid grid) { return grid.m_totalBombs; }
	inline int GetTotalCells(FGrid grid) { return grid.m_totalCells; }
	inline FCell *GetCellAt(FGrid *grid, int _x, int _y) { return &grid->m_cells[_x][_y]; }

	inline void StartCounter(FGrid *grid, int _start) { grid->m_startCounter = _start; }
	inline void PauseCursorAndCounter(FGrid *grid) { grid->m_pauseCursorAndCounter = grid->m_pauseCursorAndCounter == true ? false : true ; }

	int UpdateCursorAndCounter(void *grid);
/*
// =================== //
// === Single cell === //
// =================== //
FCell::FCell() {
	m_screenSpaceRow = -1;
	m_screenSpaceColumn = -1;
	m_nearBombs = 0;
	m_isHidden = true; 
	m_isBomb = false;
}

FCell::~FCell() {}

std::ostream& operator<<(std::ostream& _os, const FCell &_cell) {

	if(!_cell.m_isHidden) {
		if(_cell.m_isBomb) {
			_os << COL_BF_RED "*" COL_DEFAULT;
		} else if(_cell.m_nearBombs > 0) {
			_os << COL_BF_YELLOW << _cell.m_nearBombs << COL_DEFAULT; 
		} else {
			_os << COL_B_BLACK " " COL_DEFAULT;
		}
	} else {
		_os << COL_B_WHITE " " COL_DEFAULT;
	}

	return _os;
}
*/

	void InitCell(FCell *cell) {
		cell->m_screenSpaceRow = -1;
		cell->m_screenSpaceColumn = -1;
		cell->m_nearBombs = 0;
		cell->m_isHidden = true;
		cell->m_isBomb = false;
	}

	void DrawCell(FCell cell) {
		if(!cell.m_isHidden) {
			if(cell.m_isBomb) {
				printf(COL_BF_RED "*" COL_DEFAULT);
			} else if(cell.m_nearBombs > 0) {
				printf(COL_BF_YELLOW "%d" COL_DEFAULT, cell.m_nearBombs); 
			} else {
				printf(COL_B_BLACK " " COL_DEFAULT);
			}
		} else {
			printf(COL_B_WHITE " " COL_DEFAULT);
		}
	}

// ============ // 
// === Grid === //
// ============ //
/*	
Grid::Grid(
	int _startRow //= 1, 
	int _startColumn //= 1, 
	int _numOfRows //= 5, 
	int _numOfColumns //= 5, 
	float _bombsRatio //= 0.1, 
	bool _hasTimer //= false, 
	int _timeElapsed  //= 999
		) 
*/
void InitGrid(FGrid *grid, int _startRow, int _startColumn, int _numOfRows, int _numOfColumns, float _bombsRatio, int _hasTimer, int _timeElapsed) {
	
	//std::random_device rd;
	//std::mt19937 gen32(rd());

	srand(time(NULL));

	grid->m_state = NONE;
	grid->m_totalCells = _numOfRows * _numOfColumns;
	grid->m_totalRevealed = 0;
	grid->m_numOfRows = _numOfRows;
	grid->m_numOfColumns = _numOfColumns;
	grid->m_rowStride = 2;
	grid->m_columnStride = 4;
	grid->m_startRow = _startRow;
	grid->m_topBorderSize = 1;
	grid->m_leftBorderSize = 2;
	grid->m_bombsRatio = _bombsRatio;
	grid->m_totalBombs = ceil(grid->m_totalCells * _bombsRatio);
	grid->m_hasTimer = _hasTimer;
	grid->m_timeElapsed = _timeElapsed;
	grid->m_startCounter = false;
	grid->m_pauseCursorAndCounter = true;
	
	grid->m_outerWidth = 
		grid->m_numOfColumns < 6 
		? 6 * grid->m_columnStride
		: grid->m_numOfColumns * grid->m_columnStride;

	grid->m_startColumn = 
		grid->m_numOfColumns < 6
		? ((grid->m_outerWidth / 2) - ((grid->m_numOfColumns * grid->m_columnStride) / 2)) + 1
		: _startColumn;

	for(size_t i=0; i<grid->m_numOfRows; i++) {
		for(size_t j=0; j<grid->m_numOfColumns; j++) {
			grid->m_cells[i][j].m_screenSpaceRow = (i * grid->m_rowStride) + grid->m_startRow + grid->m_topBorderSize;
			grid->m_cells[i][j].m_screenSpaceColumn = (j * grid->m_columnStride) + grid->m_startColumn + grid->m_leftBorderSize;
		}
	}

	for(size_t b=0; b<grid->m_totalBombs; b++){
		
		int x, y;
		while(true) {
			x = rand() % grid->m_numOfRows;
			y = rand() % grid->m_numOfColumns;
			if(grid->m_cells[x][y].m_isBomb == false) {
				break;
			}
		}

		grid->m_cells[x][y].m_isBomb = true;
		
		// Top Left
		if(x == 0 && y == 0) {
			grid->m_cells[x+1][y].m_nearBombs++;
			grid->m_cells[x][y+1].m_nearBombs++;
			grid->m_cells[x+1][y+1].m_nearBombs++;
		}else 
		// Top Right
		if(x == 0 && y == grid->m_numOfColumns-1) {
			grid->m_cells[x+1][y].m_nearBombs++;
			grid->m_cells[x][y-1].m_nearBombs++;
			grid->m_cells[x+1][y-1].m_nearBombs++;
		}else
		// Top Row
		if(x == 0) {
			grid->m_cells[x][y-1].m_nearBombs++;
			grid->m_cells[x][y+1].m_nearBombs++;
			grid->m_cells[x+1][y-1].m_nearBombs++;
			grid->m_cells[x+1][y].m_nearBombs++;
			grid->m_cells[x+1][y+1].m_nearBombs++;
		}else
		// Bottom Left
		if(x == grid->m_numOfRows-1 && y == 0) {
			grid->m_cells[x-1][y].m_nearBombs++;
			grid->m_cells[x][y+1].m_nearBombs++;
			grid->m_cells[x-1][y+1].m_nearBombs++;
		}else
		// Bottom Right
		if(x == grid->m_numOfRows-1 && y == grid->m_numOfColumns-1) {
			grid->m_cells[x-1][y].m_nearBombs++;
			grid->m_cells[x][y-1].m_nearBombs++;
			grid->m_cells[x-1][y-1].m_nearBombs++;
		}else
		// Bottom Row
		if(x == grid->m_numOfRows-1) {
			grid->m_cells[x][y-1].m_nearBombs++;
			grid->m_cells[x][y+1].m_nearBombs++;
			grid->m_cells[x-1][y-1].m_nearBombs++;
			grid->m_cells[x-1][y].m_nearBombs++;
			grid->m_cells[x-1][y+1].m_nearBombs++;
		}else
		// Left Column
		if(y == 0) {
			grid->m_cells[x-1][y].m_nearBombs++;
			grid->m_cells[x+1][y].m_nearBombs++;
			grid->m_cells[x-1][y+1].m_nearBombs++;
			grid->m_cells[x][y+1].m_nearBombs++;
			grid->m_cells[x+1][y+1].m_nearBombs++;
		}else
		// Right Column
		if(y == grid->m_numOfColumns-1) {
			grid->m_cells[x-1][y].m_nearBombs++;
			grid->m_cells[x+1][y].m_nearBombs++;
			grid->m_cells[x-1][y-1].m_nearBombs++;
			grid->m_cells[x][y-1].m_nearBombs++;
			grid->m_cells[x+1][y-1].m_nearBombs++;
		} else {
			// If none of above the bomb is in the middle
			grid->m_cells[x-1][y-1].m_nearBombs++;
			grid->m_cells[x-1][y].m_nearBombs++;
			grid->m_cells[x-1][y+1].m_nearBombs++;
			grid->m_cells[x][y-1].m_nearBombs++;
			grid->m_cells[x][y+1].m_nearBombs++;
			grid->m_cells[x+1][y-1].m_nearBombs++;
			grid->m_cells[x+1][y].m_nearBombs++;
			grid->m_cells[x+1][y+1].m_nearBombs++;
		}
	}
	


	 int result = thrd_create(&grid->m_cursorAndCounterUpdater,
			&UpdateCursorAndCounter,
			&grid);
}

/*
Grid::~Grid() {
	if(m_cursorAndCounterUpdater.joinable()) {
		m_state = EGridState::QUIT;
		m_cursorAndCounterUpdater.join();
	}
}
*/

void DestroyGrid(FGrid *grid) {
	//if (grid->m_cursorAndCounterUpdater.joinable()) {
		grid->m_state = QUIT;
		thrd_join(grid->m_cursorAndCounterUpdater, NULL);
	//}
}

void RevealGridCell(FGrid *grid, int _x, int _y) {
	
	FCell *cell = &grid->m_cells[_x][_y];
	if(cell->m_isHidden == false) return;
	
	grid->m_totalRevealed++;

	cell->m_isHidden = false;
	printf(CUR_MOVE_TO, cell->m_screenSpaceRow, cell->m_screenSpaceColumn);
	DrawCell(*cell);

	if(cell->m_nearBombs == 0) {
		
		// Top Left
		if(_x == 0 && _y == 0) {
			RevealGridCell(grid, _x+1, _y);
			RevealGridCell(grid, _x, _y+1);
			RevealGridCell(grid, _x+1, _y+1);
		}else 
		// Top Right
		if(_x == 0 && _y == grid->m_numOfColumns-1) {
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
		if(_x == grid->m_numOfRows-1 && _y == 0) {
			RevealGridCell(grid, _x-1, _y);
			RevealGridCell(grid, _x, _y+1);
			RevealGridCell(grid, _x-1, _y+1);
		}else
		// Bottom Right
		if(_x == grid->m_numOfRows-1 && _y == grid->m_numOfColumns-1) {
			RevealGridCell(grid, _x-1, _y);
			RevealGridCell(grid, _x, _y-1);
			RevealGridCell(grid, _x-1, _y-1);
		}else
		// Bottom Row
		if(_x == grid->m_numOfRows-1) {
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
		if(_y == grid->m_numOfColumns-1) {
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

	grid->m_pauseCursorAndCounter = false;

	// HEADER
	printf(DEC_CORNER_UL);
	for(size_t hs = 0; hs < grid->m_outerWidth-1; hs++) { printf(DEC_LINE_HOR);	}
	printf(DEC_CORNER_UR);
	printf("\n");

	printf("%-*s " COL_BF_RED "[%03d]" COL_DEFAULT "  %2s  " COL_BF_GREEN "[%03d]" COL_DEFAULT " %*s\n",
			grid->m_numOfColumns < 6
			? 3
			: grid->m_outerWidth/2 - 8,
			DEC_LINE_VERT, 
			grid->m_totalBombs, 
			":)", 
			grid->m_hasTimer == true ? grid->m_timeElapsed : 999,
			grid->m_numOfColumns < 6
			? 4
			: grid->m_outerWidth/2 - 9,
			DEC_LINE_VERT
		  );

	printf(DEC_CORNER_BL);
	for(size_t hs = 0; hs < grid->m_outerWidth-1; hs++) { printf(DEC_LINE_HOR); }
	printf(DEC_CORNER_BR);
	printf("\n");

	// GRID
	printf(CUR_MOVE_TO, grid->m_startRow, grid->m_startColumn);
	
	// Top Rows divisor
	printf(DEC_CORNER_UL DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR);
	for(size_t k=0; k<grid->m_numOfColumns-2; k++) {
		printf(DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR);
	}
	printf(DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR DEC_CORNER_UR);

	printf("\n");
	for(size_t j=0; j<grid->m_numOfRows-1; j++){				

		// Row
		printf(CUR_MOVE_HOR_ABS, grid->m_startColumn);
		printf(DEC_LINE_VERT);
		for(size_t c=0; c<grid->m_numOfColumns; c++) {
			//std::cout << ' ' << m_cells[j][c] << " " DEC_LINE_VERT;
			printf(" ");
			DrawCell(grid->m_cells[j][c]);
			printf(" " DEC_LINE_VERT);
		}

		// Middle Rows divisor
		printf("\n");
		printf(CUR_MOVE_HOR_ABS, grid->m_startColumn);
		printf(DEC_LINE_VERT);
		for(size_t k=0; k<grid->m_numOfColumns-1; k++) {
			printf(" " DEC_LINE_HOR "  ");
		}
		printf(" " DEC_LINE_HOR " " DEC_LINE_VERT);
		printf("\n");
	}

	// Last Row
	printf(CUR_MOVE_HOR_ABS, grid->m_startColumn);
	printf(DEC_LINE_VERT);
	for(size_t c=0; c<grid->m_numOfColumns; c++) {
		//std::cout << ' ' << m_cells[m_numOfRows-1][c] << " " DEC_LINE_VERT;
			printf(" ");
			DrawCell(grid->m_cells[grid->m_numOfRows-1][c]);
			printf(" " DEC_LINE_VERT);
	}
	printf("\n");
	
	// Bottom row divisor
	printf(CUR_MOVE_HOR_ABS, grid->m_startColumn);
	printf(DEC_CORNER_BL DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR);
	for(size_t k=0; k<grid->m_numOfColumns-2; k++) {
		printf(DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR);
	}
	printf(DEC_LINE_HOR DEC_LINE_HOR DEC_LINE_HOR DEC_CORNER_BR);

	printf("\n");

	// FOOTER
	printf( DEC_LINE_VERT " %s %*s " DEC_LINE_VERT "\n",
			COL_F_YELLOW "[S]" COL_BF_YELLOW "SAVE" COL_DEFAULT,
			grid->m_outerWidth + 3,
			COL_F_YELLOW "[M]" COL_BF_YELLOW "MENU" COL_DEFAULT
		  );

	printf(ASCII_MODE);

}

/*
void EndGameConditions(int _x, int _y) {

	_x = (_x - m_startRow) / m_rowStride;
	_y = (_y - m_startColumn) / m_columnStride;

	EGridState grid_state = EGridState::NONE;

	auto RevealGrid = [&](){
		for(size_t i=0; i<m_numOfRows; i++) {
			for(size_t j=0; j<m_numOfColumns; j++) {
				RevealCell(i, j);
			}
		}
	};

	if(m_cells[_x][_y].m_isBomb) {
		RevealGrid();
		m_state = EGridState::LOST;
	} else {

		RevealCell(_x, _y);

		if(m_totalRevealed == m_totalCells - m_totalBombs) {
			RevealGrid();	
			m_state = EGridState::WON;
		}
	}	

	auto message = [&](const char *_msg) {
			this->StopCounter();
			int width = 0;
			m_numOfColumns < 6
				? width = 6 * m_columnStride 
				: width = m_numOfColumns * m_columnStride;

			printf(CUR_MOVE_TO_(2, 1));
			std::printf("%*s", width, " ");
			printf(CUR_MOVE_TO_(2, 1));
			std::printf("%-*s%s%*s\n",
					m_numOfColumns < 6
					? 8
					: width/2 - 4, 
					DEC_LINE_VERT, 
					_msg, 
					m_numOfColumns < 6
					? 9
					: width/2 - 3, 
					DEC_LINE_VERT
					);
		};

		switch (m_state) {
			case EGridState::WON:
				message(WINDOW_TITLE("YOU WON!") COL_BF_GREEN "YOU WON!" COL_DEFAULT);
				break;
			case EGridState::LOST:
				message(WINDOW_TITLE("BOOOOOM!") COL_BF_RED "BOOOOOM!" COL_DEFAULT);
				break;
			case EGridState::QUIT:
			case EGridState::NONE:
			default:
				break;
		}
}
*/


void StopGridCounter(FGrid *grid) {
	thrd_join(grid->m_cursorAndCounterUpdater, NULL);
}


int UpdateCursorAndCounter(void *grid) {

	FGrid *_grid = (FGrid*)grid;

	int flip_flop = true;
	while(_grid->m_state == NONE) {
		if(_grid->m_pauseCursorAndCounter) {
			printf(CUR_HIDE);
			continue;
		}
		printf("%s", flip_flop ? CUR_SHOW : CUR_HIDE);
		flip_flop = flip_flop == 1 ? 0 : 1;
		thrd_sleep(&(struct timespec) { .tv_nsec=500000000 }, NULL);
		if(_grid->m_hasTimer && _grid->m_startCounter && flip_flop) {
			printf(CUR_SAVE CUR_HIDE);
			printf(CUR_MOVE_TO COL_BF_GREEN "%03d" COL_DEFAULT, 
					2, 
				_grid->m_numOfColumns < 6
					? (_grid->m_outerWidth/2)+5
					: (_grid->m_outerWidth/2)+6, 
					++_grid->m_timeElapsed
					);

			printf(CUR_LOAD CUR_SHOW);
		}
	}

	return 0;
}
// }
//-----------------------------------------------------------------------------
// {
// ============ //
// === MENU === //
// ============ //
typedef struct FGameSettings {
/*
	SGameSettings(){}
	
	SGameSettings(
			int _id, 
			const char *_name, 
			int _numOfRows, 
			int _numberOfColumns, 
			float _bombsRatio, 
			bool _isTimed, 
			int _timeElapsed = 0
			);

	~SGameSettings(){}
*/
	int m_id;
	char m_name[16];
	int m_numberOfRows;
	int m_numberOfColumns;
	float m_bombsRatio;
	int m_isTimed;
	int m_timeElapsed;
/*
	friend std::ostream& operator<<(std::ostream &_os, const SGameSettings &_gs);
*/
} FGameSettings;


typedef struct FMenu {
/*
	Menu();
	~Menu();
*/
	
	FGameSettings *m_savePresets;
	FGameSettings m_currentPreset;
	size_t m_maxSaves;
} FMenu;

	void MainMenu(FMenu *menu);
	FGrid *NewGame(FMenu *menu, const char *_presetsPath);
	FGrid *LoadGame(FMenu *menu);
	int SaveGame(FMenu *menuy, FGrid _grid, FGameSettings *_preset);

	inline FGameSettings *GetCurrentPreset(FMenu menu) {return &menu.m_currentPreset;}


	FGameSettings *LoadSaveGameList(const char *_path, size_t *_listLenght);
	int LoadPresets(const char *_path, FGameSettings *_presets);
	FGrid *LoadGrid(const FGameSettings *_preset);
/*
FGameSettings(
		int _id, 
		const char *_name, 
		int _numOfRows, 
		int _numberOfColumns, 
		float _bombsRatio, 
		bool _isTimed, 
		int _timeElapsed //= 0
		) {
	m_id = _id;
	assert(strlen(_name) <= 16);
	strcpy_s(m_name, _name);
	m_numberOfRows = _numOfRows;
	m_numberOfColumns = _numberOfColumns;
	m_bombsRatio = _bombsRatio;
	m_isTimed = _isTimed;
	m_timeElapsed = _timeElapsed;

}

std::ostream& operator<<(std::ostream &_os, const SGameSettings &_gs) {
	char description[64];
	sprintf(description, "%-16s %2dx%-2d %3.0f%% %6s", 
			_gs.m_name, 
			_gs.m_numberOfRows, 
			_gs.m_numberOfColumns, 
			_gs.m_bombsRatio*100, 
			_gs.m_isTimed ? "yes" : "no"
		   );
	_os << description;
	return _os;
}
*/

void InitGameSettings(
		FGameSettings *gameSettings, 
		int id, 
		const char *name, 
		int numOfRows, 
		int numOfColumns, 
		float bombsRatio, 
		int isTimed, 
		int timeElapsed) {
	gameSettings->m_id = id;
	assert("Game Settings name MUST be <= 16 bytes!" && strlen(name)<=16);
	strcpy_s(gameSettings->m_name, 16, name);
	gameSettings->m_numberOfRows = numOfRows;
	gameSettings->m_numberOfColumns = numOfColumns;
	gameSettings->m_bombsRatio = bombsRatio;
	gameSettings->m_isTimed = isTimed;
	gameSettings->m_timeElapsed = timeElapsed;
	};

void PrintGameSettings(FGameSettings game_settings) {
	printf("%-16s %2dx%-2d %3.0f%% %6s",
			game_settings.m_name,
			game_settings.m_numberOfRows,
			game_settings.m_numberOfColumns,
			game_settings.m_bombsRatio*100,
			game_settings.m_isTimed ? "Yes" : "No"
			);
}
/*
Menu::Menu() {
	m_savePresets = nullptr;
};

Menu::~Menu() {

	if(m_savePresets) {
		delete[] m_savePresets;
	}
};
*/
void MainMenu(FMenu *menu) {

	if(menu->m_savePresets != NULL) {
		free(menu->m_savePresets);
		menu->m_savePresets = NULL;
	}
	menu->m_savePresets = LoadSaveGameList("./Data/save_game_list.dat", &menu->m_maxSaves);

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
			menu->m_savePresets ? COL_F_YELLOW "[2]" COL_BF_YELLOW "LOAD" : COL_F_EXTENDED_(100, 75, 0) "[2]LOAD",
			COL_F_YELLOW "[Q]" COL_BF_YELLOW "QUIT" COL_DEFAULT);

	printf(DEC_CORNER_BL);
	for(size_t i=0; i<41; i++){printf(DEC_LINE_HOR);}
	printf(DEC_CORNER_BR);
}


// ================ //
// === NEW GAME === //
// ================ //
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
			/*
			printf( 
				DEC_LINE_VERT 
				" " 
				COL_BF_YELLOW ASCII_MODE "[0" "%d" "] " "%d" DEC_MODE COL_DEFAULT 
				" " 
				DEC_LINE_VERT 
				"\n", i, gamePresets[i]);
			*/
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
			menu->m_currentPreset = gamePresets[value-'0'];
			tmpGrid = (FGrid*)malloc(sizeof(FGrid));
			/*
			tmpGrid = new Grid(
					4, 
					1, 
					m_currentPreset.m_numberOfRows,
					m_currentPreset.m_numberOfColumns, 
					m_currentPreset.m_bombsRatio,  
					m_currentPreset.m_isTimed,     
					m_currentPreset.m_timeElapsed
					);
					*/
			InitGrid(
					tmpGrid, 
					4, 
					1, 
					menu->m_currentPreset.m_numberOfRows, 
					menu->m_currentPreset.m_numberOfColumns, 
					menu->m_currentPreset.m_bombsRatio, 
					menu->m_currentPreset.m_isTimed, 
					menu->m_currentPreset.m_timeElapsed
					);
			break;
		}
	}while(value != 'b');

	return tmpGrid;
}


// ================= //
// === LOAD GAME === //
// ================= //
FGrid *LoadGame(FMenu *menu) {

	FGrid *tmpGrid = NULL;
	
	if(menu->m_savePresets) {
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

		for(size_t i=0; i<menu->m_maxSaves; i++) {
			printf(DEC_LINE_VERT " " COL_BF_YELLOW ASCII_MODE "[%02zu] ", i);
			PrintGameSettings(menu->m_savePresets[i]);
			printf(DEC_MODE COL_DEFAULT " " DEC_LINE_VERT "\n");
		}

		printf(DEC_CORNER_BL);
		for(size_t i=0; i<41; i++){printf(DEC_LINE_HOR);}
		printf(DEC_CORNER_BR);

		int value = 0;
		do{
			value = _getch();
			if(value >= '0' && value < (char)(menu->m_maxSaves+'0')){
				menu->m_currentPreset = menu->m_savePresets[value-'0'];
				tmpGrid = LoadGrid(&menu->m_currentPreset);
				break;
			}
		}while(value != 'b');
	}

	return tmpGrid;
}


// ================= //
// === SAVE GAME === //
// ================= //
int SaveGame(FMenu *menu, FGrid grid, FGameSettings *_preset /* = nullptr */) {
	
	int width = 
	GetNumOfColumns(grid) < 6 
		? 6 * GetColumnStride(grid) + 3 
		: GetNumOfColumns(grid) * GetColumnStride(grid) + 3;
	
	int height = GetNumOfRows(grid) * GetRowStride(grid) + GetStartRow(grid) + GetTopBorderSize(grid);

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
	if(!_preset) _preset = &menu->m_currentPreset;
	if(numSaves < _preset->m_id + 1) {
		_preset->m_id = numSaves;
	}
	offset = _preset->m_id;

	fseek(data, sizeof(FGameSettings)*offset, SEEK_SET);
	fwrite(_preset, sizeof(FGameSettings), 1, data);
	fclose(data);

	char path[256];
	sprintf(path, "./Data/save_%d.dat", _preset->m_id);

	data = fopen(path, "wb");
	if(!data) {
		printf(COL_BF_RED "ERROR: can't create %s\n" COL_DEFAULT, path);
		return false;
	}

	fwrite(&grid, sizeof(FGrid) - sizeof(thrd_t), 1, data);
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


// ==================== //
// === LOAD PRESETS === //
// ==================== //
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


// ============ //
// === LOAD === //
// ============ //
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
	sprintf(path, "./Data/save_%d.dat", _preset->m_id);
	
	FGrid *tmpGrid = NULL;
	FILE *data = fopen(path, "rb");
	if(data) {
		tmpGrid = (FGrid*)malloc(sizeof(FGrid));
		fread(tmpGrid, sizeof(FGrid)-sizeof(thrd_t), 1, data);
		fclose(data);
		StartCounter(tmpGrid, false);
	}

	thrd_sleep(&(struct timespec){.tv_nsec=500000000}, NULL);
	printf(CUR_LOAD);

	return tmpGrid;
}
// }
//-----------------------------------------------------------------------------

void PoolInputs(FMenu *_menu, FGrid *_grid);

// ============ //
// === MAIN === //
// ============ //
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
		
		EGridState gridState = GetGridState(*grid);
		if(gridState == WON || gridState == LOST) {

			printf(CUR_HIDE);
			printf(CUR_MOVE_TO, GetNumOfRows(*grid) * GetRowStride(*grid) + GetStartRow(*grid) + GetTopBorderSize(*grid), 1);

			for(size_t i=0; i<8; i++) {

				printf(DEC_LINE_VERT "%-*s" COL_F_YELLOW "%-*.*s" COL_BF_YELLOW "%-*.*s" COL_DEFAULT DEC_LINE_VERT "\r",
						GetOuterWidth(*grid) - 9,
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


// =================== //
// === POOL INPUTS === //
// =================== //
void PoolInputs(FMenu *menu, FGrid *grid) {

	int _curX = GetStartRow(*grid) + GetTopBorderSize(*grid);
	int _curY = GetStartColumn(*grid) + GetLeftBorderSize(*grid);
	printf(CUR_MOVE_TO, _curX, _curY);

	while(GetGridState(*grid) == NONE) {

		switch (_getch()) {

			case 224:

				switch(_getch()) {
					case 72:
						// UP
						if(_curX > GetStartRow(*grid) + GetTopBorderSize(*grid)) {
							_curX-=GetRowStride(*grid);
						}
						break;

					case 75:
						// LEFT
						if(_curY > GetStartColumn(*grid) + GetLeftBorderSize(*grid)) {
							_curY-=GetColumnStride(*grid);
						}
						break;

					case 77:
						// RIGHT
						if(_curY < GetNumOfColumns(*grid)*GetColumnStride(*grid) + GetStartColumn(*grid) - GetColumnStride(*grid)) {
							_curY+=GetColumnStride(*grid);
						}
						break;

					case 80:
						// DOWN
						if(_curX < GetNumOfRows(*grid)*GetRowStride(*grid) + GetStartRow(*grid) - GetRowStride(*grid)) {
							_curX+=GetRowStride(*grid);
						}
						break;
				}
				break;

			case 13:
				// ENTER
				printf(CUR_SAVE);
				EndGameConditions(_curX, _curY);
				printf(CUR_LOAD);
				StartCounter(grid, 1);
				break;

			case 's':
			case 'S':
				PauseCursorAndCounter(grid);
				SaveGame(menu, *grid, NULL);
				PauseCursorAndCounter(grid);
				break;

			case 'm':
			case 'M':
				QuitGrid(grid);
				break;

			default:
				// OTHER
				break;
		}

		printf(CUR_MOVE_TO, _curX, _curY);
	}

}


