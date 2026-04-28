#include "load_scene.h"
#include "game_scene.h"
#include "HelloWorldScene.h"

USING_NS_CC;

// ==================== 构建资源列表 ====================
// 将所有需要预加载的图片资源路径添加到 _resList 中
void LoadScene::buildResourceList() {
    _resList.clear();  // 清空旧列表（防止重复加载）

    // 1. 卡牌背景图
    _resList.emplace_back("res/card_general.png");

    // 2. 四种花色的图标（梅花、方块、红桃、黑桃）
    for (int s = 0; s < CST_NUM_CARD_SUIT_TYPES; ++s) {
        CardSuitType suit = static_cast<CardSuitType>(s);
        std::string suitName = Card::getSuitName(suit);
        if (!suitName.empty()) {
            _resList.emplace_back("res/suits/" + suitName + ".png");
        }
    }

    // 3. 数字图片：两种尺寸（big/small），两种颜色（black/red），所有点数（A,2,...,K）
    const char* sizes[] = { "big", "small" };
    const char* colors[] = { "black", "red" };

    for (const char* size : sizes) {
        for (const char* color : colors) {
            for (int f = 0; f < CFT_NUM_CARD_FACE_TYPES; ++f) {
                CardFaceType face = static_cast<CardFaceType>(f);
                std::string rank = Card::getFaceName(face);
                if (!rank.empty()) {
                    std::string path = "res/number/" + std::string(size) + "_" + color + "_" + rank + ".png";
                    _resList.emplace_back(path);
                }
            }
        }
    }
}

// ==================== 场景创建与初始化 ====================
// 工厂方法：创建 LoadScene 实例（自动调用 init）
Scene* LoadScene::createScene()
{
    return LoadScene::create();
}

// 初始化场景：创建设备、提示标签，并开始异步加载
bool LoadScene::init()
{
    if (!Scene::init())
    {
        return false;
    }

    // 获取屏幕可见尺寸（用于居中显示标签）
    auto visibleSize = Director::getInstance()->getVisibleSize();

    // 创建加载提示文字标签（初始文字为 "Loading resources...."）
    _statusLabel = Label::createWithTTF("Loading resources....", "fonts/Marker Felt.ttf", 50);
    if (_statusLabel)
    {
        _statusLabel->setPosition(Vec2(visibleSize.width / 2, visibleSize.height / 2));
        _statusLabel->setColor(Color3B::WHITE);
        this->addChild(_statusLabel);
    }

    // 构建资源列表，并初始化计数器
    buildResourceList();
    _totalResCount = static_cast<int>(_resList.size());
    _loadedResCount = 0;
    _failedResCount = 0;

    // 启动异步加载
    startAsyncLoading();
    return true;
}

// ==================== 异步加载流程 ====================
// 开始异步加载所有图片资源
void LoadScene::startAsyncLoading() {
    auto texCache = Director::getInstance()->getTextureCache();
    for (const auto& path : _resList) {
        // 使用 addImageAsync 异步加载，加载完成后回调 onImageLoaded
        texCache->addImageAsync(path, CC_CALLBACK_1(LoadScene::onImageLoaded, this));
    }
}

// 单张图片加载完成时的回调
void LoadScene::onImageLoaded(Texture2D* texture)
{
    // 如果纹理为空，说明加载失败，增加失败计数
    if (texture == nullptr) {
        _failedResCount++;
        CCLOG("LoadScene: Failed to load a texture (failure count: %d)", _failedResCount);
    }

    // 已加载数量增加
    _loadedResCount++;

    // 更新提示标签的文本，显示当前进度
    if (_statusLabel) {
        char buf[64];
        sprintf(buf, "Loading resource... %d/%d", _loadedResCount, _totalResCount);
        _statusLabel->setString(buf);
    }

    // 如果所有资源都已加载完毕，调用 onLoadComplete
    if (_loadedResCount >= _totalResCount) {
        onLoadComplete();
    }
}

// ==================== 加载完成后的处理 ====================
// 所有资源加载完成后调用（无论成功或失败）
void LoadScene::onLoadComplete()
{
    // 根据是否有失败资源显示不同的提示信息
    if (_failedResCount > 0)
    {
        if (_statusLabel) {
            char buf[128];
            sprintf(buf, "error：%d resource loading failure", _failedResCount);
            _statusLabel->setString(buf);
        }
        CCLOG("LoadScene: %d resources failed to load", _failedResCount);
    }
    else
    {
        if (_statusLabel) {
            _statusLabel->setString("loading successfully");
        }
    }

    // 添加一个全屏触摸监听器，等待用户点击屏幕后进入游戏场景
    auto touchListener = EventListenerTouchOneByOne::create();
    touchListener->onTouchBegan = CC_CALLBACK_2(LoadScene::onTouchBegan, this);
    touchListener->setSwallowTouches(true);   // 吞噬触摸事件，避免背景穿透
    _eventDispatcher->addEventListenerWithSceneGraphPriority(touchListener, this);
}

// ==================== 触摸回调（进入游戏） ====================
// 用户点击屏幕时调用：切换到游戏场景
bool LoadScene::onTouchBegan(Touch* touch, Event* event)
{
    auto gameScene = GameScene::createScene();
    if (gameScene) {
        Director::getInstance()->replaceScene(gameScene);
    }
    return true;
}