//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* object type : 어떤 종류의 객체인지 구분
    board node,
    food card,
    festival card,
    grade
*/
typedef enum {
    SMMOBJ_TYPE_BOARDNODE,      //0 : 보드 칸
    SMMOBJ_TYPE_FOODCARD,       //1 : 음식 카드
    SMMOBJ_TYPE_FESTCARD,       //2 : 축제 카드
    SMMOBJ_TYPE_GRADE           //3 : 성적
} smmObjType_e;


/* node type :
    lecture,
    restaurant,
    laboratory,
    home,
    experiment,
    foodChance,
    festival
*/
typedef enum {
    SMMNODE_TYPE_LECTURE,       //0
    SMMNODE_TYPE_RESTAURANT,    //1
    SMMNODE_TYPE_LABORATORY,    //2
    SMMNODE_TYPE_HOME,          //3
    SMMNODE_TYPE_GOTOLAB,       //4
    SMMNODE_TYPE_FOODCHANCE,    //5
    SMMNODE_TYPE_FESTIVAL       //6
} smmNode_e;


/* grade :
    A+,
    A0,
    A-,
    B+,
    B0,
    B-,
    C+,
    C0,
    C-
*/
typedef enum {
    SMMNODE_GRADE_APLUS,        //0
    SMMNODE_GRADE_AZERO,        //1
    SMMNODE_GRADE_AMINUS,       //2
    SMMNODE_GRADE_BPLUS,        //3
    SMMNODE_GRADE_BZERO,        //4
    SMMNODE_GRADE_BMINUS,       //5
    SMMNODE_GRADE_CPLUS,        //6
    SMMNODE_GRADE_CZERO,        //7
    SMMNODE_GRADE_CMINUS        //8
} smmGrade_e;

#define SMMNODE_GRADE_NR    9   //number of grade kinds



//object generation
void* smmObj_genObject(char* name, smmObjType_e objType, int nodeType, int credit, int energy, smmGrade_e grade);

//member retrieving
char* smmObj_getObjectName(void* obj);
int smmObj_getObjectType(void* obj);        //object type (board node / food / festival / grade)
int smmObj_getObjectNodeType(void* obj);    //node type (lecture / restaurant / ...)
int smmObj_getObjectCredit(void* obj);
int smmObj_getObjectEnergy(void* obj);
smmGrade_e smmObj_getObjectGrade(void* obj);

//element to string
char* smmObj_getTypeName(int type);
char* smmObj_getGradeName(smmGrade_e grade);
float smmObj_getGradeScore(smmGrade_e grade);   //grade -> score (4.3 scale)



#endif /* smm_object_h */
