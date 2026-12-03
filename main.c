//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"

#define MAX_NODETYPE_NR     7       //number of node types (lecture ~ festival)
#define STR_INPUT_FMT       "%199s" //string input format (MAX_CHARNAME - 1 characters at most)


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;
static int player_nr;
static int lab_index;       //실험실 노드 번호 (없으면 -1)


//player structure
typedef struct {
    char name[MAX_CHARNAME];    //이름
    int position;               //위치 (보드 칸 번호)
    int energy;                 //현재 에너지
    int credit;                 //누적 학점
    int isGraduate;             //졸업 여부 (0 : 재학, 1 : 졸업)
    int isExperiment;           //실험중 상태 (0 : 아님, 1 : 실험중)
    int expThreshold;           //실험 성공 기준값
} smm_player_t;

static smm_player_t* cur_player;    //플레이어 수 입력 후 동적 할당


//function prototypes
int isGraduated(void); //check if any player is graduated
void generatePlayers(int n, int initEnergy); //generate a new player
void printGrades(int player); //print grade history of the player
void goForward(int player, int step); //make player go "step" steps on the board (check if player is graduated)
void printPlayerStatus(void); //print all player status at the beginning of each turn
float calcAverageGrade(int player); //calculate average grade of the player
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName); //find the grade from the player's grade history



//discard the rest of the current input line (including '\n')
//(fflush(stdin) does not clear the input buffer in standard C / UCRT, so read and discard manually)
static void clearInputBuffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}


//wait until the player presses a key (enter)
static void waitKey(void)
{
    int c = getchar();
    if (c != '\n' && c != EOF)
        clearInputBuffer();
}


//read a string (word) from the keyboard and discard the rest of the line
//(if the input stream is closed, the game cannot continue -> terminate)
static void readString(char* str)
{
    if (scanf(STR_INPUT_FMT, str) == EOF)
    {
        printf("\n[ERROR] input stream is closed. terminate the game.\n");
        exit(-1);
    }
    clearInputBuffer();
}


//check if any player is graduated (return 1 if someone is graduated)
int isGraduated(void)
{
    int i;

    for (i=0; i<player_nr; i++)
    {
        if (cur_player[i].isGraduate == 1)
            return 1;
    }
    return 0;
}


//generate n players with the initial energy
void generatePlayers(int n, int initEnergy)
{
    int i;

    for (i=0; i<n; i++)
    {
        printf("Input player %i name : ", i);
        readString(cur_player[i].name);

        cur_player[i].position = 0;
        cur_player[i].energy = initEnergy;
        cur_player[i].credit = 0;
        cur_player[i].isGraduate = 0;
        cur_player[i].isExperiment = 0;
        cur_player[i].expThreshold = 0;
    }
}


//print all player status at the beginning of each turn
void printPlayerStatus(void)
{
    int i;

    printf("\n\n========================== PLAYER STATUS ==========================\n");
    for (i=0; i<player_nr; i++)
    {
        void* boardPtr = smmdb_getData(LISTNO_NODE, cur_player[i].position);

        printf("%s at %i.%s%s, credit: %i, energy: %i\n",
               cur_player[i].name,
               cur_player[i].position,
               smmObj_getObjectName(boardPtr),
               cur_player[i].isExperiment ? "(exp.)" : "",
               cur_player[i].credit,
               cur_player[i].energy);
    }
    printf("========================== PLAYER STATUS ==========================\n\n");
}


//calculate average grade of the player (credit-weighted, 4.3 scale)
float calcAverageGrade(int player)
{
    int i;
    int grade_nr = smmdb_len(LISTNO_OFFSET_GRADE + player);
    int totalCredit = 0;
    float totalScore = 0.0f;

    for (i=0; i<grade_nr; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        int credit = smmObj_getObjectCredit(gradePtr);

        totalScore += credit * smmObj_getGradeScore(smmObj_getObjectGrade(gradePtr));
        totalCredit += credit;
    }

    if (totalCredit == 0)
        return 0.0f;

    return totalScore / totalCredit;
}


//print all the grade history of the player
void printGrades(int player)
{
    int i;
    int grade_nr = smmdb_len(LISTNO_OFFSET_GRADE + player);

    printf("\n--> Printing player %s's grade (average %.2f) ::::\n", cur_player[player].name, calcAverageGrade(player));
    for (i=0; i<grade_nr; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);

        printf("  => %s (credit:%i) : %s\n",
               smmObj_getObjectName(gradePtr),
               smmObj_getObjectCredit(gradePtr),
               smmObj_getGradeName(smmObj_getObjectGrade(gradePtr)));
    }
}


