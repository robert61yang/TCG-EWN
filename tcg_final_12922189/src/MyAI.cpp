#include "float.h"
#include "MyAI.h"
#include <algorithm>
#include <limits>
#include <cmath>
#include <cstdlib>
#include <climits>
#include <random>


//debug
#include <iostream>
#include <chrono>
#include <fstream>
int hash_search = 0;
int hash_hit = 0;
int collision = 0;
int star_cut = 0;
int cur_ply = 0;


#define INF std::numeric_limits<float>::max()
#define _INF std::numeric_limits<float>::min()
#define DEPTH 3
#define INF_DIST 999 
#define WIN 20	
#define LOSE -20
#define SEARCH_D 6
#define CUT_D 1

const auto target_duration = std::chrono::microseconds(8000000);



const int TABLE_SIZE = 1 << 28;

class HashEntry {
public:
    uint64_t key;
    float lower;
    float upper;
	float exact;
    int depth;
	

    HashEntry(uint64_t key, float lower = INF, float upper = INF, float exact = INF, int depth = 0)
        : key(key), lower(lower), upper(upper), depth(depth), exact(exact) {}
};

class HashTable {
private:
    HashEntry** table;

public:
    HashTable() {
        table = new HashEntry*[TABLE_SIZE]();
    }

    ~HashTable() {
        for (int i = 0; i < TABLE_SIZE; ++i) {
            if (table[i] != nullptr) {
                delete table[i];
            }
        }
        delete[] table;
    }

    int hashFunction(uint64_t key) {
        return key & ((1 << 28) - 1);
    }

    void insert(uint64_t key, float lower, float upper, float exact,int depth) {
        int index = hashFunction(key);


        // while (table[index] != nullptr) {
        //     index = (index + 1) % TABLE_SIZE;
        // }
       
        table[index] = new HashEntry(key, lower, upper, exact, depth);
    }

    
    HashEntry* search(uint64_t key) {
        int index = hashFunction(key);

        
        // while (table[index] != nullptr && table[index]->key != key) {
        //     index = (index + 1) % TABLE_SIZE;
        // }
        return table[index];
    }
	void refresh() {
		fprintf(stderr, "lets refresh\n");
        for (int i = 0; i < TABLE_SIZE; ++i) {
            if (table[i] != nullptr) {
                // delete table[i];
                // table[i] = nullptr; // Set the index to nullptr after deleting the entry
				fprintf(stderr, "Hash didnt clear\n");
				break;
            }
        }
    }
};

HashTable TT;


MyAI::MyAI(void){}

MyAI::~MyAI(void){}

void MyAI::Name(const char* data[], char* response)
{
	strcpy(response, "MyAI");
}

void MyAI::Version(const char* data[], char* response)
{
	strcpy(response, "1.0.0");
}

void MyAI::Time_setting(const char* data[], char* response)
{
	this->red_time = stoi(data[1]);
	this->blue_time = stoi(data[1]);
	strcpy(response, "1");
}

void MyAI::Board_setting(const char* data[], char* response)
{
	/***********/
	//ini_table();
	//TT.refresh();
	/***********/
	this->board_size = stoi(data[1]);
	this->red_piece_num = stoi(data[2]);
	this->blue_piece_num = stoi(data[2]);
	strcpy(response, "1");
}

void MyAI::Ini(const char* data[], char* response)
{
	// set color
	if(!strcmp(data[1], "R"))
	{
		this->color = RED;
	}
	else if(!strcmp(data[1], "B"))
	{
		this->color = BLUE;
	}

	char position[15];
	this->Init_board_state(position);

	sprintf(response, "%c%c %c%c %c%c %c%c %c%c %c%c", position[0], position[1], position[2], position[3],
													   position[4], position[5], position[6], position[7],
													   position[8], position[9], position[10], position[11]);

}

void MyAI::Get(const char* data[], char* response)
{
	// set color
	if(!strcmp(data[1], "R"))
	{
		this->color = RED;
	}
	else if(!strcmp(data[1], "B"))
	{
		this->color = BLUE;
	}

	// set dice & board
	this->dice = stoi(data[2]);
	char position[25];
	sprintf(position, "%s%s%s%s%s%s%s%s%s%s%s%s", data[3], data[4], data[5], data[6], data[7], data[8], 
												  data[9], data[10], data[11], data[12], data[13], data[14]);
	this->Set_board(position);

	// generate move
	char move[4];
	this->Generate_move(move);
	sprintf(response, "%c%c %c%c", move[0], move[1], move[2], move[3]);
}

