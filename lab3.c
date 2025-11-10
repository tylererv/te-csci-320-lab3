#include <stdio.h>
#include <pthread.h>
#include <stdlib.h>
#include "lab3.h"

extern int **sudoku_board;
int *worker_validation;

void *runner(void *param);

int** read_board_from_file(char* filename){
    //Open The File
    FILE* file = fopen(filename, "r");
    
    //If File cannot be openend, send error and return a Null
    if (file == NULL) {
        printf("Error: Could not open file %s\n", filename);
        return NULL;
    }

    //Allocate Memory for board
    sudoku_board = (int**)malloc(sizeof(int*) * ROW_SIZE);
    
    //If memory allocation fails return a Null 
    if (sudoku_board == NULL) {
        printf("Error: Malloc failed for board rows\n");
        fclose(file);
        return NULL;
    }

    for (int row = 0; row < ROW_SIZE; row++) {
        sudoku_board[row] = (int*)malloc(sizeof(int) * COL_SIZE);
        if (sudoku_board[row] == NULL) {
             printf("Error: Malloc failed for board col at row %d\n", row);
             fclose(file);
             return NULL;
        }
    }

    //Assign board csv values to board
    for (int row = 0; row < ROW_SIZE; row++) {
        for (int col = 0; col < COL_SIZE; col++) {
            int num_read = fscanf(file, "%d,", &sudoku_board[row][col]);
            
            if (num_read != 1) {
                printf("Error: File format error or read error at row %d, col %d\n", row, col);
                fclose(file);
                return NULL;
            }
        }
    }
    
    fclose(file);
    
    return sudoku_board;
}

int is_board_valid(){
    // allocates memory for global variable
    worker_validation = (int*)malloc(sizeof(int) * NUM_OF_THREADS);
    if (worker_validation == NULL) {
        printf("Error: Malloc failed for worker_validation array\n");
        return 0;
    }

    pthread_t* tid = (pthread_t*)malloc(sizeof(pthread_t) * NUM_OF_THREADS);
        
    param_struct* params = (param_struct*)malloc(sizeof(param_struct) * NUM_OF_THREADS);

    int thread_index = 0;

    //Creates 27 threads
    
    //Threads for handling Rows
    for (int i = 0; i < ROW_SIZE; i++) {
        params[thread_index].id = thread_index; 
        params[thread_index].starting_row = i;
        params[thread_index].starting_col = 0;
        params[thread_index].ending_row = i + 1;
        params[thread_index].ending_col = COL_SIZE;
        
        pthread_create(&tid[thread_index], NULL, runner, &params[thread_index]);
        thread_index++;
    }

    //Threads for handling columns
    for (int i = 0; i < COL_SIZE; i++) {
        params[thread_index].id = thread_index; 
        params[thread_index].starting_row = 0;
        params[thread_index].starting_col = i;
        params[thread_index].ending_row = ROW_SIZE;
        params[thread_index].ending_col = i + 1;
        
        pthread_create(&tid[thread_index], NULL, runner, &params[thread_index]);
        thread_index++;
    }

    //Threads for handling subgrids
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            params[thread_index].id = thread_index; 
            params[thread_index].starting_row = i * 3;
            params[thread_index].starting_col = j * 3;
            params[thread_index].ending_row = (i * 3) + 3;
            params[thread_index].ending_col = (j * 3) + 3;
            
            pthread_create(&tid[thread_index], NULL, runner, &params[thread_index]);
            thread_index++;
        }
    }

    //Join thread back to process
    for (int i = 0; i < NUM_OF_THREADS; i++) {
        pthread_join(tid[i], NULL);
    }
    
    //Checks if any threads wrote errors to their index
    for (int i = 0; i < NUM_OF_THREADS; i++) {
        if (worker_validation[i] == 0) {
            free(tid);
            free(params);
            free(worker_validation);
            
            return 0;
        }
    }

    free(tid);
    free(params);
    free(worker_validation);

    return 1;
}

void *runner(void *param){
    param_struct* data = (param_struct*)param;
    
    int s_row = data->starting_row;
    int s_col = data->starting_col;
    int e_row = data->ending_row;
    int e_col = data->ending_col;
    int id = data->id;

    int check_array[10] = {0};

    for (int row = s_row; row < e_row; row++) {
        for (int col = s_col; col < e_col; col++) {
            
            //gets Number from board
            int val = sudoku_board[row][col];
            
            if (val < 1 || val > 9) {
                worker_validation[id] = 0;
                pthread_exit(NULL);
            }
            
            //If there are duplicates section is invalid
            if (check_array[val] == 1) {
                worker_validation[id] = 0;
                pthread_exit(NULL);
            }
            
            check_array[val] = 1;
        }
    }

    worker_validation[id] = 1;
    pthread_exit(NULL);
}