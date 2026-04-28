#include "util.h"
#include "card_builder.h"

USING_NS_CC;

// ==================== 移动精灵到指定位置（带动画和回调） ====================
void moveCardToPosition(Sprite* sprite, const Vec2& targetPos, float duration, std::function<void()> onFinish)
{
    if (!sprite) return;
    auto moveTo = MoveTo::create(duration, targetPos);
    if (onFinish) 
    {
        // 播放动画，结束后执行回调
        sprite->runAction(Sequence::create(moveTo, CallFunc::create(onFinish), nullptr));
    }
    else 
    {
        sprite->runAction(moveTo);
    }
}

// ==================== 刷新手牌堆叠区的 Z 轴顺序（仅调整层级，不移动位置） ====================
void refreshStackOrder(const std::vector<Card*>& handStack,
                       std::unordered_map<Card*, Sprite*>& cardSprites)
{
    if (handStack.size() < 2) return;  // 至少需要一张非顶部牌
    int zOrder = 0;
    // 遍历所有非顶部牌（下标 0 到 size-2）
    for (int i = 0; i < handStack.size() - 1; ++i) 
    {
        Card* card = handStack.at(i);
        auto it = cardSprites.find(card);
        if (it != cardSprites.end()) 
        {
            it->second->setLocalZOrder(zOrder++);  // 按顺序设置层级
        }
    }
}

// ==================== 完全重建所有卡牌精灵（全量刷新） ====================
void rebuildAllSprites(cocos2d::Node* parent,
                       const std::vector<Card*>& handStack,
                       const std::vector<Card*>& tableCards,
                       const std::unordered_map<Card*, cocos2d::Vec2>& tablePositions,
                       const cocos2d::Vec2& handTopPos,
                       const cocos2d::Vec2& handStackPos,
                       std::unordered_map<Card*, cocos2d::Sprite*>& cardSprites)
{
    // 1. 清除所有现有的卡牌精灵
    for (auto& pair : cardSprites) 
    {
        if (pair.second) pair.second->removeFromParentAndCleanup(true);
    }
    cardSprites.clear();

    // 2. 创建手牌顶部牌（单独位置）
    if (!handStack.empty()) 
    {
        Card* topCard = handStack.back();
        auto sprite = createCardSprite(topCard);
        if (sprite) 
        {
            sprite->setPosition(handTopPos);
            parent->addChild(sprite);
            cardSprites[topCard] = sprite;
        }
    }

    // 3. 创建手牌堆叠区（除顶部牌以外的所有牌，全部放在同一基准点）
    int zOrder = 0;
    for (Card* card : handStack)
    {
        if (card == handStack.back()) continue;  // 跳过顶部牌
        auto sprite = createCardSprite(card);
        if (sprite) 
        {
            sprite->setPosition(handStackPos);
            sprite->setLocalZOrder(zOrder++);   // 简单叠放，后续可能用 applyStackOffset 重新排列
            parent->addChild(sprite);
            cardSprites[card] = sprite;
        }
    }

    // 4. 创建桌面牌精灵（位置由 tablePositions 映射决定）
    for (Card* card : tableCards)
    {
        auto it = tablePositions.find(card);
        if (it == tablePositions.end()) continue;
        auto sprite = createCardSprite(card);
        if (sprite) 
        {
            sprite->setPosition(it->second);
            parent->addChild(sprite);
            cardSprites[card] = sprite;
        }
    }
}

// ==================== 根据卡牌数据创建精灵（委托给 CardBuilder） ====================
Sprite* createCardSprite(Card* card)
{
    return CardBuilder::buildCardSprite(card);
}

// ==================== 判断卡牌是否在容器的第一个位置 ====================
bool isCardFirstInVector(const std::vector<Card*>& cards, const Card* card)
{
    if (cards.empty()) return false;
    return cards.front() == card;
}

// ==================== 为手牌堆叠区应用偏移位置和 zOrder（实现错开堆叠效果） ====================
void applyStackOffset(const std::vector<Card*>& handStack,
    std::unordered_map<Card*, cocos2d::Sprite*>& cardSprites,
    const cocos2d::Vec2& basePos,
    float offsetX,
    float offsetY)
{
    if (handStack.size() < 2) return;  // 至少需要一张非顶部牌

    int stackIndex = 0;  // 底部牌偏移量最小，越往上偏移越大
    for (Card* card : handStack)
    {
        if (card == handStack.back()) continue;  // 跳过顶部牌
        auto it = cardSprites.find(card);
        if (it != cardSprites.end()) 
        {
            // 计算偏移后位置：第0张偏移0倍，第1张偏移1倍，依此类推
            cocos2d::Vec2 pos = basePos + cocos2d::Vec2(offsetX * stackIndex, offsetY * stackIndex);
            it->second->setPosition(pos);
            it->second->setLocalZOrder(stackIndex);  // 层级与偏移量同步，底牌在下
            stackIndex++;
        }
    }
}

// ==================== 检测触摸点是否命中手牌堆叠区中的任意一张牌 ====================
bool isHitStackArea(const std::vector<Card*>& handStack,
    const std::unordered_map<Card*, cocos2d::Sprite*>& cardSprites,
    const cocos2d::Vec2& touchPos)
{
    if (handStack.size() < 2) return false;
    // 只检测非顶部牌（下标 0 到 size-2）
    for (size_t i = 0; i < handStack.size() - 1; ++i)
    {
        Card* card = handStack[i];
        auto it = cardSprites.find(card);
        if (it != cardSprites.end()) 
        {
            cocos2d::Sprite* sprite = it->second;
            if (sprite && sprite->getBoundingBox().containsPoint(touchPos)) 
            {
                return true;
            }
        }
    }
    return false;
}

// ==================== 检测触摸点是否命中桌面牌，并应用可点击判断策略 ====================
bool hitTestTableCards(const std::vector<Card*>& tableCards,
    const std::unordered_map<Card*, cocos2d::Sprite*>& cardSprites,
    const cocos2d::Vec2& touchPos,
    std::function<bool(Card*)> isClickable,
    Card*& outHitCard,
    cocos2d::Sprite*& outHitSprite)
{
    for (Card* card : tableCards)
    {
        auto it = cardSprites.find(card);
        if (it == cardSprites.end()) continue;
        Sprite* sprite = it->second;
        if (sprite->getBoundingBox().containsPoint(touchPos)) 
        {
            // 如果提供了可点击判断函数，且返回 false，则跳过这张牌
            if (isClickable && !isClickable(card))
            {
                continue;
            }
            outHitCard = card;
            outHitSprite = sprite;
            return true;
        }
    }
    return false;
}