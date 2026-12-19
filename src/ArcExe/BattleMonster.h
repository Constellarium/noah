// BattleMonster.h - the 183 sprite (2D) monster classes of
// battle_enemy.cpp.
//
// Each class overrides slot 7 (StateStep: the monster's own AI states),
// slot 15 (ChangeState: animation and sound of each state) and slot 20
// (DrawTimelineIcon); 32 of them also override slot 5 (Message).

#ifndef ARC_BATTLEMONSTER_H
#define ARC_BATTLEMONSTER_H

#include "BattleEnemy.h"

#define DECLARE_SPRITE_MONSTER(cls, base)                           \
class cls : public base                                             \
{                                                                   \
    DECLARE_FACTORY_NAMED(cls)                                      \
public:                                                             \
    cls();                                                          \
    virtual ~cls();                                                 \
    virtual int  StateStep(int state);                  /* 7 */     \
    virtual void ChangeState(int state);                /* 15 */    \
    virtual void DrawTimelineIcon(CRC* rc, int x, int y, int big);  /* 20 */ \
};

// The same with slot 5 (Message).
#define DECLARE_SPRITE_MONSTER_MSG(cls, base)                           \
class cls : public base                                             \
{                                                                   \
    DECLARE_FACTORY_NAMED(cls)                                      \
public:                                                             \
    cls();                                                          \
    virtual ~cls();                                                 \
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c); /* 5 */ \
    virtual int  StateStep(int state);                  /* 7 */     \
    virtual void ChangeState(int state);                /* 15 */    \
    virtual void DrawTimelineIcon(CRC* rc, int x, int y, int big);  /* 20 */ \
};

// Ground monsters of 0x204 bytes: two more fields, cleared by the
// constructor.
#define DECLARE_SPRITE_MONSTER_X(cls, base)                           \
class cls : public base                                             \
{                                                                   \
    DECLARE_FACTORY_NAMED(cls)                                      \
public:                                                             \
    cls();                                                          \
    virtual ~cls();                                                 \
    virtual int  StateStep(int state);                  /* 7 */     \
    virtual void ChangeState(int state);                /* 15 */    \
    virtual void DrawTimelineIcon(CRC* rc, int x, int y, int big);  /* 20 */ \
    int  m_savedGauge;                              /* +0x1FC */    \
    int  m_savedYaw;                                /* +0x200 */    \
};

#define DECLARE_SPRITE_MONSTER_X_MSG(cls, base)                           \
class cls : public base                                             \
{                                                                   \
    DECLARE_FACTORY_NAMED(cls)                                      \
public:                                                             \
    cls();                                                          \
    virtual ~cls();                                                 \
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c); /* 5 */ \
    virtual int  StateStep(int state);                  /* 7 */     \
    virtual void ChangeState(int state);                /* 15 */    \
    virtual void DrawTimelineIcon(CRC* rc, int x, int y, int big);  /* 20 */ \
    int  m_savedGauge;                              /* +0x1FC */    \
    int  m_savedYaw;                                /* +0x200 */    \
};

// Flying monsters of 0x20C bytes: two more fields after the flying
// base, cleared by the constructor.
#define DECLARE_SPRITE_MONSTER_FX_MSG(cls, base)                          \
class cls : public base                                             \
{                                                                   \
    DECLARE_FACTORY_NAMED(cls)                                      \
public:                                                             \
    cls();                                                          \
    virtual ~cls();                                                 \
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c); /* 5 */ \
    virtual int  StateStep(int state);                  /* 7 */     \
    virtual void ChangeState(int state);                /* 15 */    \
    virtual void DrawTimelineIcon(CRC* rc, int x, int y, int big);  /* 20 */ \
    int  m_savedGauge;                              /* +0x204 */    \
    int  m_savedYaw;                                /* +0x208 */    \
};

