#ifndef _CARD_H_
#define _CARD_H_

#include "cocos2d.h"

// ==================== 花色枚举 ====================
// 注意：CST_NONE = -1 表示无效花色，正常花色从 0 开始
enum CardSuitType
{
    CST_NONE = -1,          // 无效花色
    CST_CLUBS,              // 梅花 (?)
    CST_DIAMONDS,           // 方块 (?)
    CST_HEARTS,             // 红桃 (?)
    CST_SPADES,             // 黑桃 (?)
    CST_NUM_CARD_SUIT_TYPES // 花色种类数量（用于循环）
};

// ==================== 点数枚举 ====================
// 注意：CFT_NONE = -1 表示无效点数，正常点数从 0 开始
enum CardFaceType
{
    CFT_NONE = -1,          // 无效点数
    CFT_ACE,                // A
    CFT_TWO,                // 2
    CFT_THREE,              // 3
    CFT_FOUR,               // 4
    CFT_FIVE,               // 5
    CFT_SIX,                // 6
    CFT_SEVEN,              // 7
    CFT_EIGHT,              // 8
    CFT_NINE,               // 9
    CFT_TEN,                // 10
    CFT_JACK,               // J
    CFT_QUEEN,              // Q
    CFT_KING,               // K
    CFT_NUM_CARD_FACE_TYPES // 点数种类数量（用于循环）
};

// ==================== 卡牌数据模型（纯数据，继承 Ref 以便使用引用计数） ====================
class Card : public cocos2d::Ref
{
public:
    // 工厂方法：创建卡牌对象（自动 autorelease）
    static Card* create(CardFaceType face, CardSuitType suit);

    // 初始化方法（由 create 内部调用）
    bool init(CardFaceType face, CardSuitType suit);

    // ========== 数据访问 ==========
    CardFaceType getFace() const { return _face; }   // 获取点数
    CardSuitType getSuit() const { return _suit; }   // 获取花色

    // ========== 静态工具方法（供外部构建精灵时使用） ==========
    // 获取卡牌背景图片路径（固定为 "res/card_general.png"）
    static std::string getBackgroundPath();

    // 获取大数字图片路径（例如 "res/number/big_red_A.png"）
    static std::string getBigNumberPath(CardFaceType face, CardSuitType suit);

    // 获取小数字图片路径（例如 "res/number/small_black_2.png"）
    static std::string getSmallNumberPath(CardFaceType face, CardSuitType suit);

    // 获取花色图标路径（例如 "res/suits/club.png"）
    static std::string getSuitIconPath(CardSuitType suit);

    // 获取花色对应的字符串名称（用于拼接路径）
    static std::string getSuitName(CardSuitType suit);

    // 获取点数对应的显示字符（"A", "2", ..., "K"）
    static std::string getFaceName(CardFaceType face);

    // 判断花色是否为红色（红桃或方块）
    static bool isRedSuit(CardSuitType suit);

    // ========== 用户数据（可用于存储额外信息，如卡牌 ID、索引等） ==========
    void setUserData(void* data) { _userData = data; }
    void* getUserData() const { return _userData; }

private:
    Card() {}                            // 构造函数私有，禁止栈对象创建
    virtual ~Card() {}                   // 析构函数（虚函数，支持继承）

    CardFaceType _face;                  // 点数
    CardSuitType _suit;                  // 花色
    void* _userData;                     // 用户自定义数据指针（不负责内存管理）
};

#endif // !_CARD_H_