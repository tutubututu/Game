#ifndef _CARD_BUILDER_H_   // 防止头文件重复包含
#define _CARD_BUILDER_H_

#include "cocos2d.h"
#include "Card.h"

/**
 * 卡牌精灵构建器（静态工具类）
 * 职责：根据 Card 纯数据模型，动态构建完整的卡牌显示精灵（组合背景、数字、花色图标）
 * 用途：将视图构建与数据模型分离，外部只需调用此类的静态方法即可获得可视卡牌
 */
class CardBuilder
{
public:
    /**
     * 根据卡牌数据构建卡牌精灵
     * @param card 卡牌数据指针（非空，包含花色和点数信息）
     * @return 构建好的 Sprite 指针（已组合背景、数字和花色，可直接添加到场景）
     *
     * 实现原理：
     *   1. 获取卡牌背景纹理（card_general.png）
     *   2. 根据花色和点数，分别加载中央大数字、左上角小数字、右上角花色图标
     *   3. 将这些部件作为子节点添加到背景精灵上，返回完整的卡牌精灵
     */
    static cocos2d::Sprite* buildCardSprite(Card* card);
};

#endif // !_CARD_BUILDER_H_