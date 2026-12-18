#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define DEAD_CHAR '-'
#define ALIVE_CHAR '*'

typedef enum { DEAD, ALIVE } Cell;

typedef struct {
    int rows;
    int cols;
    int generation;    /* steps taken since the board was created or edited */
    Cell **cells;
} Board;


/* Creates a rows x cols board with every cell DEAD.
   Returns: 1 = success, 0 = out of memory, -1 = invalid size */

int create_board(Board *board, int rows, int cols){
    int row, col, i;

    /* a board needs at least 1 row and 1 column */
    if (rows <=0 || cols<= 0) {
        return -1;
    }

    /* the "index page": one Cell pointer for each row */
    board->cells = malloc(rows * sizeof(Cell *));
    if (board->cells == NULL) {
        return 0;
    }

    /* create the "sheets": one array of cells for each row */
    for(row=0; row < rows; row++){
        board->cells[row] = malloc(cols * sizeof(Cell));
        
        if (board->cells[row] == NULL){     /*since memory can run out in between say memory runs out on row 2 of 5*/

            /* undo: free the rows already created (0 to row-1) */
            for(i = 0; i < row; i++){
                free(board->cells[i]);
            }
            
            /* then free the index page itself */
            free(board->cells);
            return 0;  /* Return 0 reports error: out of memory*/
        }

        /* malloc memory holds garbage, so make every cell DEAD */
        for (col = 0; col < cols; col++) {
            board->cells[row][col] = DEAD;

        }
    }
    /* everything worked, so now store the size */
    board->rows = rows;
    board->cols = cols;
    board->generation=0;
    return 1;
}


/*Gives back all memory used by the board, then marks it empty*/
void free_board(Board *board){
    int row;

    /* free each row (the "sheets") */
    for(row=0; row<board->rows; row++){
        free(board->cells[row]);
    }

    /* free the index page itself, after the rows */
    free(board->cells);

    /* reset the board so it can't be used by mistake */
    board->cells = NULL;
    board->rows = 0;
    board->cols = 0;
}

/* Counts the live cells on the board */
int count_alive(const Board *board){
    int row, col;
    int count = 0;
    for(row=0; row<board->rows; row++){
        for(col=0; col<board->cols; col++){
            if(board->cells[row][col] == ALIVE){
                count++;
               
            }
        }
    }
    return count;
}


/* Prints the board to the screen: 
    ALIVE_CHAR for live cells,
    DEAD_CHAR for dead ones, one line per row.
    const: the function only reads the board, never changes it */

void print_board(const Board *board){
    int row, col;

    printf("Generation: %d | Alive cells: %d\n", board->generation, count_alive(board));

    /* outer loop: go through the rows from top to bottom */
    for(row=0; row < board->rows; row++){

        /* inner loop: go through one row from left to right */
        for(col=0; col < board->cols; col++){
            if(board->cells[row][col]== ALIVE){
                printf("%c", ALIVE_CHAR);
            }
            else{
                printf("%c", DEAD_CHAR);
            }
        }
        /* row finished: move to the next line */
        printf("\n");
    }
}


/* Prints the main menu with a status line. const: only reads the board */
void print_menu(const Board *board){
    printf("\n");
    printf("==== CONWAY'S GAME OF LIFE ====\n");

    /* no cells pointer means no board has been created yet */
    if(board->cells==NULL){
        printf("Board: none\n");
    }
    else{
        printf("Board: %d x %d | Generation: %d | Alive Cells: %d\n", board->rows, board->cols, board->generation, count_alive(board));
    }

    printf("\n");
    printf("1. New empty board\n");
    printf("2. Load board from file\n");
    printf("3. Edit cells\n");
    printf("4. Next generation\n");
    printf("5. Run several generations\n");
    printf("6. Save board to file\n");
    printf("7. Show board\n");
    printf("0. Exit\n");
    printf("\n");
    printf("Your choice: ");
}


/* Reads one whole line typed by the user into buffer (at most size letters).
   Returns: 
   1 = a line was read, 
   0 = input ended (Ctrl+D / Ctrl+Z) */
int read_line(char *buffer, int size){
    char *result;
    int len;

    /* fgets reads the whole line, Enter included */
    result=fgets(buffer, size, stdin);
    if(result==NULL){
        return 0;     /* keyboard closed, nothing was read */
    }

    /* the Enter was stored as '\n' at the end, so cut it off
       by replacing it with the end-of-text marker '\0' */
    len=strlen(buffer);
    if(len>0){
        if(buffer[len-1]=='\n'){
            buffer[len-1]='\0';
        }
    }
    return 1; 
}