//find the grade from the player's grade history (return NULL if the lecture was never taken)
void* findGrade(int player, char *lectureName)
{
    int i;
    int grade_nr = smmdb_len(LISTNO_OFFSET_GRADE + player);

    for (i=0; i<grade_nr; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);

        if (strcmp(smmObj_getObjectName(gradePtr), lectureName) == 0)
            return gradePtr;
    }
    return NULL;
}


//take the lecture : make a grade object with a random grade and add it to the player's grade list
smmGrade_e takeLecture(int player, char *lectureName, int credit)
{
    smmGrade_e grade = (smmGrade_e)(rand() % SMMNODE_GRADE_NR);
    void* gradePtr = smmObj_genObject(lectureName, SMMOBJ_TYPE_GRADE, SMMNODE_TYPE_LECTURE, credit, 0, grade);

    if (gradePtr == NULL)
    {
        printf("[ERROR] failed to create an object!\n");
        return grade;
    }

    smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradePtr);
    cur_player[player].credit += credit;

    return grade;
}


//make player go "step" steps on the board
//- print every node the player passes
//- energy is charged whenever the player passes (or arrives at) home
//- if the player reaches home with enough credits, the player graduates and stops there
void goForward(int player, int step)
{
    int i;
    void* boardPtr;

    for (i=0; i<step; i++)
    {
        cur_player[player].position = (cur_player[player].position + 1) % board_nr;
        boardPtr = smmdb_getData(LISTNO_NODE, cur_player[player].position);
        printf("  => Jump to %s\n", smmObj_getObjectName(boardPtr));

        if (smmObj_getObjectNodeType(boardPtr) == SMMNODE_TYPE_HOME)
        {
            //graduation check : enough credits and moved to home -> game ends immediately
            if (cur_player[player].credit >= GRADUATE_CREDIT)
            {
                cur_player[player].isGraduate = 1;
                return;
            }

            cur_player[player].energy += smmObj_getObjectEnergy(boardPtr);
            printf("   -> returned to HOME! energy charged by %i (total : %i)\n",
                   smmObj_getObjectEnergy(boardPtr), cur_player[player].energy);
        }
    }
}


int rolldie(int player)
{
    int c;
    printf(" Press any key to roll a die (press g to see grade): ");
    c = getchar();
    if (c == EOF)
    {
        printf("\n[ERROR] input stream is closed. terminate the game.\n");
        exit(-1);
    }
    if (c != '\n')
        clearInputBuffer();

    if (c == 'g')
        printGrades(player);

    return (rand()%MAX_DIE + 1);
}


