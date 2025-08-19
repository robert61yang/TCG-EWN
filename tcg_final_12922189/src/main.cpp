#include <stdio.h>
#include <string.h>
#include "MyAI.h"
#include <climits>
#include <random>

uint64_t s[12][25];
uint64_t c[2];

void ini_table()
{
	std::random_device rd;  
	std::mt19937_64 gen(rd()); 
    std::uniform_int_distribution<uint64_t> distribution(0, std::numeric_limits<uint64_t>::max());

	for(int i = 0; i < 2 ; i++){
		//c[i] = arc4random_uniform(UINT_MAX);
		c[i] = distribution(gen);
	}

	for(int i = 0 ; i < 12 ; i++){
		for(int j = 0 ; j < 25 ; j ++){
			//s[i][j] = arc4random_uniform(UINT_MAX);
			s[i][j] = distribution(gen);
		}
	}
}

int main(){
  srand(time(NULL));
  char read[1024], write[1024], output[2048], *token;
  const char *data[20];
  bool isFailed;
  MyAI myai;
  do{
    ini_table();
    // read command
    fgets(read, 1024, stdin);
    fprintf(stderr, "%s", read);
    // remove newline(\n)
    read[strlen(read) - 1] = '\0';
    // get command name
    token = strtok(read, " ");
    // get command data
    int i = 0;
    while(token != NULL){
      data[i++] = token;
      token = strtok(NULL, " ");
    }
    // empty the char array
    write[0] = '\0'; 

    if (!strcmp(data[0], "name"))
    {
        myai.Name(data, write);
    }
    else if (!strcmp(data[0], "version"))
    {
        myai.Version(data, write);
    }
    else if (!strcmp(data[0], "time_setting"))
    {
        myai.Time_setting(data, write);
    }
    else if (!strcmp(data[0], "board_setting"))
    {
        myai.Board_setting(data, write);
    }
    else if (!strcmp(data[0], "ini"))
    {
        myai.Ini(data, write);
    }
    else if (!strcmp(data[0], "get"))
    {
        myai.Get(data, write);
    }
    else if (!strcmp(data[0], "exit"))
    {
        myai.Exit(data, write);
        break;
    }

    sprintf(output, "%s\n", write);

    fprintf(stdout, "%s", output);
    fprintf(stderr, "%s", output);
    // important, do not delete
    fflush(stdout);
    fflush(stderr);

  }while(true);

  return 0;
}