DECLARE_SPRITE_MONSTER(CBattleDragonFly, CBattleFlyingEnemy)        // 크리피모스
DECLARE_SPRITE_MONSTER(CBattleWildBoar, CBattleGroundEnemy)         // 멧돼지
DECLARE_SPRITE_MONSTER(CBattleHedgehog, CBattleGroundEnemy)         // 고슴도치
DECLARE_SPRITE_MONSTER(CBattleSpider, CBattleGroundEnemy)           // 독거미
DECLARE_SPRITE_MONSTER_MSG(CBattleSlime, CBattleGroundEnemy)        // 리퀴드제리
DECLARE_SPRITE_MONSTER(CBattleBlackCat, CBattleGroundEnemy)         // 검은고양이
DECLARE_SPRITE_MONSTER_X_MSG(CBattleTorture1, CBattleGroundEnemy)   // 고문관1
DECLARE_SPRITE_MONSTER_X_MSG(CBattleTorture2, CBattleGroundEnemy)   // 고문관2
DECLARE_SPRITE_MONSTER_X_MSG(CBattleTorture3, CBattleGroundEnemy)   // 고문관3
DECLARE_SPRITE_MONSTER_X_MSG(CBattleTorture4, CBattleGroundEnemy)   // 고문관4
DECLARE_SPRITE_MONSTER(CBattleGuru, CBattleGroundEnemy)             // 구루
DECLARE_SPRITE_MONSTER(CBattleGrandFathter, CBattleGroundEnemy)     // 그랜파
DECLARE_SPRITE_MONSTER(CBattleBurningVampire, CBattleGroundEnemy)   // 버닝뱀프
DECLARE_SPRITE_MONSTER(CBattleBurningSword, CBattleFlyingEnemy)     // 버닝소드
DECLARE_SPRITE_MONSTER(CBattleSnowQueen, CBattleGroundEnemy)        // 스노우퀸
DECLARE_SPRITE_MONSTER(CBattleKelberosKnight, CBattleGroundEnemy)   // 켈베로스나이트
DECLARE_SPRITE_MONSTER(CBattlePrincessAirin, CBattleGroundEnemy)    // 프린세스아이린
DECLARE_SPRITE_MONSTER(CBattlePowerStone, CBattleFlyingEnemy)       // 파워스톤
DECLARE_SPRITE_MONSTER(CBattleGirtiGear, CBattleGroundEnemy)        // 길티기어
DECLARE_SPRITE_MONSTER(CBattleWraith, CBattleGroundEnemy)           // 레이스
DECLARE_SPRITE_MONSTER(CBattleFireBat, CBattleFlyingEnemy)          // 불박쥐
DECLARE_SPRITE_MONSTER(CBattleSeaSu, CBattleGroundEnemy)            // 세스
DECLARE_SPRITE_MONSTER(CBattleSnowMan, CBattleGroundEnemy)          // 스노우맨
DECLARE_SPRITE_MONSTER(CBattleAmoeba, CBattleGroundEnemy)           // 아메바
DECLARE_SPRITE_MONSTER(CBattleSilpe, CBattleFlyingEnemy)            // 실프
DECLARE_SPRITE_MONSTER(CBattleIceGolem, CBattleGroundEnemy)         // 아이스고렘
DECLARE_SPRITE_MONSTER(CBattleAjer, CBattleFlyingEnemy)             // 아져
DECLARE_SPRITE_MONSTER_X_MSG(CBattleEarthElementel, CBattleGroundEnemy) // 어스엘레멘탈
DECLARE_SPRITE_MONSTER(CBattleAlienGilan, CBattleGroundEnemy)       // 에어리언길란
DECLARE_SPRITE_MONSTER(CBattleUndinea, CBattleGroundEnemy)          // 운디네
DECLARE_SPRITE_MONSTER(CBattleWiloWesper, CBattleFlyingEnemy)       // 윌오브위스퍼
DECLARE_SPRITE_MONSTER(CBattleEvilLode, CBattleGroundEnemy)         // 이블로드
DECLARE_SPRITE_MONSTER(CBattleRich, CBattleFlyingEnemy)             // 리치
DECLARE_SPRITE_MONSTER(CBattleBoundUnManBe, CBattleFlyingEnemy)     // 바운드우먼비
DECLARE_SPRITE_MONSTER(CBattleSaintSpirit, CBattleGroundEnemy)      // 세인트스피릿츠
DECLARE_SPRITE_MONSTER(CBattleSaintSpiritSkeleton, CBattleFlyingEnemy) // 세인트스피릿츠해골
DECLARE_SPRITE_MONSTER(CBattleEprite, CBattleGroundEnemy)           // 이프리트
DECLARE_SPRITE_MONSTER(CBattleInqubus, CBattleFlyingEnemy)          // 인큐버스
DECLARE_SPRITE_MONSTER(CBattleElectnikArmor, CBattleGroundEnemy)    // 일렉트릭아머
DECLARE_SPRITE_MONSTER(CBattleTornado, CBattleGroundEnemy)          // 토네이도
DECLARE_SPRITE_MONSTER(CBattleCrayGolem, CBattleGroundEnemy)        // 크레이고렘
DECLARE_SPRITE_MONSTER(CBattleTwist, CBattleGroundEnemy)            // 트위스트
DECLARE_SPRITE_MONSTER(CBattlePainLoid, CBattleGroundEnemy)         // 페인로이드
DECLARE_SPRITE_MONSTER(CBattlePainOfGlory, CBattleGroundEnemy)      // 페인오브글로리
DECLARE_SPRITE_MONSTER(CBattleFailSoft, CBattleGroundEnemy)         // 페일소프트
DECLARE_SPRITE_MONSTER(CBattlePhantom, CBattleFlyingEnemy)          // 펜텀
DECLARE_SPRITE_MONSTER(CBattleFrameJead, CBattleFlyingEnemy)        // 프레임제이드
DECLARE_SPRITE_MONSTER(CBattlePoisonAmoeba, CBattleGroundEnemy)     // 포이즌아메바
DECLARE_SPRITE_MONSTER(CBattleHaveyLady, CBattleFlyingEnemy)        // 하비레이디
DECLARE_SPRITE_MONSTER(CBattleHulke, CBattleGroundEnemy)            // 헐크
DECLARE_SPRITE_MONSTER_MSG(CBattleHolyLight, CBattleGroundEnemy)    // 홀리라이트
DECLARE_SPRITE_MONSTER(CBattleGagaMu, CBattleGroundEnemy)           // 가가무
DECLARE_SPRITE_MONSTER(CBattleSnail, CBattleGroundEnemy)            // 에디스네일
DECLARE_SPRITE_MONSTER(CBattleScalGi, CBattleFlyingEnemy)           // 인면조
DECLARE_SPRITE_MONSTER(CBattleZerging, CBattleGroundEnemy)          // 저글러
DECLARE_SPRITE_MONSTER(CBattleScorpion, CBattleGroundEnemy)         // 레드스콜피온
DECLARE_SPRITE_MONSTER(CBattleCobra, CBattleGroundEnemy)            // 코브라
DECLARE_SPRITE_MONSTER(CBattleNinJa, CBattleGroundEnemy)            // 닌자
DECLARE_SPRITE_MONSTER(CBattleMirra, CBattleGroundEnemy)            // 미이라
DECLARE_SPRITE_MONSTER(CBattleDoll, CBattleFlyingEnemy)             // 인형
DECLARE_SPRITE_MONSTER(CBattleVegetableMan, CBattleGroundEnemy)     // 식물인간
DECLARE_SPRITE_MONSTER(CBattleKsru, CBattleFlyingEnemy)             // 크스루
DECLARE_SPRITE_MONSTER(CBattleSkeleton, CBattleGroundEnemy)         // 스켈레톤
DECLARE_SPRITE_MONSTER(CBattleWaterleaper, CBattleFlyingEnemy)      // 워터리퍼
DECLARE_SPRITE_MONSTER(CBattleSkelSage, CBattleGroundEnemy)         // 스켈세이지
DECLARE_SPRITE_MONSTER(CBattleSkelAmoeba, CBattleGroundEnemy)       // 스켈아메바
DECLARE_SPRITE_MONSTER(CBattleRedBird, CBattleFlyingEnemy)          // 적조
DECLARE_SPRITE_MONSTER(CBattleEmpireMarin, CBattleGroundEnemy)      // 제국병사
DECLARE_SPRITE_MONSTER(CBattleBukabu, CBattleGroundEnemy)           // 부카부
DECLARE_SPRITE_MONSTER(CBattleBungamu, CBattleGroundEnemy)          // 붕가무
DECLARE_SPRITE_MONSTER(CBattleSkelKnight, CBattleGroundEnemy)       // 스켈나이트
DECLARE_SPRITE_MONSTER(CBattleArmorBoar, CBattleGroundEnemy)        // 갑옷멧돼지
DECLARE_SPRITE_MONSTER(CBattleHelmetHedgehog, CBattleGroundEnemy)   // 투구고슴도치
DECLARE_SPRITE_MONSTER(CBattleLarvae, CBattleGroundEnemy)           // 라바
DECLARE_SPRITE_MONSTER(CBattleSkelSavage, CBattleGroundEnemy)       // 스켈세비지
DECLARE_SPRITE_MONSTER(CBattleFrameMan, CBattleGroundEnemy)         // 용암마인
DECLARE_SPRITE_MONSTER(CBattleMami, CBattleGroundEnemy)             // 마미
DECLARE_SPRITE_MONSTER(CBattlePoisonCold, CBattleFlyingEnemy)       // 포이즌콜드
DECLARE_SPRITE_MONSTER(CBattleSavageGear, CBattleGroundEnemy)       // 세비지기어
DECLARE_SPRITE_MONSTER(CBattleBloodAmoeba, CBattleGroundEnemy)      // 블러드아메바
DECLARE_SPRITE_MONSTER(CBattleSkelLord, CBattleGroundEnemy)         // 스켈로드
DECLARE_SPRITE_MONSTER(CBattleSkelpoison, CBattleGroundEnemy)       // 스켈포이즌
DECLARE_SPRITE_MONSTER(CBattlekimaira, CBattleGroundEnemy)          // 키마이라
DECLARE_SPRITE_MONSTER(CBattleFrameBat, CBattleFlyingEnemy)         // 프레임벳
DECLARE_SPRITE_MONSTER(CBattleAssassin, CBattleGroundEnemy)         // 어세신
DECLARE_SPRITE_MONSTER(CBattleJusticeofDeth, CBattleGroundEnemy)    // 저스티스오브데스
DECLARE_SPRITE_MONSTER(CBattleEvilSage, CBattleGroundEnemy)         // 이블세이지
DECLARE_SPRITE_MONSTER(CBattleDeathMaster, CBattleFlyingEnemy)      // 사신
DECLARE_SPRITE_MONSTER(CBattleHyperSton, CBattleFlyingEnemy)        // 하이퍼스톤
DECLARE_SPRITE_MONSTER(CBattleElder, CBattleGroundEnemy)            // 장로
DECLARE_SPRITE_MONSTER(CBattleSandMan, CBattleGroundEnemy)          // 샌드맨
DECLARE_SPRITE_MONSTER(CBattleDragonsFly, CBattleFlyingEnemy)       // 드래곤플라이
DECLARE_SPRITE_MONSTER(CBattleKillingPuppet, CBattleFlyingEnemy)    // 킬링퍼펫
DECLARE_SPRITE_MONSTER(CBattleGreetismBeliever, CBattleGroundEnemy) // 그리트교교도
DECLARE_SPRITE_MONSTER(CBattleGreetismFathre, CBattleGroundEnemy)   // 그리트교신관
DECLARE_SPRITE_MONSTER(CBattleEmpireOfficer, CBattleGroundEnemy)    // 제국장교
DECLARE_SPRITE_MONSTER(CBattleLeighrantzSoldier01, CBattleGroundEnemy) // 정부군_
DECLARE_SPRITE_MONSTER(CBattleLeighrantzSoldier02, CBattleGroundEnemy) // 정부군__
DECLARE_SPRITE_MONSTER(CBattleLeighrantzRoyalGuard, CBattleGroundEnemy) // 레이그란츠근위병
DECLARE_SPRITE_MONSTER(CBattleDevilSword, CBattleFlyingEnemy)       // 데빌소드
DECLARE_SPRITE_MONSTER(CBattleQueenBee, CBattleFlyingEnemy)         // 여왕벌
DECLARE_SPRITE_MONSTER(CBattleSimurgh, CBattleGroundEnemy)          // 시무르그
DECLARE_SPRITE_MONSTER(CBattleAqsalad, CBattleGroundEnemy)          // 압사라스
DECLARE_SPRITE_MONSTER(CBattleGaruda, CBattleGroundEnemy)           // 가루다
DECLARE_SPRITE_MONSTER(CBattleBDancer, CBattleGroundEnemy)          // 베일댄서
DECLARE_SPRITE_MONSTER(CBattleIronScorpion, CBattleGroundEnemy)     // 아이언스콜피온
DECLARE_SPRITE_MONSTER(CBattlekillerSpider, CBattleGroundEnemy)     // 킬러스파이더
DECLARE_SPRITE_MONSTER(CBattleMasterofDesert, CBattleGroundEnemy)   // 마스터오브데저트
DECLARE_SPRITE_MONSTER(CBattleSaramanda, CBattleGroundEnemy)        // 사라만다
DECLARE_SPRITE_MONSTER(CBattleFreezeMan, CBattleGroundEnemy)        // 빙암마인
DECLARE_SPRITE_MONSTER(CBattleNightmareIllusion, CBattleGroundEnemy) // 나이트메어일루젼
DECLARE_SPRITE_MONSTER(CBattleSkelBrood, CBattleGroundEnemy)        // 스켈블러드
DECLARE_SPRITE_MONSTER(CBattleKelberosMaster, CBattleGroundEnemy)   // 켈베로스마스터
DECLARE_SPRITE_MONSTER(CBattleNosferatu, CBattleGroundEnemy)        // 노스페라투
DECLARE_SPRITE_MONSTER(CBattleFaleHard, CBattleGroundEnemy)         // 페일하드
DECLARE_SPRITE_MONSTER(CBattleImp, CBattleFlyingEnemy)              // 임프
DECLARE_SPRITE_MONSTER(CBattleMadrake, CBattleGroundEnemy)          // 만드레이크
DECLARE_SPRITE_MONSTER(CBattleBalrog, CBattleGroundEnemy)           // 발로그
DECLARE_SPRITE_MONSTER(CBattleGigantes, CBattleGroundEnemy)         // 기간테스
DECLARE_SPRITE_MONSTER(CBattleRevenant, CBattleGroundEnemy)         // 레브넌트
DECLARE_SPRITE_MONSTER(CBattleJackALantern, CBattleGroundEnemy)     // 잭어랜턴
DECLARE_SPRITE_MONSTER(CBattleEternalBurn, CBattleGroundEnemy)      // 이터널_번
DECLARE_SPRITE_MONSTER(CBattlePoltergeist, CBattleGroundEnemy)      // 폴터가이스트
DECLARE_SPRITE_MONSTER(CBattleAsura, CBattleGroundEnemy)            // 아수라
DECLARE_SPRITE_MONSTER(CBattleSavageWarrior, CBattleGroundEnemy)    // 세비지워리어
DECLARE_SPRITE_MONSTER(CBattleLeviathan, CBattleGroundEnemy)        // 레비아탄
DECLARE_SPRITE_MONSTER(CBattleGoldenGuard, CBattleGroundEnemy)      // 골든가드
DECLARE_SPRITE_MONSTER(CBattleBelial, CBattleGroundEnemy)           // 베리얼
DECLARE_SPRITE_MONSTER(CBattleGoldDragon, CBattleGroundEnemy)       // 골드드래곤
DECLARE_SPRITE_MONSTER(CBattleWhiteDragon, CBattleGroundEnemy)      // 화이트드래곤
DECLARE_SPRITE_MONSTER(CBattleBlackDragon, CBattleGroundEnemy)      // 블랙드래곤
DECLARE_SPRITE_MONSTER(CBattleLilith, CBattleGroundEnemy)           // 릴리스
DECLARE_SPRITE_MONSTER(CBattleAmon, CBattleGroundEnemy)             // 아몬
DECLARE_SPRITE_MONSTER(CBattleSkelMaster, CBattleGroundEnemy)       // 스켈마스터
DECLARE_SPRITE_MONSTER_X_MSG(CBattleAkhenaton, CBattleGroundEnemy)  // 아케나톤
DECLARE_SPRITE_MONSTER_X_MSG(CBattleStianAarstad, CBattleGroundEnemy) // 스티안_아쉬타드
DECLARE_SPRITE_MONSTER_X_MSG(CBattleGrandeur, CBattleGroundEnemy)   // 그랑데
DECLARE_SPRITE_MONSTER_X_MSG(CBattleChristianSchultz, CBattleGroundEnemy) // 크리스챤_슐츠
DECLARE_SPRITE_MONSTER_X_MSG(CBattleArbitersHeritage01, CBattleGroundEnemy) // 아비터스_헤리티지_두목
DECLARE_SPRITE_MONSTER(CBattleArbitersHeritage02, CBattleGroundEnemy) // 아비터스_헤리티지_부하
DECLARE_SPRITE_MONSTER(CBattleArbitersHeritage03, CBattleGroundEnemy) // 아비터스_헤리티지_환영
DECLARE_SPRITE_MONSTER_X_MSG(CBattleShagrahMarklund, CBattleGroundEnemy) // 샤그라_마르크룬드
DECLARE_SPRITE_MONSTER_X_MSG(CBattleVintersorg, CBattleGroundEnemy) // 빈테르쇠르그
DECLARE_SPRITE_MONSTER_X_MSG(CBattleNagashAarseth, CBattleGroundEnemy) // 나가쉬_아르세스
DECLARE_SPRITE_MONSTER_X_MSG(CBattleDanielFredriksson, CBattleGroundEnemy) // 다니엘_후레드릭손
DECLARE_SPRITE_MONSTER_X_MSG(CBattleEmpenzaRammstein, CBattleGroundEnemy) // 엠펜저_람스타인
DECLARE_SPRITE_MONSTER_X_MSG(CBattleAronemile, CBattleGroundEnemy)  // 아론_에밀
DECLARE_SPRITE_MONSTER_X_MSG(CBattleCuscoemile, CBattleGroundEnemy) // 쿠스코_에밀
DECLARE_SPRITE_MONSTER_X_MSG(CBattleElizabethBathory, CBattleGroundEnemy) // 엘리자베스_바소리
DECLARE_SPRITE_MONSTER_X_MSG(CBattleBehrman, CBattleGroundEnemy)    // 베어먼
DECLARE_SPRITE_MONSTER_X_MSG(CBattleAxelrudipell, CBattleGroundEnemy) // 악셀_루디_펠
DECLARE_SPRITE_MONSTER_X_MSG(CBattleOldMan1, CBattleGroundEnemy)    // 노인1
DECLARE_SPRITE_MONSTER_X_MSG(CBattleOldMan2, CBattleGroundEnemy)    // 노인2
DECLARE_SPRITE_MONSTER_X_MSG(CBattleOldMan3, CBattleGroundEnemy)    // 노인3
DECLARE_SPRITE_MONSTER_X_MSG(CBattleOldMan4, CBattleGroundEnemy)    // 노인4
DECLARE_SPRITE_MONSTER_X_MSG(CBattleOldMan5, CBattleGroundEnemy)    // 노인5
DECLARE_SPRITE_MONSTER_X_MSG(CBattleOldMan6, CBattleGroundEnemy)    // 노인6
DECLARE_SPRITE_MONSTER_X_MSG(CBattleLeighrantz, CBattleGroundEnemy) // 레이그란츠
DECLARE_SPRITE_MONSTER_X_MSG(CBattleWindElementel, CBattleGroundEnemy) // 윈드엘레멘탈
DECLARE_SPRITE_MONSTER_X_MSG(CBattleWaterElementel, CBattleGroundEnemy) // 워터엘레멘탈
DECLARE_SPRITE_MONSTER_FX_MSG(CBattleFireElement, CBattleFlyingEnemy) // 화이어엘레멘탈
DECLARE_SPRITE_MONSTER(CBattleEmpireWomanOfficer, CBattleGroundEnemy) // 왕국여장교
DECLARE_SPRITE_MONSTER(CBattleWistenKreutzerOne, CBattleGroundEnemy) // 위스텐_크로이체르_
DECLARE_SPRITE_MONSTER(CBattleWistenKreutzerTwo, CBattleGroundEnemy) // 위스텐_크로이체르__
DECLARE_SPRITE_MONSTER(CBattleEmpireSoldierNewbie, CBattleGroundEnemy) // 제국병사신참
DECLARE_SPRITE_MONSTER(CBattleStianAarstadsFamily, CBattleGroundEnemy) // 도적단원
DECLARE_SPRITE_MONSTER(CBattleHirth, CBattleGroundEnemy)            // 허스
DECLARE_SPRITE_MONSTER(CBattleGrantz, CBattleGroundEnemy)           // 그란츠
DECLARE_SPRITE_MONSTER(CBattleSacubus, CBattleGroundEnemy)          // 서큐버스
DECLARE_SPRITE_MONSTER(CBattleGideon, CBattleFlyingEnemy)           // 기데온
DECLARE_SPRITE_MONSTER(CBattleZonbi, CBattleGroundEnemy)            // 흑사병_좀비
DECLARE_SPRITE_MONSTER(CBattleGobulin, CBattleGroundEnemy)          // 고블린
DECLARE_SPRITE_MONSTER(CBattleGobulin2, CBattleGroundEnemy)         // 홉고블린
DECLARE_SPRITE_MONSTER(CBattleLittleMeamade, CBattleGroundEnemy)    // 리틀_머메이드
DECLARE_SPRITE_MONSTER(CBattleLittleMeamade2, CBattleGroundEnemy)   // 머메이드_로드
DECLARE_SPRITE_MONSTER(CBattleBakGi, CBattleFlyingEnemy)            // 나선박쥐
DECLARE_SPRITE_MONSTER(CBattleBoneFighter, CBattleGroundEnemy)      // 해골병사
DECLARE_SPRITE_MONSTER(CBattleZoonBie, CBattleGroundEnemy)          // 좀비
DECLARE_SPRITE_MONSTER(CBattleHeapari1, CBattleGroundEnemy)         // 젤리피쉬
DECLARE_SPRITE_MONSTER(CBattleHeapari2, CBattleGroundEnemy)         // 텐타클
DECLARE_SPRITE_MONSTER(CBattleHeapari3, CBattleGroundEnemy)         // 크라켄
DECLARE_SPRITE_MONSTER(CBattleGilotinX, CBattleGroundEnemy)         // 길로틴
DECLARE_SPRITE_MONSTER(CBattleNecromanse, CBattleGroundEnemy)       // 네크로만서

#endif // ARC_BATTLEMONSTER_H