void MyAI::Exit(const char* data[], char* response)
{
	fprintf(stderr, "Bye~\n");
}

// *********************** AI FUNCTION *********************** //

void MyAI::Init_board_state(char* position)
{
	int order[PIECE_NUM] = {0, 1, 2, 3, 4, 5};
	string red_init_position = "A1B1C1A2B2A3";
	string blue_init_position = "E3D4E4C5D5E5";

	// assign the initial positions of your pieces in random order
	for(int i = 0; i < PIECE_NUM; i++)
	{
		int j = rand() % (PIECE_NUM - i) + i;
		int tmp = order[i];
		order[i] = order[j];
		order[j] = tmp;
	}

	for(int i = 0; i < PIECE_NUM; i++)
	{
		if(this->color == RED)
		{
			position[order[i] * 2] = red_init_position[i * 2];
			position[order[i] * 2 + 1] = red_init_position[i * 2 + 1];
		}
		else if(this->color == BLUE)
		{
			position[order[i] * 2] = blue_init_position[i * 2];
			position[order[i] * 2 + 1] = blue_init_position[i * 2 + 1];
		}
	}
}

void MyAI::Set_board(char* position)
{
	memset(this->board, 0, sizeof(this->board));
	memset(this->blue_exist, 1, sizeof(this->blue_exist));
	memset(this->red_exist, 1, sizeof(this->red_exist));
	this->blue_piece_num = PIECE_NUM;
	this->red_piece_num = PIECE_NUM;

	int lost_piece_num = 0;
	for(int i = 0; i < PIECE_NUM * 2; i++)
	{
		int index = i * 2 - lost_piece_num;

		// the piece does not exist
		while(position[index] == '0')
		{
			index = i * 2 - lost_piece_num + 1;
			lost_piece_num++;
			// blue
			if(i < PIECE_NUM) 
			{
				this->blue_piece_num --;
				this->blue_exist[i] = 0;
			}
			// red
			else 
			{
				this->red_piece_num --;
				this->red_exist[i - PIECE_NUM] = 0;
			}
			i += 1;
		}
		// 1~6: blue pieces; 7~12: red pieces
		if (i < PIECE_NUM * 2)
		{
			this->board[position[index + 1] - '1'][position[index] - 'A'] = i + 1;
		}
	}
	fprintf(stderr, "\nThe current board:\n");
	this->Print_chessboard();
}

void MyAI::Print_chessboard()
{
	fprintf(stderr, "\n");
	// 1~6 represent blue pieces; A~F represent red pieces
	for(int i = 0;i < BOARD_SIZE; i++)
	{
		fprintf(stderr, "<%d>   ", i + 1);
		for(int j = 0;j < BOARD_SIZE; j++)
		{
			if(this->board[i][j] <= PIECE_NUM) fprintf(stderr, "%d  ", this->board[i][j]);
			else fprintf(stderr, "%c  ", 'A' + (this->board[i][j] - 7)); 
		}
		fprintf(stderr, "\n");
	}
	fprintf(stderr, "\n     ");
	for (int i = 0;i < BOARD_SIZE; i++)
	{
		fprintf(stderr, "<%c>", 'A' + i);
	}
	fprintf(stderr, "\n\n");
	fprintf(stderr, "The number of blue pieces: %d\nThe number of red pieces: %d\n", this->blue_piece_num, this->red_piece_num);
}