/* Checks that text is a whole number (digits only, spaces allowed around it).
Returns 1 and stores it in *number if valid, 0 if not */
int read_number(const char *text, int *number){
    int i=0;
    int result=0;
    int digits=0;
    while(text[i] == ' '){    /*skip leading spaces*/
        i++;
    }

    while(isdigit((unsigned char)text[i])){
        result=result*10+(text[i]-'0');    /*read digits and build the number*/
        digits++;
        if(digits>5){
            return 0;
        }
        i++;
    }

    while(text[i] == ' '){    /*skip trailing spaces*/
        i++;
    }

    if(digits==0 || text[i] != '\0'){    /*no digits, or leftover letters, means invalid*/
        return 0;
    }
    *number=result;
    return 1;
}

/* Asks for a whole number from min to max, until the answer is valid.
   Returns: 1 = valid, stored in *value; 0 = cancelled (empty line);
   -1 = input ended */

int ask_number(const char *prompt, const char *error, int min, int max, int *value){
    char line[100];
    int ok, number;
    while(1){                   /* ask again and again until we have a valid answer or the user leaves */
        printf("%s", prompt);
        ok=read_line(line,100);
        if(ok==0){
            return -1;
        }
        if( line[0] == '\0' ){     /* just Enter means cancel */
            return 0;
        }
        ok=read_number(line, &number);
        if(ok==0 || number < min || number > max){   /* not a number, or outside min-max */
            printf("%s\n", error);
        }
        else{
            *value=number;
            return 1;
        }
        
    }
}

/* Asks a yes/no question until the answer is y/Y or n/N.
   Returns: 1 = yes, 0 = no, -1 = input ended */

int ask_yes_no(const char *prompt){
    char line[100];
    int ok;
    while(1){
        printf("%s", prompt);
        ok=read_line(line, 100);
        if(ok==0){
            return -1;
        }
        if((line[0]=='y' || line[0]=='Y') && (line[1]=='\0')){   /* exactly one letter, so "yes" is not accepted */
            return 1;
        }
        if((line[0]=='n' || line[0]=='N') && (line[1]=='\0')){
            return 0;
        }
        else{
            printf("Please answer y or n.\n");
        }
    }
}

/* Option 1: asks the size and replaces the board with a new empty one */
void command_new_board(Board *board){
    int rows,cols,ok;

    /* a board already exists, so ask before replacing it */
    if(board->cells != NULL){
        ok=ask_yes_no("This replaces the current board. Continue? (y/n): ");
        if(ok != 1){
            printf("Cancelled.\n");
            return;
        }
    }
    ok=ask_number("Number of rows (1-20): ","Error: Please enter a number from 1 to 20.", 1,20,&rows);
    if(ok != 1){
        printf("Cancelled.\n");
        return;
    }
    ok=ask_number("Number of columns (1-70): ","Error: Please enter a whole number from 1 to 70.",1,70,&cols);
    if(ok != 1){
        printf("Cancelled.\n");
        return;
    }

    /* both answers are in, so the old board can go now */
    if(board->cells != NULL){
        free_board(board);
    }

    ok=create_board(board,rows,cols);
    if(ok != 1){
        printf("Error: Not enough memory to create the board.\n");
        board->cells=NULL;    /* so the menu does not think a board exists */
        return;
    }
    printf("Created an empty %d x %d board.\n", rows, cols);
    print_board(board);
}


/* Edit option 1: flips cells by row and column until the user finishes */
void edit_toggle(Board *board){
    char line[100];
    int row, col, count, ok;

        /* repeat until the user types an empty line or 0 0 */
    while(1){
        printf("Row and column (for example 3 5), empty line to finish: ");
        ok=read_line(line, 100);
        if(ok==0){
            return;                  /* input ended, back to the menu */
        }
        if(line[0]=='\0'){
            return;                  /* just Enter means finish */
        }

        /* pull two numbers out of the typed text; count = how many were found */
        count=sscanf(line, "%d %d", &row, &col);
        if(count != 2){
            printf("Error: Please enter two numbers\n");
        }
        else if(row==0 && col==0){
            return;                    /* 0 0 also means finish */
        }
        else if(row<1 || row>board->rows || col<1 || col> board->cols){
            printf("Error: The row must be 1-%d and the columns must be 1-%d.\n", board->rows, board->cols);
        }
        else{

            /* the user counts from 1, the array from 0, so subtract 1 */
            if(board->cells[row-1][col-1]==ALIVE){
                board->cells[row-1][col-1]=DEAD;
            }
            else{
                board->cells[row-1][col-1]=ALIVE;
            }
            board->generation=0;
            print_board(board);
        }
    }
}

