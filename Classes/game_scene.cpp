#include "game_scene.h"
#include "json/document.h"
#include "json/filereadstream.h"
#include "ui/CocosGUI.h"
#include "util.h"

#include <fstream>

USING_NS_CC;
using namespace ui;

// ==================== 场景创建 ====================
Scene* GameScene::createScene()
{
    return GameScene::create();
}

// ==================== 初始化（UI、数据、触摸监听） ====================
bool GameScene::init()
{
    if (!Scene::init())
    {
        return false;
    }

    printf("GameScene::init() - START\n");
    fflush(stdout);

    setupUI();                     // 设置背景、手牌位置、回退按钮
    loadLevelData("Json/text_1.json"); // 加载关卡配置（手牌堆与桌面牌）

    // ----- 全局触摸监听器（统一处理堆叠区点击和桌面牌点击）-----
    auto globalListener = EventListenerTouchOneByOne::create();
    globalListener->setSwallowTouches(false);   // 不吞噬触摸，让其他监听器也能响应
    globalListener->onTouchBegan = [this](Touch* touch, Event* event) -> bool 
        {
        Vec2 touchPos = touch->getLocation();
        printf("=== GLOBAL TOUCH at (%.1f, %.1f) ===\n", touchPos.x, touchPos.y);
        fflush(stdout);

        // ----- 1. 堆叠区（非顶部手牌区域）点击检测 -----
        const auto& handStack = _gameMode.getHandStack();
        if (isHitStackArea(_gameMode.getHandStack(), _cardSprites, touchPos)) 
        {
            printf(">> STACK AREA HIT\n");
            onHandStackClicked();   // 触发手牌内翻牌移动
            return true;
        }

        // ----- 2. 桌面牌点击检测（带可点击判断策略）-----
        const auto& tableCards = _gameMode.getTableCards();
        Card* hitCard = nullptr;
        Sprite* hitSprite = nullptr;
        bool hit = hitTestTableCards(tableCards, _cardSprites, touchPos,
            [this](Card* card) { return isTableCardClickable(card); }, // 策略：只有所在列最上面的牌可点
            hitCard, hitSprite);
        if (hit && hitCard && hitSprite) 
        {
            printf("  >>> HIT ON TABLE CARD! Calling onTableCardClicked\n");
            onTableCardClicked(hitCard, hitSprite);
            return true;
        }

        printf("No hit\n");
        fflush(stdout);
        return false;
        };
    Director::getInstance()->getEventDispatcher()->addEventListenerWithSceneGraphPriority(globalListener, this);

    printf("GameScene::init() - END\n");
    fflush(stdout);
    return true;
}

// ==================== UI 初始化：背景、手牌位置、回退按钮 ====================
void GameScene::setupUI()
{
    // 堆牌区（紫色）: 位置 (0,0) ~ (1080,580)
    auto stackBg = LayerColor::create(Color4B(128, 0, 128, 255), 1080, 580);
    stackBg->setAnchorPoint(Vec2(0, 0));
    stackBg->setPosition(0, 0);
    this->addChild(stackBg, -10); // 极低层级，保证在最底层

    // 主牌区（褐色）: 位置 (0,580) ~ (1080,2080)
    auto playfieldBg = LayerColor::create(Color4B(139, 69, 19, 255), 1080, 1500);
    playfieldBg->setAnchorPoint(Vec2(0, 0));
    playfieldBg->setPosition(0, 580);
    this->addChild(playfieldBg, -10);

    // 手牌顶部牌的显示位置（独立展示）
    _handTopPos = Vec2(800, 350);
    // 堆叠区（其余手牌）的中心参考点
    _handStackPos = Vec2(300, 350);

    // 回退按钮（文字标签）
    _undoLabel = Label::createWithTTF("back", "fonts/Marker Felt.ttf", 48);
    if (_undoLabel) {
        _undoLabel->setPosition(Vec2(1000, 300));
        _undoLabel->setColor(Color3B::WHITE);
        this->addChild(_undoLabel);

        // 为回退按钮添加触摸监听
        auto listener = EventListenerTouchOneByOne::create();
        listener->setSwallowTouches(false);
        listener->onTouchBegan = [this](Touch* t, Event* e) -> bool 
            {
            Rect rect = _undoLabel->getBoundingBox();
            if (rect.containsPoint(t->getLocation()))
            {
                onUndoButton();   // 触发回退
                return true;
            }
            return false;
            };
        Director::getInstance()->getEventDispatcher()->addEventListenerWithSceneGraphPriority(listener, _undoLabel);
    }
}

