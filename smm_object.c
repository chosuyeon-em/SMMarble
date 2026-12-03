//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

#define MAX_NODETYPE    7
#define MAX_GRADE       9

static char smmNodeName[MAX_NODETYPE][MAX_CHARNAME] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "gotoLab",
    "foodChance",
    "festival"
};

static char smmGradeName[MAX_GRADE][MAX_CHARNAME] = {
    "A+",
    "A0",
    "A-",
    "B+",
    "B0",
    "B-",
    "C+",
    "C0",
    "C-"
};

//grade score (4.3 scale)
static float smmGradeScore[MAX_GRADE] = {
    4.3f,   //A+
    4.0f,   //A0
    3.7f,   //A-
    3.3f,   //B+
    3.0f,   //B0
    2.7f,   //B-
    2.3f,   //C+
    2.0f,   //C0
    1.7f    //C-
};

//structure of a game object (board node, food card, festival card, grade)
//defined only in this file, so main.c cannot see the members (encapsulation)
typedef struct {
    char name[MAX_CHARNAME];    //이름 (칸 이름 / 음식 이름 / 축제 미션 / 강의 이름)
    smmObjType_e objType;       //객체 유형 (보드칸 / 음식 / 축제 / 성적)
    int nodeType;               //칸 유형 (lecture, restaurant, ...)
    int credit;                 //학점
    int energy;                 //에너지
    smmGrade_e grade;           //성적
} smmObject_t;



//object generation : allocate a structure dynamically and return it as a void pointer
void* smmObj_genObject(char* name, smmObjType_e objType, int nodeType, int credit, int energy, smmGrade_e grade)
{
    smmObject_t* ptr = (smmObject_t*)malloc(sizeof(smmObject_t));
    if (ptr == NULL)
        return NULL;    //표준 입출력은 main.c에서만 사용 : 오류 메시지는 호출한 쪽(main.c)에서 출력

    strcpy(ptr->name, name);
    ptr->objType = objType;
    ptr->nodeType = nodeType;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;

    return (void*)ptr;
}



//member retrieving : cast the void pointer to the structure pointer and return the member
char* smmObj_getObjectName(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->name;
}

int smmObj_getObjectType(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->objType;
}

int smmObj_getObjectNodeType(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->nodeType;
}

int smmObj_getObjectCredit(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->credit;
}

int smmObj_getObjectEnergy(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->energy;
}

smmGrade_e smmObj_getObjectGrade(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->grade;
}



//element to string
char* smmObj_getTypeName(int type)
{
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmGrade_e grade)
{
    return smmGradeName[grade];
}

float smmObj_getGradeScore(smmGrade_e grade)
{
    return smmGradeScore[grade];
}
