#ifndef MYAI_INCLUDED
#define MYAI_INCLUDED 

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <string>

using std::stoi;
using std::string;

#define RED 0
#define BLUE 1
#define BOARD_SIZE 5
#define PIECE_NUM 6
#define COMMAND_NUM 7

extern uint64_t s[12][25];
extern uint64_t c[2];

class MyAI  
{
	const char* commands_name[COMMAND_NUM] = {
		"name",
		"version",
		"time_setting",
		"board_setting",
		"ini",
		"get",
		"exit"
	};
public:
	MyAI(void);
	~MyAI(void);

	// commands
	void Name(const char* data[], char* response);
	void Version(const char* data[], char* response);
	void Time_setting(const char* data[], char* response);
	void Board_setting(const char* data[], char* response);
	void Ini(const char* data[], char* response);
	void Get(const char* data[], char* response);
	void Exit(const char* data[], char* response);

	
	void change_player(){
		if(color == RED) color = BLUE;
		else color = RED;
	};
	MyAI copy(){
		return MyAI(*this);
	};
	void change_dice(int k){
		dice = k;
	};

	int get_legal_move(int* result); 
	void Make_move(const int piece, const int start_point, const int end_point);
	
	float greedy(int player);
	int search(int player, int* result, int move_count);
	float F3(int player, float alpha, float beta, int depth);
	float G3(int player, float alpha, float beta, int depth); 
	float star0_F3(int player, float alpha, float beta, int depth);
	float star0_G3(int player, float alpha, float beta, int depth);
	float star1_F3(int player, float alpha, float beta, int depth);
	float star1_G3(int player, float alpha, float beta, int depth);
	bool is_over();
	uint64_t make_key();

private:
	bool red_exist[PIECE_NUM], blue_exist[PIECE_NUM];
	int color;
	int red_time, blue_time;
	int board_size;
	int dice;
	int board[BOARD_SIZE][BOARD_SIZE];
	int red_piece_num, blue_piece_num;

	// Board
	void Init_board_state(char* position);
	void Set_board(char* position);
	void Print_chessboard();
	void Generate_move(char* move);
	
	
	int referee(int piece, int* src, int* dst);
	

};



#endif