// ==================== 加载关卡数据（从 JSON） ====================
void GameScene::loadLevelData(const std::string& filename)
{
    // 1. 打开并解析 JSON 文件
    FILE* fp = fopen(filename.c_str(), "rb");
    if (!fp) 
    {
        CCLOG("Cannot open level file: %s", filename.c_str());
        return;
    }
    char readBuffer[65536];
    rapidjson::FileReadStream is(fp, readBuffer, sizeof(readBuffer));
    rapidjson::Document doc;
    doc.ParseStream(is);
    fclose(fp);

    if (doc.HasParseError())
    {
        CCLOG("JSON parse error");
        return;
    }

    // 2. 解析手牌堆栈 Stack（数组顺序：底部 → 顶部）
    std::vector<Card*> handStack;
    if (doc.HasMember("Stack") && doc["Stack"].IsArray())
    {
        const auto& stackArr = doc["Stack"].GetArray();
        for (auto& item : stackArr) 
        {
            int face = item["CardFace"].GetInt();
            int suit = item["CardSuit"].GetInt();
            Card* card = Card::create((CardFaceType)face, (CardSuitType)suit);
            if (card) 
            {
                _allCards.pushBack(card);   // 持有，防止被自动释放
                handStack.push_back(card);
            }
        }
    }

    // 3. 解析桌面牌 Playfield，保存位置映射
    std::vector<Card*> tableCards;
    if (doc.HasMember("Playfield") && doc["Playfield"].IsArray()) 
    {
        const auto& pfArr = doc["Playfield"].GetArray();
        for (auto& item : pfArr) 
        {
            int face = item["CardFace"].GetInt();
            int suit = item["CardSuit"].GetInt();
            Card* card = Card::create((CardFaceType)face, (CardSuitType)suit);
            if (!card) continue;

            _allCards.pushBack(card);             // 持有
            float x = item["Position"]["x"].GetFloat();
            float y = item["Position"]["y"].GetFloat();
            _tableCardPositions[card] = Vec2(x, y); // 存储固定位置
            tableCards.push_back(card);
        }
    }

    // 4. 初始化游戏逻辑模块（GameMode）
    _gameMode.init(handStack, tableCards);

    // 5. 首次创建所有卡牌精灵
    refreshAllSprites();
}

// ==================== 完全重建所有卡牌精灵（全量刷新） ====================
void GameScene::refreshAllSprites()
{
    rebuildAllSprites(this,
        _gameMode.getHandStack(),
        _gameMode.getTableCards(),
        _tableCardPositions,
        _handTopPos,
        _handStackPos,
        _cardSprites);

    refreshStackDisplay();   // 应用堆叠区的偏移效果
}

// ==================== 手牌堆叠区点击处理（翻牌替换顶部牌） ====================
void GameScene::onHandStackClicked()
{
    if (_isAnimating) return;   // 动画中禁止新操作

    const auto& handStack = _gameMode.getHandStack();
    if (handStack.size() < 2) return;

    Card* movedCard = handStack[handStack.size() - 2];  // 要移动的牌（倒数第二张）
    Card* oldTop = handStack.back();                   // 当前顶部牌

    auto movedSprite = _cardSprites[movedCard];
    auto oldTopSprite = _cardSprites[oldTop];
    if (!movedSprite || !oldTopSprite) return;

    Vec2 fromPos = movedSprite->getPosition();          // 记录起始位置（用于回退）

    // 1. 数据层移动
    if (!_gameMode.moveHandCardToTop(movedCard)) return;

    // 2. 记录 UI 历史（用于回退动画）
    _uiHistory.push({ MoveType::HAND_TO_TOP, movedCard, fromPos, oldTop });

    // 3. 播放移动动画
    moveCardToPosition(movedSprite, _handTopPos, 0.2f, [this, movedCard, oldTop, movedSprite, oldTopSprite]() {
        oldTopSprite->removeFromParentAndCleanup(true); // 移除旧顶部牌
        _cardSprites.erase(oldTop);
        movedSprite->setPosition(_handTopPos);          // 新牌定位到顶部
        _cardSprites[movedCard] = movedSprite;
        refreshStackDisplay();                           // 更新堆叠区显示
        });
}

// ==================== 刷新堆叠区显示（错位偏移 + 层级） ====================
void GameScene::refreshStackDisplay()
{
    const auto& handStack = _gameMode.getHandStack();

    const float offsetX = 80.0f;   // 水平偏移量
    const float offsetY = 0.0f;    // 垂直偏移量（0 表示仅水平错开）
    applyStackOffset(handStack, _cardSprites, _handStackPos, offsetX, offsetY);
}