void MyAI::Generate_move(char* move)
{
	fprintf(stderr, "hash %d %d %d\n", hash_hit , hash_search, collision);
	fprintf(stderr, "star_cut %d\n", star_cut);
	int result[100];
	// get legal moves
	int move_count = this->get_legal_move(result);
	auto start_time = std::chrono::high_resolution_clock::now();
	int k = this->search(this->color, result, move_count);
	auto end_time = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
	//fprintf(stderr, "%lld\n", duration.count());
	int piece = result[k * 3];
	int start_point = result[k * 3 + 1]; 
	int end_point = result[k * 3 + 2];
	// randomly choose a legal move
	// int rand_move = rand() % move_count;
	// int piece = result[rand_move * 3];
	// int start_point = result[rand_move * 3 + 1];
	// int end_point = result[rand_move * 3 + 2];
	sprintf(move, "%c%c%c%c", 'A' + start_point % BOARD_SIZE, '1' + start_point / BOARD_SIZE, 'A' + end_point % BOARD_SIZE, '1' + end_point / BOARD_SIZE);
	this->Make_move(piece, start_point, end_point);
	// print the result
	fprintf(stderr, "============================\nMy result:\n");
	if(piece <= PIECE_NUM) fprintf(stderr, "Blue piece %d: (%c%c) -> (%c%c)\n", piece, move[0], move[1], move[2], move[3]);
	else fprintf(stderr, "Red piece %d: (%c%c) -> (%c%c)\n", piece - PIECE_NUM, move[0], move[1], move[2], move[3]);
	this->Print_chessboard();
	fprintf(stderr, "============================\n");
}

// get all legal moves
int MyAI::get_legal_move(int* result)
{
	int src, dst[3];
	int movable_piece;
	int move_count = 0;
	int result_count = 0;

	if(this->color == BLUE)
	{
		// the corresponding piece is alive
		if(this->blue_exist[this->dice - 1])
		{
			movable_piece = this->dice;
			move_count = this->referee(movable_piece, &src, dst);
			for(int i = result_count; i < result_count + move_count; i++) 
			{
				result[i * 3] = movable_piece;
				result[i * 3 + 1] = src;
				result[i * 3 + 2] = dst[i];
			}
			result_count += move_count;
		}
		// the corresponding piece does not exist
		else
		{
			// seeking for the next-higher piece
			for(int i = this->dice; i <= PIECE_NUM; ++i)
			{
				if(this->blue_exist[i - 1])
				{
					movable_piece = i;
					move_count = this->referee(movable_piece, &src, dst);
					int index = 0;
					for(int j = result_count; j < result_count + move_count; j++, index++) 
					{
						result[j * 3] = movable_piece;
						result[j * 3 + 1] = src;
						result[j * 3 + 2] = dst[index];
					}
					result_count += move_count;
					break;
				}
			}
			// seeking for the next-lower piece
			for(int i = this->dice; i >= 1; --i)
			{
				if(this->blue_exist[i - 1])
				{
					movable_piece = i;
					move_count = this->referee(movable_piece, &src, dst);
					int index = 0;
					for(int j = result_count; j < result_count + move_count; j++, index++) 
					{
						result[j * 3] = movable_piece;
						result[j * 3 + 1] = src;
						result[j * 3 + 2] = dst[index];
					}
					result_count += move_count;
					break;
				}
			}
		}
	}

	else if(this->color == RED)
	{
		// the corresponding piece is alive
		if(this->red_exist[this->dice - 1])
		{
			movable_piece = this->dice + PIECE_NUM;
			move_count = this->referee(movable_piece, &src, dst);
			for(int i = result_count; i < result_count + move_count; i++) 
			{
				result[i * 3] = movable_piece;
				result[i * 3 + 1] = src;
				result[i * 3 + 2] = dst[i];
			}
			result_count += move_count;
		}
		// the corresponding piece does not exist
		else
		{
			// seeking for the next-higher piece
			for(int i = this->dice; i <= PIECE_NUM; ++i)
			{
				if(this->red_exist[i - 1])
				{
					movable_piece = i + PIECE_NUM; 
					move_count = this->referee(movable_piece, &src, dst);
					int index = 0;
					for(int j = result_count; j < result_count + move_count; j++, index++) 
					{
						result[j * 3] = movable_piece;
						result[j * 3 + 1] = src;
						result[j * 3 + 2] = dst[index];
					}
					result_count += move_count;
					break;
				}
			}
			// seeking for the next-lower piece
			for(int i = this->dice; i >= 1; --i)
			{
				if(this->red_exist[i - 1])
				{
					movable_piece = i + PIECE_NUM; 
					move_count = this->referee(movable_piece, &src, dst);
					int index = 0;
					for(int j = result_count; j < result_count + move_count; j++, index++) 
					{
						result[j * 3] = movable_piece;
						result[j * 3 + 1] = src;
						result[j * 3 + 2] = dst[index];
					}
					result_count += move_count;
					break;
				}
			}			
		}		
	}
	return result_count;
}