/* Counts the live cells among the 8 neighbours; cells outside the board count as dead */
int count_neighbours(const Board *board, int row, int col){
    int dr, dc, r, c;
    int count=0;

    /* dr and dc walk the 3 x 3 block around the cell */
    for(dr=-1; dr<=1; dr++){
        for(dc=-1; dc<=1; dc++ ){
            r=row+dr;
            c=col+dc;

            /* not the cell itself, inside the board, and alive */
            if((dr != 0 || dc != 0) && r>=0 && r <board->rows && c>=0 && c<board->cols && board->cells[r][c]==ALIVE){
                count++;
            }
        }
    }
    return count;
}

/* Computes the next generation: all cells change at the same time, so the result is built on a separate board */
int next_generation(Board *board){
    Board next;
    int row,col,n,ok;
    ok=create_board(&next, board->rows, board->cols);
    if(ok != 1){
        return 0;
    }
    for(row=0; row < board->rows; row++){
        for(col=0; col < board->cols; col++){
            n=count_neighbours(board, row, col);      /* looks at the OLD board, which is not changed until the end */
            if((board->cells[row][col] == ALIVE) && (n==2 || n==3)){      
                next.cells[row][col]=ALIVE;     /*so the cell survives and is passed onto the new board*/
            }                                                      /* alive with 2 or 3 stays; dead with exactly 3 is born */
            else if((board->cells[row][col]==DEAD) && (n==3)){
                next.cells[row][col] = ALIVE;
            }
            /*no else case because the new board (next) already has all the other cells dead*/
        }
    }
    next.generation = board->generation+1;   /* one more step taken */
    free_board(board);
    *board=next;       /* hand over the new board; do not free next, the board now owns it */
    return 1;
}

/* Option 5: runs several generations in a row, showing the board after each */
void command_run(Board *board){
    int n, i, ok;
    ok=ask_number("How many generations(1-1000): ","Error: Please enter a whole number from 1-1000.", 1,1000, &n);
    if(ok != 1){
        printf("Cancelled.\n");
        return;
    }

    for(i=0; i<n; i++){           /* one pass = one generation */
        ok=next_generation(board);
        if( ok != 1){
            printf("Error: Not enough memory to compute the next generation.\n");
            return;
        }
        printf("\n");
        print_board(board);
    }
    
    printf("Finished: %d generations.\n", n);
}


/* Option 6: saves the board to a text file. Returns 1 if saved, 0 if cancelled or failed */
int command_save(const Board *board){
    char name[101];
    FILE *file;
    int row, col, ok;

    printf("File name to save to: ");
    ok=read_line(name, 101);
    if(ok == 0){
        return 0;
    }
    if(name[0]=='\0'){
        printf("Cancelled.\n");
        return 0;
    }

    file=fopen(name, "r");        /* if the file opens for reading, it already exists */
    if( file != NULL){
        fclose(file);             /*Closing because we just wanted to know if the file exists.*/
        printf("File '%s' already exists. ", name);
        ok=ask_yes_no("Overwrite? (y/n): ");
        if( ok != 1){
            printf("Cancelled.\n");
            return 0;
        }
    }

    file=fopen(name, "w");       /* "w" erases an existing file, which is why we asked first */
    if( file== NULL){
        printf("Error: Cannot write file '%s'.\n", name);
        return 0;
    }
    fprintf(file, "%d %d\n", board->rows, board->cols);

    for(row=0; row<board->rows; row++){       /* one line of # and . for each row */
        for(col=0; col<board->cols; col++){
            if(board->cells[row][col]==ALIVE){
                fputc(ALIVE_CHAR, file);
            }
            else{
                fputc(DEAD_CHAR, file);
            }
        }
        fputc('\n', file);
    }
    fclose(file);
    printf("Board saved to '%s' (%d x %d)\n", name, board->rows, board->cols);
    return 1;
}

