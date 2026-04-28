#include "card.h"

USING_NS_CC;

// ==================== 静态工具函数：获取花色对应的字符串名称 ====================
std::string Card::getSuitName(CardSuitType suit)
{
    switch (suit)
    {
    case CST_HEARTS:   return "heart";   // 红桃
    case CST_SPADES:   return "spade";   // 黑桃
    case CST_DIAMONDS: return "diamond"; // 方块
    case CST_CLUBS:    return "club";    // 梅花
    default:           return "";        // 无效花色返回空字符串
    }
}

// ==================== 静态工具函数：获取点数对应的显示字符 ====================
std::string Card::getFaceName(CardFaceType face)
{
    switch (face)
    {
    case CFT_ACE:   return "A";
    case CFT_TWO:   return "2";
    case CFT_THREE: return "3";
    case CFT_FOUR:  return "4";
    case CFT_FIVE:  return "5";
    case CFT_SIX:   return "6";
    case CFT_SEVEN: return "7";
    case CFT_EIGHT: return "8";
    case CFT_NINE:  return "9";
    case CFT_TEN:   return "10";
    case CFT_JACK:  return "J";
    case CFT_QUEEN: return "Q";
    case CFT_KING:  return "K";
    default:        return "";           // 无效点数返回空字符串
    }
}

// ==================== 静态工具函数：判断花色是否为红色 ====================
bool Card::isRedSuit(CardSuitType suit)
{
    return (suit == CST_HEARTS || suit == CST_DIAMONDS);
}

// ==================== 获取卡牌背景图片路径 ====================
std::string Card::getBackgroundPath()
{
    return "res/card_general.png";
}

// ==================== 获取大数字图片路径 ====================
// 规则：res/number/big_{color}_{rank}.png
// 例如：res/number/big_red_A.png, res/number/big_black_2.png
std::string Card::getBigNumberPath(CardFaceType face, CardSuitType suit)
{
    std::string faceStr = getFaceName(face);
    if (faceStr.empty()) return "";                     // 点数无效
    std::string color = isRedSuit(suit) ? "red" : "black";
    return "res/number/big_" + color + "_" + faceStr + ".png";
}

// ==================== 获取小数字图片路径 ====================
// 规则：res/number/small_{color}_{rank}.png
// 例如：res/number/small_red_A.png
std::string Card::getSmallNumberPath(CardFaceType face, CardSuitType suit)
{
    std::string faceStr = getFaceName(face);
    if (faceStr.empty()) return "";
    std::string color = isRedSuit(suit) ? "red" : "black";
    return "res/number/small_" + color + "_" + faceStr + ".png";
}

// ==================== 获取花色图标路径 ====================
// 规则：res/suits/{suitName}.png，例如 res/suits/heart.png
std::string Card::getSuitIconPath(CardSuitType suit)
{
    std::string suitStr = getSuitName(suit);
    if (suitStr.empty()) return "";
    return "res/suits/" + suitStr + ".png";
}

// ==================== 工厂方法：创建卡牌对象（自动加入自动释放池） ====================
Card* Card::create(CardFaceType face, CardSuitType suit)
{
    // 参数有效性检查：花色和点数不能在 NONE 或超出范围
    if (face <= CFT_NONE || face >= CFT_NUM_CARD_FACE_TYPES ||
        suit <= CST_NONE || suit >= CST_NUM_CARD_SUIT_TYPES)
    {
        return nullptr;
    }
    Card* card = new Card();          // 分配内存
    if (card && card->init(face, suit))
    {
        card->autorelease();          // 加入自动释放池，由 Cocos2d-x 管理生命周期
        return card;
    }
    delete card;                      // 初始化失败时释放内存
    return nullptr;
}

// ==================== 初始化方法 ====================
bool Card::init(CardFaceType face, CardSuitType suit)
{
    _face = face;                     // 保存点数
    _suit = suit;                     // 保存花色
    _userData = nullptr;              // 用户数据指针初始化为空
    return true;
}