// ==================== 桌面牌点击处理（匹配顶部牌并移动） ====================
void GameScene::onTableCardClicked(Card* card, Sprite* sprite)
{
    if (_isAnimating) return;   // 动画中禁止新操作

    const auto& handStack = _gameMode.getHandStack();
    if (handStack.empty()) return;
    Card* oldTop = handStack.back();
    auto oldTopSprite = _cardSprites[oldTop];
    if (!oldTopSprite) return;

    Vec2 fromPos = sprite->getPosition();   // 记录原始位置

    // 1. 数据层移动（会检查点数差是否为1）
    if (!_gameMode.moveTableCardToTop(card)) return;

    // 2. 记录 UI 历史
    _uiHistory.push({ MoveType::TABLE_TO_TOP, card, fromPos, oldTop });

    // 3. 播放移动动画
    moveCardToPosition(sprite, _handTopPos, 0.2f, [this, card, sprite, oldTopSprite, oldTop]() 
        {
        if (oldTopSprite) 
            {
                oldTopSprite->removeFromParentAndCleanup(true);
                _cardSprites.erase(oldTop);
             }
        sprite->setPosition(_handTopPos);
        _cardSprites[card] = sprite;
        refreshStackDisplay();
        });
}

// ==================== 回退按钮回调（撤销上一次操作） ====================
void GameScene::onUndoButton()
{
    if (_isAnimating) return;
    if (_uiHistory.empty() || !_gameMode.canUndo()) return;

    _isAnimating = true;

    UIMoveRecord uiRec = _uiHistory.top();
    _uiHistory.pop();

    // 1. 数据层回退（GameMode 负责修改 _handStack 和 _tableCards）
    _gameMode.undo();

    // 2. 根据被移动的卡牌数据找到其当前精灵
    auto movedIt = _cardSprites.find(uiRec.movedCard);
    if (movedIt == _cardSprites.end() || movedIt->second == nullptr) 
    {
        refreshAllSprites();    // 出错时全量刷新兜底
        _isAnimating = false;
        return;
    }
    Sprite* movedSprite = movedIt->second;
    Vec2 targetPos = uiRec.fromPos;   // 回退的目标位置（移动前的位置）

    // 3. 重新创建被替换掉的旧顶部牌（数据回退后已存在，但精灵可能已被删）
    Card* oldTopCard = uiRec.oldTopCard;
    Sprite* newOldTopSprite = CardBuilder::buildCardSprite(oldTopCard);
    if (!newOldTopSprite)
    {
        refreshAllSprites();
        _isAnimating = false;
        return;
    }
    newOldTopSprite->setPosition(_handTopPos);
    this->addChild(newOldTopSprite);
    newOldTopSprite->setOpacity(0);   // 先透明，等动画结束再显示
    _cardSprites[oldTopCard] = newOldTopSprite;

    // 4. 播放回退动画：将当前顶部的牌移回原位
    moveCardToPosition(movedSprite, targetPos, 0.2f,
        [this, movedSprite, movedCard = uiRec.movedCard,
        newOldTopSprite, oldTopCard, fromPos = uiRec.fromPos]()
        {
            // 动画完成后的清理
            movedSprite->setPosition(fromPos);
            _cardSprites[movedCard] = movedSprite;

            // 恢复旧顶部牌（显示并提升层级）
            newOldTopSprite->setOpacity(255);
            newOldTopSprite->setLocalZOrder(100);   // 确保在最上层

            refreshStackDisplay();   // 更新堆叠区顺序
            _isAnimating = false;
        });
}

// ==================== 判断某张桌面牌是否可点击（所在列 Y 值最小的牌） ====================
bool GameScene::isTableCardClickable(Card* card) const
{
    const auto& tableCards = _gameMode.getTableCards();
    if (tableCards.empty()) return false;

    auto it = _tableCardPositions.find(card);
    if (it == _tableCardPositions.end()) return false;

    float cardX = it->second.x;
    // 根据 X 坐标分组（左列 X < 600，右列 X >= 600）
    const float GROUP_THRESHOLD = 600.0f;
    bool isLeftColumn = (cardX < GROUP_THRESHOLD);

    // 找出同列中 Y 最小的卡牌（即视觉上最靠前的牌）
    float minY = FLT_MAX;
    Card* topCard = nullptr;
    for (Card* c : tableCards) {
        auto posIt = _tableCardPositions.find(c);
        if (posIt == _tableCardPositions.end()) continue;
        bool cIsLeft = (posIt->second.x < GROUP_THRESHOLD);
        if (cIsLeft == isLeftColumn) 
        {
            if (posIt->second.y < minY)
            {
                minY = posIt->second.y;
                topCard = c;
            }
        }
    }
    return (card == topCard);
}