/* Option 2: loads a board from a text file. Returns 1 if loaded, 0 if cancelled or failed */
int command_load(Board *board){
    char name[101];
    char line[200];
    FILE *file;
    int rows, cols, row, col, ok;
    if(board->cells != NULL){
        ok=ask_yes_no("This replaces the current board. Continue? (y/n): ");
        if(ok != 1){
            printf("Cancelled.\n");
            return 0;
        }
    }
    printf("File name to load: ");
    ok=read_line(name,101);
    if(ok==0 || name[0] == '\0'){
        printf("Cancelled.\n");
        return 0;
    }
    file=fopen(name, "r");
    if(file==NULL){
        printf("Error: Cannot open file '%s' for reading.\n", name);
        return 0;
    }
    fgets(line,200,file);
    sscanf(line, "%d %d", &rows, &cols);

    if(board->cells != NULL){
        free_board(board);       /* the file opened fine, so the old board can go now */
    }              
    ok=create_board(board, rows, cols);
    if(ok != 1){
        printf("Error: Not enough memory to load the board.\n");
        board->cells=NULL;
        fclose(file);
        return 0;
    }    
    
    for(row=0; row<=rows-1; row++){
        fgets(line, 200, file);
        for(col=0; col<=cols-1;col++){    /* only # cells need setting, the rest are already dead */
            if(line[col]==ALIVE_CHAR){
                board->cells[row][col]=ALIVE;
            }
        }
    }
    fclose(file);
    printf("Loaded '%s': %d x %d board, %d live cells.\n", name, rows, cols, count_alive(board));
    print_board(board);
    return 1;
}



int main(void){
    Board b;
    char line[100];
    int choice;
    int ok;
    int running;


    /* start with no board: cells points at nothing, size is 0 */
    b.cells = NULL;
    b.rows=0;
    b.cols=0;

    /* 1 = keep showing the menu, 0 = leave the program */
    running=1;


    /* show the menu again and again until the user exits */
    do{
        print_menu(&b);
        ok=read_line(line,100);
        if(ok==0){
            /* the keyboard was closed (Ctrl+D / Ctrl+Z) */
            printf("Input ended. Exiting.\n");
            running=0;
        }
        else{
            ok=read_number(line, &choice);
            if(ok==0 || choice > 7){
                 printf("Invalid choice. Please enter a number from 0 to 7.\n");
            }
            else{
                switch(choice){
                    case 0:
                        running=0;          /* assume we leave */
                        if(b.cells != NULL){
                            ok=ask_yes_no("Do you want to save the board before leaving? (y/n): ");
                            if(ok==1){
                                ok=command_save(&b);
                                if(ok != 1){
                                    running=1;           /* the save was cancelled or failed, so stay in the menu */
                                }
                            }    
                        }
                        break;
                    
                    case 1:
                        command_new_board(&b);
                        break;
                    case 2:
                        command_load(&b);
                        break;
                    case 3:
                        if(b.cells==NULL){
                            printf("No board yet. Create one (option 1) or load one (option 2) first.\n");
                        }
                        else{
                            edit_toggle(&b);
                        }
                        break;
                    case 4:
                        if(b.cells==NULL){
                            printf("No board yet. Create one(option 1) or load one (option 2) first.\n");
                        }
                        else{
                            ok=next_generation(&b);
                            if(ok != 1){
                                printf("Error: not enough memory to compute the next generation.\n");
                            }
                            print_board(&b);
                        }
                        break;
                    case 5:
                        if(b.cells==NULL){
                            printf("No board yet. Create one (option 1) or load one (option 2) first.\n");
                        }
                        else{
                            command_run(&b);
                        }
                        break;
                    case 6:
                         if(b.cells==NULL){
                            printf("No board yet. Create one (option 1) or load one (option 2) first.\n");
                        }
                        else{
                            command_save(&b);
                        }
                        break;
                    case 7:
                        if(b.cells==NULL){
                            printf("No board yet. Create one (option 1) or load one (option 2) first.\n");
                        }
                        else{
                            print_board(&b);
                        }
                        break;    

                }

            }
        }
    }
    while(running==1);
        
    /* give the memory back before the program ends */
    if (b.cells != NULL){
        free_board(&b);
    }    

    printf("Goodbye!\n");
    printf("Thankyou for playing The Game of Life.\n");
    return 0;
}