// get possible moves of the piece
int MyAI::referee(int piece, int* src, int* dst)
{
	for(int i = 0; i < BOARD_SIZE; i++)
	{
		for(int j = 0; j < BOARD_SIZE; j++)
		{
			if(this->board[i][j] == piece)
			{
				*src = i * BOARD_SIZE + j;
			}
		}
	}
	// blue piece
	if(piece <= PIECE_NUM) 
	{
		// the piece is on the leftmost column
		if(*src % BOARD_SIZE == 0)
		{
			dst[0] = *src - BOARD_SIZE; // up
			return 1;
		}
		// the piece is on the uppermost row
		else if(*src < BOARD_SIZE)
		{
			dst[0] = *src - 1; // left
			return 1;
		}
		else
		{
			dst[0] = *src - 1; // left
			dst[1] = *src - BOARD_SIZE; // up
			dst[2] = *src - BOARD_SIZE - 1; // upper left
			return 3;
		}
	}

	// red piece
	else
	{
		// the piece is on the rightmost column
		if(*src % BOARD_SIZE == 4)
		{
			dst[0] = *src + BOARD_SIZE; // down
			return 1;
		}
		// the piece is on the downmost row
		else if(*src >= BOARD_SIZE * (BOARD_SIZE - 1))
		{
			dst[0] = *src + 1; // right
			return 1;
		}
		else
		{
			dst[0] = *src + 1; // right
			dst[1] = *src + BOARD_SIZE; // down
			dst[2] = *src + BOARD_SIZE + 1; // bottom right
			return 3;
		}
	}	
}

void MyAI::Make_move(const int piece, const int start_point, const int end_point)
{
	int start_row = start_point / BOARD_SIZE;
	int start_col = start_point % BOARD_SIZE;
	int end_row = end_point / BOARD_SIZE;
	int end_col = end_point % BOARD_SIZE;

	this->board[start_row][start_col] = 0;

	// there has another piece on the target sqaure
	if(this->board[end_row][end_col] > 0)
	{
		if(this->board[end_row][end_col] <= PIECE_NUM)
		{
			this->blue_exist[this->board[end_row][end_col] - 1] = 0;
			this->blue_piece_num--;
		}
		else
		{
			this->red_exist[this->board[end_row][end_col] - 7] = 0;
			this->red_piece_num--;			
		}
	}
	this->board[end_row][end_col] = piece;
}

int trans_location(int row, int col){
	return row * BOARD_SIZE + col;
}

uint64_t MyAI::make_key(){
	uint64_t key = c[this->color];
	for(int i = 0; i < BOARD_SIZE; i++){
		for(int j = 0; j < BOARD_SIZE; j++){
			if(this->board[i][j] > 0){
				int location = trans_location(i, j);
				int piece = this->board[i][j];
				key = key ^ s[piece][location];
			}
		}
	}
	return key;
}

bool MyAI::is_over() {
    if (this->red_piece_num == 0 || this->blue_piece_num == 0) return true;
    if (this->board[4][4] > PIECE_NUM) return true;  //red to goal
    if (this->board[0][0] <= PIECE_NUM && this->board[0][0] != 0) return true; //blue to gaol
    return false;
}

int shortest_distance(int row, int col, int player) { // distance to goal
    if (player == -1) return INF_DIST;
    if (player == BLUE) return std::max(row, col);
    return std::max(BOARD_SIZE - row - 1, BOARD_SIZE - col - 1);
}

float MyAI::greedy(int player) {
    int min_dist[2] = {INF_DIST, INF_DIST};
	for(int i = 0; i < BOARD_SIZE; i++){
		for(int j = 0; j < BOARD_SIZE; j++){
			if(this->board[i][j] > 0){
				int rb = -1;
				if(this->board[i][j] <= PIECE_NUM) rb = BLUE;
				else rb = RED;
				int dist = shortest_distance(i, j, rb);
				if(min_dist[rb] > dist) min_dist[rb] = dist;
			}
		}
	}
    if (player == BLUE){
		//if(min_dist[RED] <= 1) return min_dist[RED] - min_dist[BLUE] * 1.25;
		return min_dist[RED] - min_dist[BLUE];
	}
	//if(min_dist[BLUE] <= 1) return min_dist[BLUE] - min_dist[RED] * 1.25;
    return min_dist[BLUE] - min_dist[RED];
}

