#ifndef _UTIL_H_
#define _UTIL_H_

#include "cocos2d.h"
#include "Card.h"
#include <functional>
#include <unordered_map>

/**
 * 移动精灵到目标位置（带动画）
 * @param sprite    要移动的精灵
 * @param targetPos 目标位置（世界坐标）
 * @param duration  动画时长（秒）
 * @param onFinish  动画结束时的回调（可选）
 */
void moveCardToPosition(cocos2d::Sprite* sprite,
                        const cocos2d::Vec2& targetPos,
                        float duration,
                        std::function<void()> onFinish = nullptr);

/**
 * 刷新手牌堆叠区的 Z 轴顺序（不改变位置）
 * @param handStack   手牌堆栈（底部→顶部）
 * @param cardSprites 卡牌到精灵的映射
 *
 * 功能：根据 handStack 的顺序，为每个非顶部牌的精灵设置 LocalZOrder（0,1,2...），
 *       使底部牌在上层（或下层，取决于需求），通常用于视觉叠放。
 */
void refreshStackOrder(const std::vector<Card*>& handStack,
    std::unordered_map<Card*, cocos2d::Sprite*>& cardSprites);

/**
 * 完全重建所有卡牌精灵（全量刷新）
 * @param parent          父节点（添加到场景的节点）
 * @param handStack       手牌堆栈
 * @param tableCards      桌面牌列表
 * @param tablePositions  桌面牌的位置映射（Card* → Vec2）
 * @param handTopPos      手牌顶部牌的显示位置
 * @param handStackPos    手牌堆叠区的基准位置
 * @param cardSprites     输出参数：重建后的精灵映射表
 */
void rebuildAllSprites(cocos2d::Node* parent,
                       const std::vector<Card*>& handStack,
                       const std::vector<Card*>& tableCards,
                       const std::unordered_map<Card*, cocos2d::Vec2>& tablePositions,
                       const cocos2d::Vec2& handTopPos,
                       const cocos2d::Vec2& handStackPos,
                       std::unordered_map<Card*, cocos2d::Sprite*>& cardSprites);

/**
 * 根据卡牌数据创建精灵（委托给 CardBuilder::buildCardSprite）
 * @param card 卡牌数据
 * @return 构建好的精灵
 */
cocos2d::Sprite* createCardSprite(Card* card);

/**
 * 判断卡牌是否在容器的第一个位置（常用于桌面牌点击限制）
 * @param cards 卡牌容器
 * @param card  待判断的卡牌
 * @return 若 card 是 cards 的第一个元素，返回 true；否则 false
 */
bool isCardFirstInVector(const std::vector<Card*>& cards, const Card* card);

/**
 * 为手牌堆叠区应用偏移位置和 zOrder（实现错开堆叠效果）
 * @param handStack   手牌堆栈（底部→顶部）
 * @param cardSprites 卡牌到精灵的映射
 * @param basePos     堆叠区的基准中心位置（不偏移时的统一位置）
 * @param offsetX     每张牌的 X 方向偏移量（正数向右）
 * @param offsetY     每张牌的 Y 方向偏移量（正数向上，负数向下）
 *
 * 说明：从底部牌开始，第 0 张牌偏移 0 倍，第 1 张牌偏移 1 倍，依此类推。
 *       同时设置 LocalZOrder 保证层级正确。
 */
void applyStackOffset(const std::vector<Card*>& handStack,
                      std::unordered_map<Card*, cocos2d::Sprite*>& cardSprites,
                      const cocos2d::Vec2& basePos,
                      float offsetX,
                      float offsetY);

/**
 * 检测触摸点是否命中手牌堆叠区中的任意一张牌
 * @param handStack   手牌堆栈
 * @param cardSprites 卡牌到精灵的映射
 * @param touchPos    触摸点（世界坐标）
 * @return 命中任意堆叠牌返回 true，否则 false
 *
 * 注意：只检测非顶部牌（堆叠区），顶部牌不在此检测范围内。
 */
bool isHitStackArea(const std::vector<Card*>& handStack,
                    const std::unordered_map<Card*, cocos2d::Sprite*>& cardSprites,
                    const cocos2d::Vec2& touchPos);

/**
 * 检测触摸点是否命中桌面牌，并应用可点击判断策略
 * @param tableCards     桌面牌列表
 * @param cardSprites    卡牌到精灵的映射
 * @param touchPos       触摸点（世界坐标）
 * @param isClickable    自定义可点击判断函数（接收 Card*，返回 bool）
 * @param outHitCard     输出参数：命中的卡牌（若未命中则为 nullptr）
 * @param outHitSprite   输出参数：命中的精灵（若未命中则为 nullptr）
 * @return 命中一张且 isClickable 返回 true 时返回 true；否则 false
 *
 * 说明：遍历桌面牌，找到第一个包围盒包含触摸点的牌，然后调用 isClickable 判断是否允许点击。
 *       若允许，则通过 outHitCard/outHitSprite 传出，并返回 true。
 */
bool hitTestTableCards(const std::vector<Card*>& tableCards,
                       const std::unordered_map<Card*, cocos2d::Sprite*>& cardSprites,
                       const cocos2d::Vec2& touchPos,
                       std::function<bool(Card*)> isClickable,
                       Card*& outHitCard,
                       cocos2d::Sprite*& outHitSprite);

#endif // !_UTIL_H_