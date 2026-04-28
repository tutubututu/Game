// GameMode.h
#ifndef _GAME_MODE_H_
#define _GAME_MODE_H_

#include "Card.h"
#include <vector>
#include <stack>

// ==================== 移动类型枚举（用于历史记录） ====================
enum class MoveType
{
    HAND_TO_TOP,      // 手牌内移动（将堆叠区某牌移动到顶部，替换原顶部牌）
    TABLE_TO_TOP      // 桌面牌移动到顶部（匹配成功后，桌面牌飞到手牌顶部并替换原顶部牌）
};

// ==================== 移动记录（用于数据回退） ====================
struct MoveRecord 
{
    MoveType type;              // 操作类型
    Card* movedCard;            // 被移动的卡牌（参与移动的那张牌）
    Card* oldTopCard;           // 被替换的旧顶部牌（移动前的手牌顶部牌）
    int movedCardIndex;         // 仅用于 HAND_TO_TOP：记录 movedCard 在手牌堆中的原索引（用于精确回退）
    int tableCardIndex;         // 仅用于 TABLE_TO_TOP：记录 movedCard 在桌面牌列表中的原索引（用于精确回退）
};

// ==================== 游戏逻辑模块（纯数据层，不含显示） ====================
class GameMode
{
public:
    GameMode();
    ~GameMode();

    /**
     * 初始化游戏数据（手牌堆栈和桌面牌列表）
     * @param handStack  手牌堆栈（顺序：底部 → 顶部，尾部为顶部牌）
     * @param tableCards 桌面牌列表（无特定顺序，但可点击规则由外部用位置判断）
     *
     * 注意：本类不负责 Card 对象的内存管理，外部需保证指针有效
     */
    void init(const std::vector<Card*>& handStack, const std::vector<Card*>& tableCards);

    // ========== 核心逻辑接口 ==========
    /**
     * 手牌内移动：将手牌中非顶部的某张牌移动到顶部，替换原顶部牌
     * @param card 要移动的卡牌（必须存在于 _handStack 中，且不是当前顶部牌）
     * @return 移动成功返回 true（会记录历史），失败返回 false
     *
     * 效果：
     *   1. 从原位置移除 card
     *   2. 移除当前顶部牌 oldTop
     *   3. 将 card 添加到栈顶（成为新顶部牌）
     */
    bool moveHandCardToTop(Card* card);

    /**
     * 桌面牌移动到顶部：检查桌面牌与当前顶部牌点数差是否为1，若是则移动并替换顶部牌
     * @param card 用户点击的桌面牌（必须存在于 _tableCards 中）
     * @return 移动成功返回 true（会记录历史），失败返回 false（点数不匹配或数据无效）
     *
     * 效果：
     *   1. 从桌面牌列表移除 card
     *   2. 移除当前手牌顶部牌 oldTop
     *   3. 将 card 添加到手牌栈顶（成为新顶部牌）
     */
    bool moveTableCardToTop(Card* card);

    /**
     * 回退上一次操作（撤销最近的 HAND_TO_TOP 或 TABLE_TO_TOP）
     * @return 成功返回 true，历史记录为空时返回 false
     *
     * 回退逻辑：
     *   - HAND_TO_TOP：将 movedCard 从顶部移除，恢复 oldTopCard 到顶部，并将 movedCard 插回原索引
     *   - TABLE_TO_TOP：将 movedCard 从手牌顶部移除，恢复 oldTopCard 到顶部，并将 movedCard 插回桌面牌原索引
     */
    bool undo();
    bool canUndo() const { return !_history.empty(); }

    // ========== 查询接口 ==========
    const std::vector<Card*>& getHandStack() const { return _handStack; }   // 手牌堆（底部→顶部）
    const std::vector<Card*>& getTableCards() const { return _tableCards; } // 桌面牌列表
    Card* getTopCard() const { return _handStack.empty() ? nullptr : _handStack.back(); } // 当前手牌顶部牌

    // 清理所有数据（清空容器和历史记录）
    void clear();

private:
    std::vector<Card*> _handStack;   // 手牌堆栈：尾部为顶部牌，底部为栈底牌
    std::vector<Card*> _tableCards;  // 桌面牌列表
    std::stack<MoveRecord> _history; // 操作历史栈（用于回退）
};

#endif