int MyAI::search(int player, int* result, int move_count)
{

	auto start_time = std::chrono::steady_clock::now();
	cur_ply += 1;
	int depth = 5;
	int choice = -1;
	float best = -100000;
	while(1){
		for(int i = 0; i < move_count; i++){
			MyAI board = this->copy();
			int piece = result[i * 3];
			int start_point = result[i * 3 + 1];
			int end_point = result[i * 3 + 2];
			board.Make_move(piece, start_point, end_point);
			board.change_player();
			float t = board.G3(player, _INF, INF, depth);
			if(t > best){
				best = t; 
				choice = i;
			}
			if(std::chrono::steady_clock::now() - start_time > target_duration) return choice;
		}
		if(cur_ply >= 0) return choice;
		depth += 1;
	}
	return choice;
}

// int MyAI::search(int player, int* result, int move_count)
// {
// 	int choice = -1;
// 	float best = -100000;
// 	for(int i = 0; i < move_count; i++){
// 		MyAI board = this->copy();
// 		int piece = result[i * 3];
// 		int start_point = result[i * 3 + 1];
// 		int end_point = result[i * 3 + 2];
// 		board.Make_move(piece, start_point, end_point);
// 		board.change_player();
// 		float t = board.G3(player, _INF, INF, SEARCH_D);
// 		if(t > best){
// 			best = t; 
// 			choice = i;
// 		}
// 	}
// 	return choice;
// }


float MyAI::F3(int player, float alpha, float beta, int depth) 
{	
	hash_search += 1;
	/********hash hit********/
	uint64_t key = this->make_key();
	HashEntry* entry = TT.search(key);
	//if(entry != nullptr && entry->key != key) collision += 1;
	if(entry != nullptr && entry->key == key){
		hash_hit += 1;
		if(depth - entry->depth < CUT_D){
			if(entry->exact != INF) return entry->exact;
			else if(entry->lower == INF && entry->upper != INF) return entry->upper;
			else if(entry->upper == INF && entry->lower != INF) return entry->lower;
			else if(entry->lower != INF && entry->upper != INF) return round(((entry->lower + entry->upper) / 2) * 100) / 100;
		}
	}
	/*********************/
	float m = _INF;
	if(this->is_over()){ //game over 
		if(this->red_piece_num == 0) return player == BLUE ? WIN : LOSE;
		if(this->blue_piece_num == 0) return player == RED ? WIN : LOSE;
		if(this->board[4][4] > PIECE_NUM) return player == RED ? WIN : LOSE;
		if(this->board[0][0] <= PIECE_NUM && this->board[0][0] != 0) return player == BLUE ? WIN : LOSE;
	}else if(depth < 1){ // depth = 0
		return this->greedy(player);
	}else{
		float t = this->star1_F3(player, std::max(alpha, m), beta, depth - 1);
		if(t > m) m = t;
		if(m >= beta){
			/*insert lower*/
			HashEntry* entry = TT.search(key);
			if(entry != nullptr && entry->key == key) TT.insert(key, m, entry->upper, entry->exact, depth);
			else TT.insert(key, m, INF, INF ,depth);
			/**************/
			return m;
		}
	}
	if(m > alpha){
			/*insert exact*/
			HashEntry* entry = TT.search(key);
			if(entry != nullptr && entry->key == key) TT.insert(key, entry->lower, entry->upper, m, depth);
			else TT.insert(key, INF, INF, m , depth);
			/**************/
	}else{
		/*insert upper*/
		HashEntry* entry = TT.search(key);
		if(entry != nullptr && entry->key == key) TT.insert(key, entry->lower, m, entry->exact, depth);
		else TT.insert(key, INF, m, INF, depth);
		/***************/
	}
	return m;
}

