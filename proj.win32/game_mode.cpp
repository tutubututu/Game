#include <algorithm>
#include <cmath>
#include "game_mode.h"

// ==================== 构造与析构 ====================
GameMode::GameMode() {}

GameMode::~GameMode() { clear(); }

// ==================== 初始化 ====================
void GameMode::init(const std::vector<Card*>& handStack, const std::vector<Card*>& tableCards)
{
    _handStack = handStack;      // 复制手牌堆栈（底部→顶部）
    _tableCards = tableCards;    // 复制桌面牌列表
    while (!_history.empty()) _history.pop(); // 清空旧历史记录
}

// ==================== 手牌内移动（堆叠区某张牌翻到顶部） ====================
bool GameMode::moveHandCardToTop(Card* card)
{
    // 1. 基础有效性检查
    if (_handStack.empty()) return false;
    if (card == _handStack.back()) return false; // 已经是顶部，无需移动

    // 2. 查找 card 在手牌堆中的位置
    auto it = std::find(_handStack.begin(), _handStack.end(), card);
    if (it == _handStack.end()) return false;

    // 3. 记录移动前的索引和当前顶部牌
    int oldIndex = std::distance(_handStack.begin(), it);
    Card* oldTop = _handStack.back();

    // 4. 将本次操作压入历史栈
    MoveRecord rec{ MoveType::HAND_TO_TOP, card, oldTop, oldIndex };
    _history.push(rec);

    // 5. 执行数据变更
    _handStack.erase(it);                 // 移除被移动的牌
    if (oldTop) 
    {
        auto oldIt = std::find(_handStack.begin(), _handStack.end(), oldTop);
        if (oldIt != _handStack.end()) _handStack.erase(oldIt); // 移除原顶部牌
    }
    _handStack.push_back(card);           // 将被移动的牌放到栈顶
    return true;
}

// ==================== 桌面牌移动到顶部（匹配点数差1） ====================
bool GameMode::moveTableCardToTop(Card* card)
{
    // 1. 手牌不能为空
    if (_handStack.empty()) return false;
    Card* top = _handStack.back();
    if (!top) return false;

    // 2. 检查点数差是否为1（核心规则）
    int diff = std::abs((int)card->getFace() - (int)top->getFace());
    if (diff != 1) return false;

    // 3. 检查 card 是否存在于桌面牌列表中，并记录原索引
    auto it = std::find(_tableCards.begin(), _tableCards.end(), card);
    if (it == _tableCards.end()) return false;
    int tableIdx = std::distance(_tableCards.begin(), it);

    // 4. 压入历史记录
    Card* oldTop = top;
    MoveRecord rec{ MoveType::TABLE_TO_TOP, card, oldTop, -1, tableIdx };
    _history.push(rec);

    // 5. 执行数据变更
    _tableCards.erase(it);                // 从桌面移除卡牌
    auto oldIt = std::find(_handStack.begin(), _handStack.end(), oldTop);
    if (oldIt != _handStack.end()) _handStack.erase(oldIt); // 移除原顶部牌
    _handStack.push_back(card);           // 将桌面牌添加到手牌顶部
    return true;
}

// ==================== 回退上一次操作 ====================
bool GameMode::undo()
{
    if (_history.empty()) return false;
    MoveRecord rec = _history.top();
    _history.pop();

    if (rec.type == MoveType::HAND_TO_TOP) 
    {
        // ----- 回退手牌内移动 -----
        // 当前状态：rec.movedCard 在手牌顶部，rec.oldTopCard 已被移除
        // 目标：将 rec.movedCard 移回其原来的位置，恢复 rec.oldTopCard 到顶部

        // 移除当前顶部的 movedCard
        auto it = std::find(_handStack.begin(), _handStack.end(), rec.movedCard);
        if (it != _handStack.end()) _handStack.erase(it);

        // 恢复旧顶部牌（加到栈顶）
        if (rec.oldTopCard) 
        {
            _handStack.push_back(rec.oldTopCard);
        }

        // 将 movedCard 插入回原先的索引位置
        if (rec.movedCardIndex >= 0 && rec.movedCardIndex <= (int)_handStack.size()) 
        {
            _handStack.insert(_handStack.begin() + rec.movedCardIndex, rec.movedCard);
        }
        else 
        {
            _handStack.insert(_handStack.begin(), rec.movedCard); // 安全回退
        }
    }
    else if (rec.type == MoveType::TABLE_TO_TOP) 
    {
        // ----- 回退桌面牌移动 -----
        // 当前状态：rec.movedCard 在手牌顶部，rec.oldTopCard 已被移除
        // 目标：将 rec.movedCard 移回桌面原位置，恢复 rec.oldTopCard 到手牌顶部

        // 1. 从手牌顶部移除 movedCard
        if (!_handStack.empty() && _handStack.back() == rec.movedCard)
        {
            _handStack.pop_back();
        }

        // 2. 恢复旧顶部牌到顶部
        if (rec.oldTopCard) 
        {
            _handStack.push_back(rec.oldTopCard);
        }

        // 3. 将 movedCard 插回桌面牌列表的原索引位置
        if (rec.tableCardIndex >= 0 && rec.tableCardIndex <= (int)_tableCards.size()) 
        {
            _tableCards.insert(_tableCards.begin() + rec.tableCardIndex, rec.movedCard);
        }
        else 
        {
            _tableCards.push_back(rec.movedCard); // 防御性代码
        }
    }
    return true;
}

// ==================== 清空所有数据 ====================
void GameMode::clear()
{
    _handStack.clear();
    _tableCards.clear();
    while (!_history.empty()) _history.pop();
}