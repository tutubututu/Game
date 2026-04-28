#include "card_builder.h"

USING_NS_CC;

// ==================== 构建卡牌精灵 ====================
// 功能：根据 Card 数据模型，组合背景、大数字、小数字、花色图标，生成完整的卡牌精灵
Sprite* CardBuilder::buildCardSprite(Card* card)
{
    // 1. 参数有效性检查
    if (!card) return nullptr;

    // 2. 加载卡牌背景纹理（从纹理缓存中获取，已在 LoadScene 中预加载）
    auto bgTex = Director::getInstance()->getTextureCache()->getTextureForKey(Card::getBackgroundPath());
    if (!bgTex) return nullptr;                // 背景缺失，无法构建
    auto cardSprite = Sprite::createWithTexture(bgTex);   // 创建背景精灵
    Size cardSize = cardSprite->getContentSize();          // 获取卡牌尺寸（背景图尺寸）

    // ---------- 3. 添加中央大数字 ----------
    std::string bigPath = Card::getBigNumberPath(card->getFace(), card->getSuit());
    if (auto bigTex = Director::getInstance()->getTextureCache()->getTextureForKey(bigPath))
    {
        auto bigNum = Sprite::createWithTexture(bigTex);
        bigNum->setPosition(cardSize.width / 2, cardSize.height / 2);  // 居中
        bigNum->setScale(0.8f);          // 缩放至合适大小
        cardSprite->addChild(bigNum);
    }

    // ---------- 4. 添加左上角小数字 ----------
    std::string smallPath = Card::getSmallNumberPath(card->getFace(), card->getSuit());
    if (auto smallTex = Director::getInstance()->getTextureCache()->getTextureForKey(smallPath)) 
    {
        auto topLeft = Sprite::createWithTexture(smallTex);
        topLeft->setAnchorPoint(Vec2(0, 1));                     // 锚点设为左上角
        topLeft->setPosition(20, cardSize.height - 20);          // 距离左边缘20，上边缘20
        topLeft->setScale(0.5f);
        cardSprite->addChild(topLeft);
    }

    // ---------- 5. 添加右上角花色图标 ----------
    std::string suitPath = Card::getSuitIconPath(card->getSuit());
    if (auto suitTex = Director::getInstance()->getTextureCache()->getTextureForKey(suitPath)) 
    {
        auto topRight = Sprite::createWithTexture(suitTex);
        topRight->setAnchorPoint(Vec2(1, 1));                    // 锚点设为右上角
        topRight->setPosition(cardSize.width - 20, cardSize.height - 20); // 距离右边缘20，上边缘20
        topRight->setScale(0.5f);
        cardSprite->addChild(topRight);
    }

    // 6. 返回组装好的卡牌精灵
    return cardSprite;
}