float MyAI::G3(int player, float alpha, float beta, int depth) // p->board info
{
	hash_search += 1;
	/********hash hit********/
	uint64_t key = this->make_key();
	HashEntry* entry = TT.search(key);
	//if(entry != nullptr && entry->key != key) collision += 1;
	if(entry != nullptr && entry->key == key){
		hash_hit += 1;
		if(depth - entry->depth < CUT_D){
			if(entry->exact != INF) return entry->exact;
			else if(entry->lower == INF && entry->upper != INF) return entry->upper;
			else if(entry->upper == INF && entry->lower != INF) return entry->lower;
			else if(entry->lower != INF && entry->upper != INF) return round(((entry->lower + entry->upper) / 2) * 100) / 100;
		}
	}
	/*********************/
	//fprintf(stderr, "G %d\n", depth);
	float m = INF;
	if(this->is_over()){ //game over 
		if(this->red_piece_num == 0) return player == BLUE ? WIN : LOSE;
		if(this->blue_piece_num == 0) return player == RED ? WIN : LOSE;
		if(this->board[4][4] > PIECE_NUM) return player == RED ? WIN : LOSE;
		if(this->board[0][0] <= PIECE_NUM && this->board[0][0] != 0) return player == BLUE ? WIN : LOSE;
	}else if(depth < 1){ // depth = 0
		return this->greedy(player);
	}else{
		float t = this->star1_G3(player, alpha, std::min(beta, m), depth - 1);
		if(t < m) m = t;
		if(m <= alpha) {
			/*insert upper*/
			HashEntry* entry = TT.search(key);
			if(entry != nullptr && entry->key == key) TT.insert(key, entry->lower, m, entry->exact, depth);
			else TT.insert(key, INF, m, INF, depth);
			/***************/
			return m;
		}
	}
	if(m < beta){
		/*insert exact*/
		HashEntry* entry = TT.search(key);
		if(entry != nullptr && entry->key == key) TT.insert(key, entry->lower, entry->upper, m, depth);
		else TT.insert(key, INF, INF, m , depth);
		/**************/
	}else{
		/*insert lower*/
		HashEntry* entry = TT.search(key);
		if(entry != nullptr && entry->key == key) TT.insert(key, m, entry->upper, entry->exact, depth);
		else TT.insert(key, m, INF, INF ,depth);
		/**************/
	}
	return m;
}