//action code when a player stays at a node
void actionNode(int player)
{
    void* boardPtr = smmdb_getData(LISTNO_NODE, cur_player[player].position);
    char* name = smmObj_getObjectName(boardPtr);
    int type = smmObj_getObjectNodeType(boardPtr);
    int credit = smmObj_getObjectCredit(boardPtr);
    int energy = smmObj_getObjectEnergy(boardPtr);

    switch(type)
    {
        //강의 : 에너지가 충분하고 처음 듣는 강의면 수강(join) 또는 드랍(drop) 선택
        case SMMNODE_TYPE_LECTURE:
            if (findGrade(player, name) != NULL)
            {
                printf("   -> %s has already taken the lecture %s!!\n", cur_player[player].name, name);
            }
            else if (cur_player[player].energy < energy)
            {
                printf("   -> %s is too hungry to take the lecture %s (remained:%i, required:%i)\n",
                       cur_player[player].name, name, cur_player[player].energy, energy);
            }
            else
            {
                char answer[MAX_CHARNAME];

                while (1)
                {
                    printf("   -> Lecture %s (credit:%i, energy:%i) starts! are you going to join? or drop? : ",
                           name, credit, energy);
                    readString(answer);

                    if (strcmp(answer, "join") == 0)
                    {
                        smmGrade_e grade = takeLecture(player, name, credit);
                        cur_player[player].energy -= energy;
                        printf("   -> %s successfully takes the lecture %s with grade %s (average : %.2f), remained energy : %i\n",
                               cur_player[player].name, name, smmObj_getGradeName(grade),
                               calcAverageGrade(player), cur_player[player].energy);
                        break;
                    }
                    else if (strcmp(answer, "drop") == 0)
                    {
                        printf("   -> Player %s drops the lecture %s!\n", cur_player[player].name, name);
                        break;
                    }
                    else
                    {
                        printf("   -> invalid input! input \"drop\" or \"join\"!\n");
                    }
                }
            }
            break;

        //식당 : 보충 에너지만큼 현재 에너지에 더함
        case SMMNODE_TYPE_RESTAURANT:
            cur_player[player].energy += energy;
            printf("   -> Let's eat in %s and charge %i energies (remained energy : %i)\n",
                   name, energy, cur_player[player].energy);
            break;

        //실험실 : 실험중이면 주사위를 굴려 기준값 이상이면 실험 종료 (시도마다 에너지 소요)
        case SMMNODE_TYPE_LABORATORY:
            if (cur_player[player].isExperiment == 1)
            {
                int result;

                printf("   -> Experiment time! Let's see if you can satisfy professor (threshold: %i)\n",
                       cur_player[player].expThreshold);
                result = rolldie(player);
                cur_player[player].energy -= energy;

                printf("   -> Experiment result : %i, ", result);
                if (result >= cur_player[player].expThreshold)
                {
                    cur_player[player].isExperiment = 0;
                    printf("success! %s can exit this lab! (remained energy : %i)\n",
                           cur_player[player].name, cur_player[player].energy);
                }
                else
                {
                    printf("fail T_T. %s needs more experiment...... (remained energy : %i)\n",
                           cur_player[player].name, cur_player[player].energy);
                }
            }
            else
            {
                printf("   -> This is not experiment time. You can go through this lab.\n");
            }
            break;

        //실험 : 실험중 상태로 전환되며 실험실로 이동 (성공 기준값은 주사위 범위에서 랜덤)
        case SMMNODE_TYPE_GOTOLAB:
            if (lab_index >= 0)
            {
                cur_player[player].isExperiment = 1;
                cur_player[player].expThreshold = rand() % MAX_DIE + 1;
                cur_player[player].position = lab_index;
                printf("   -> OMG! This is experiment time!! Player %s goes to the lab.\n", cur_player[player].name);
            }
            break;

        //보충찬스 : 음식카드를 한 장 랜덤으로 골라 보충 에너지를 더함
        case SMMNODE_TYPE_FOODCHANCE:
            if (food_nr > 0)
            {
                void* foodPtr;

                printf("   -> %s gets a food chance! press any key to pick a food card: ", cur_player[player].name);
                waitKey();

                foodPtr = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
                cur_player[player].energy += smmObj_getObjectEnergy(foodPtr);
                printf("   -> %s picks %s and charges %i (remained energy : %i)\n",
                       cur_player[player].name, smmObj_getObjectName(foodPtr),
                       smmObj_getObjectEnergy(foodPtr), cur_player[player].energy);
            }
            break;

        //축제 : 축제카드를 한 장 랜덤으로 골라 미션 수행
        case SMMNODE_TYPE_FESTIVAL:
            if (festival_nr > 0)
            {
                void* festPtr;

                printf("   -> %s participates to Snow Festival! press any key to pick a festival card: ", cur_player[player].name);
                waitKey();

                festPtr = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
                printf("   -> MISSION : %s !!\n", smmObj_getObjectName(festPtr));
                printf("   (Press any key when mission is ended.)");
                waitKey();
            }
            break;

        //집 : 지나갈 때 goForward()에서 에너지 보충
        default:
            break;
    }
}