float MyAI::star1_F3(int player, float alpha, float beta, int depth)
{
	float vmax = WIN;
	float vmin = LOSE;
	float vsum = 0;
	float A = PIECE_NUM * (alpha - vmax) + vmax;
	float B = PIECE_NUM * (beta - vmin) + vmin;
	float m = vmin;
	float M = vmax;
	float score[6];
	int choice = 0;
	int alive_piece = (this->color == RED) ? red_piece_num : blue_piece_num;
	for(int i = 0; i < alive_piece; i++){
		if(this->color == RED) while(red_exist[choice] == false) choice += 1;
		else while(blue_exist[choice] == false) choice += 1;
		this->change_dice(choice + 1);
		int result[100];
		int move_count = this->get_legal_move(result);
		int piece = result[0];
		int start_point = result[1];
		int end_point = result[2];
		MyAI b = this->copy();
		b.Make_move(piece, start_point, end_point);
		b.change_player();
		float t = _INF;
		t = std::max(t, b.G3(player, std::max(A, vmin), std::min(B, vmax), depth));
		for(int j = 1; j < move_count; j++){
			//if(t >= beta) break;
			piece = result[j * 3];
			start_point = result[j * 3 + 1];
			end_point = result[j * 3 + 2];
			MyAI board = this->copy();
			board.Make_move(piece, start_point, end_point);
			board.change_player();
			//
			float k = board.G3(player, t, t + 0.01, depth);
			if(k > t){// failed high
				if(depth < 3 || k >= beta) {
					star_cut += 1;
					t = k;
				}
				//else k = board.G3(player, std::max(A, vmin), std::min(B, vmax), depth);
				else k = board.G3(player, std::max(std::max(A, vmin), k), std::min(B, vmax), depth);
			}
			//
			//float k = board.G3(player, std::max(A, vmin), std::min(B, vmax), depth);
			if(k > t) t = k;
		}
		m = m + (t - vmin) / PIECE_NUM;
		M = M + (t - vmax) / PIECE_NUM;
		if(t >= B) return m;
		if(t <= A) return M;
		score[choice] = t;
		A = A + vmax - t;
		B = B + vmin - t;
		choice += 1;
	}
	for(int i = 0; i < PIECE_NUM; i++){
		if(this->color == RED){
			if(red_exist[i]) vsum += score[i];
			else{
				int left = i - 1;
				int right = i + 1;
				while(left > -1 && red_exist[left] == false) left -= 1;
				while(right < 6 && red_exist[right] == false) right += 1;
				if(left == -1) vsum += score[right];
				else if(right == 6) vsum += score[left];
				else vsum += std::max(score[left], score[right]);
			}
		}else{
			if(blue_exist[i]) vsum += score[i];
			else{
				int left = i - 1;
				int right = i + 1;
				while(left > -1 && blue_exist[left] == false) left -= 1;
				while(right < 6 && blue_exist[right] == false) right += 1;
				if(left == -1) vsum += score[right];
				else if(right == 6) vsum += score[left];
				else vsum += std::max(score[left], score[right]);
			}
		}
	}
	return round((vsum / PIECE_NUM) * 100) / 100;
}
float MyAI::star1_G3(int player, float alpha, float beta, int depth)
{
	float vmax = WIN;
	float vmin = LOSE;
	float vsum = 0;
	float A = PIECE_NUM * (alpha - vmax) + vmax;
	float B = PIECE_NUM * (beta - vmin) + vmin;
	float m = vmin;
	float M = vmax;
	float score[6];
	int choice = 0;
	int alive_piece = (this->color == RED) ? red_piece_num : blue_piece_num;
	for(int i = 0; i < alive_piece; i++){
		if(this->color == RED) while(red_exist[choice] == false) choice += 1;
		else while(blue_exist[choice] == false) choice += 1;
		this->change_dice(choice + 1);
		int result[100];
		int move_count = this->get_legal_move(result);
		int piece = result[0];
		int start_point = result[1];
		int end_point = result[2];
		MyAI b = this->copy();
		b.Make_move(piece, start_point, end_point);
		b.change_player();
		float t = INF;
		t = std::min(t, b.F3(player, std::max(A, vmin), std::min(B, vmax), depth));
		for(int j = 1; j < move_count; j++){
			//if(t <= alpha) break;
			piece = result[j * 3];
			start_point = result[j * 3 + 1];
			end_point = result[j * 3 + 2];
			MyAI board = this->copy();
			board.Make_move(piece, start_point, end_point);
			board.change_player();
			//
			float k = board.F3(player, t - 0.01, t, depth);
			if(k < t){
				if(depth < 3 || k <= alpha){
					t = k;
					star_cut += 1;
				}
				//else k = board.F3(player, std::max(A, vmin), std::min(B, vmax), depth);
				else k = board.F3(player, std::max(A, vmin), std::min(std::min(B, vmax), k), depth);
			}
			//
			//float k = board.F3(player, std::max(A, vmin), std::min(B, vmax), depth);
			if(k < t) t = k;
		}
		m = m + (t - vmin) / PIECE_NUM;
		M = M + (t - vmax) / PIECE_NUM;
		if(t >= B) return m;
		if(t <= A) return M;
		score[choice] = t;
		A = A + vmax - t;
		B = B + vmin - t;
		choice += 1;
	}
	for(int i = 0; i < PIECE_NUM; i++){
		if(this->color == RED){
			if(red_exist[i]) vsum += score[i];
			else{
				int left = i - 1;
				int right = i + 1;
				while(left > -1 && red_exist[left] == false) left -= 1;
				while(right < 6 && red_exist[right] == false) right += 1;
				if(left == -1) vsum += score[right];
				else if(right == 6) vsum += score[left];
				else vsum += std::min(score[left], score[right]);
			}
		}else{
			if(blue_exist[i]) vsum += score[i];
			else{
				int left = i - 1;
				int right = i + 1;
				while(left > -1 && blue_exist[left] == false) left -= 1;
				while(right < 6 && blue_exist[right] == false) right += 1;
				if(left == -1) vsum += score[right];
				else if(right == 6) vsum += score[left];
				else vsum += std::min(score[left], score[right]);
			}
		}
	}
	return round((vsum / PIECE_NUM) * 100) / 100;
}