int main(int argc, const char * argv[]) {

    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn = 0;
    int i;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;
    lab_index = -1;

    srand(time(NULL));


    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }

    printf("Reading board component......\n");
    while (4 == fscanf(fp, STR_INPUT_FMT " %d %d %d", name, &type, &credit, &energy)) //read a node parameter set
    {
        void* boardObj;

        //check the node type
        if (type < 0 || type >= MAX_NODETYPE_NR)
        {
            printf("[ERROR] invalid node type %i for %s in %s\n", type, name, BOARDFILEPATH);
            fclose(fp);
            return -1;
        }

        //store the parameter set
        boardObj = smmObj_genObject(name, SMMOBJ_TYPE_BOARDNODE, type, credit, energy, 0);
        if (boardObj == NULL)
        {
            printf("[ERROR] failed to create an object!\n");
            return -1;
        }
        smmdb_addTail(LISTNO_NODE, boardObj);

        if (type == SMMNODE_TYPE_LABORATORY && lab_index < 0)
            lab_index = smmdb_len(LISTNO_NODE) - 1;

        printf(" => %i. %s (%s), credit:%i, energy:%i\n",
               smmdb_len(LISTNO_NODE) - 1, name, smmObj_getTypeName(type), credit, energy);
    }
    fclose(fp);
    board_nr = smmdb_len(LISTNO_NODE);
    printf("Total number of board nodes : %i\n", board_nr);

    if (board_nr == 0)
    {
        printf("[ERROR] no board node in %s\n", BOARDFILEPATH);
        return -1;
    }



    //2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (2 == fscanf(fp, STR_INPUT_FMT " %d", name, &energy)) //read a food parameter set
    {
        //store the parameter set
        void* foodObj = smmObj_genObject(name, SMMOBJ_TYPE_FOODCARD, SMMNODE_TYPE_FOODCHANCE, 0, energy, 0);
        if (foodObj == NULL)
        {
            printf("[ERROR] failed to create an object!\n");
            return -1;
        }
        smmdb_addTail(LISTNO_FOODCARD, foodObj);

        printf(" => %i. %s, charge:%i\n", smmdb_len(LISTNO_FOODCARD) - 1, name, energy);
    }
    fclose(fp);
    food_nr = smmdb_len(LISTNO_FOODCARD);
    printf("Total number of food cards : %i\n", food_nr);



    //3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (1 == fscanf(fp, STR_INPUT_FMT, name)) //read a festival card string
    {
        //store the parameter set
        void* festObj = smmObj_genObject(name, SMMOBJ_TYPE_FESTCARD, SMMNODE_TYPE_FESTIVAL, 0, 0, 0);
        if (festObj == NULL)
        {
            printf("[ERROR] failed to create an object!\n");
            return -1;
        }
        smmdb_addTail(LISTNO_FESTCARD, festObj);

        printf(" => %i. %s\n", smmdb_len(LISTNO_FESTCARD) - 1, name);
    }
    fclose(fp);
    festival_nr = smmdb_len(LISTNO_FESTCARD);
    printf("Total number of festival cards : %i\n", festival_nr);



    //start screen
    printf("\n\n\n\n=======================================================================\n");
    printf("-----------------------------------------------------------------------\n");
    printf("                Sookmyung Marble !! Let's Graduate (total credit : %i)!!\n", GRADUATE_CREDIT);
    printf("-----------------------------------------------------------------------\n");
    printf("=======================================================================\n\n\n\n\n");



    //2. Player configuration ---------------------------------------------------------------------------------
    do
    {
        //input player number to player_nr
        printf("Input No. of players (1 ~ %i) : ", MAX_PLAYER);
        player_nr = 0;
        if (scanf("%d", &player_nr) == EOF)
        {
            printf("\n[ERROR] input stream is closed. terminate the game.\n");
            return -1;
        }
        clearInputBuffer();
    }
    while (player_nr <= 0 || player_nr > MAX_PLAYER);

    //allocate player structures dynamically
    cur_player = (smm_player_t*)malloc(player_nr * sizeof(smm_player_t));
    if (cur_player == NULL)
    {
        printf("[ERROR] failed to allocate memory for players\n");
        return -1;
    }

    //initial energy = energy of the home node (node 0)
    generatePlayers(player_nr, smmObj_getObjectEnergy(smmdb_getData(LISTNO_NODE, 0)));


    //3. SM Marble game starts ---------------------------------------------------------------------------------
    while (isGraduated() == 0) //is anybody graduated?
    {
        int die_result;

        //4-1. initial printing
        printPlayerStatus();
        printf("This is %s's turn ::::", cur_player[turn].name);

        if (cur_player[turn].isExperiment == 1)
        {
            //실험중 : 이동하지 않고 실험실에서 실험 시도
            printf("\n");
            actionNode(turn);
        }
        else
        {
            //4-2. die rolling (if not in experiment)
            die_result = rolldie(turn);
            printf("--> result : %i\n", die_result);

            //4-3. go forward
            goForward(turn, die_result);

            //4-4. take action at the destination node of the board (if not graduated)
            if (cur_player[turn].isGraduate == 0)
                actionNode(turn);
        }

        //4-5. next turn
        turn = (turn + 1) % player_nr;
    }


    //5. game end : print the graduated player and the lecture history -----------------------------------------
    for (i=0; i<player_nr; i++)
    {
        if (cur_player[i].isGraduate == 1)
        {
            printf("\n\nCongratulations!!!! %s graduates with credits %i (grade : %.2f)!\n",
                   cur_player[i].name, cur_player[i].credit, calcAverageGrade(i));
            printGrades(i);
        }
    }

    //release the dynamically allocated memory
    free(cur_player);

    //wait before closing (so the result can be read when the console window closes at exit)
    printf("\n\nGame over. Press enter to exit...");
    waitKey();

    return 0;
}
