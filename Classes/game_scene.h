#ifndef _GAME_SCENE_H_
#define _GAME_SCENE_H_

#include <fstream>
#include <stack>
#include <unordered_map>

#include "cocos2d.h"
#include "Card.h"
#include "proj.win32/game_mode.h"   // 游戏逻辑模块（数据层，处理手牌堆栈、桌面牌、回退）
#include "card_builder.h"            // 卡牌精灵构建器（视图层，根据 Card 数据生成精灵）
#include "ui/CocosGUI.h"             // Cocos2d-x UI 组件（按钮等）

// 游戏主场景：负责 UI 显示、触摸交互、动画，并调用 GameMode 处理数据逻辑
class GameScene : public cocos2d::Scene
{
public:
    // 工厂方法：创建场景实例（自动调用 init）
    static cocos2d::Scene* createScene();

    // 初始化场景：设置 UI、加载关卡数据、注册触摸监听
    virtual bool init();

    // 使用 CREATE_FUNC 宏自动实现 create 方法
    CREATE_FUNC(GameScene);

    // 回退按钮回调（撤销上一次移动）
    void onUndoButton();

private:
    // ========== UI / 数据初始化 ==========
    void setupUI();                           // 创建背景、手牌位置、回退按钮等
    void loadLevelData(const std::string& filename); // 从 JSON 读取关卡（手牌堆和桌面牌）

    // ========== 视图刷新 ==========
    void refreshAllSprites();                 // 完全重建所有卡牌精灵（根据当前数据）
    void refreshStackDisplay();               // 仅调整堆叠区卡牌的位置和层级（错开偏移）

    // ========== 交互回调 ==========
    void onHandStackClicked();                // 点击手牌堆叠区（非顶部牌区域）时触发翻牌移动
    void onTableCardClicked(Card* card, cocos2d::Sprite* sprite); // 点击桌面牌时尝试匹配移动

    // ========== 辅助判断 ==========
    bool isTableCardClickable(Card* card) const;  // 判断某张桌面牌是否为当前所在列的最上面一张（可点击）

    // ========== 卡牌精灵管理 ==========
    std::unordered_map<Card*, cocos2d::Sprite*> _cardSprites;          // 卡牌数据指针 → 精灵（快速查找）
    std::unordered_map<Card*, cocos2d::Vec2> _tableCardPositions;     // 桌面牌的位置映射（从 JSON 读取后固定）

    GameMode _gameMode;                        // 游戏逻辑模块（处理手牌堆、桌面牌、历史记录）

    // ========== UI 坐标 ==========
    cocos2d::Vec2 _handTopPos;                 // 手牌顶部牌的显示位置（单独展示）
    cocos2d::Vec2 _handStackPos;               // 手牌堆叠区的位置（非顶部牌叠放的中心参考点）

    cocos2d::ui::Button* _undoButton;          // 未使用的按钮指针（实际用 Label，为兼容保留）
    cocos2d::Label* _undoLabel;                // 文字回退按钮（带触摸监听）

    // 持有所有卡牌对象，防止被自动释放池回收（使用 Cocos2d-x 的 Vector 自动管理引用计数）
    cocos2d::Vector<Card*> _allCards;

    // ========== UI 历史与动画控制 ==========
    // 用于回退动画的 UI 记录（只存储卡牌数据和位置，不存储精灵指针，避免悬空）
    struct UIMoveRecord {
        MoveType type;               // 操作类型（手牌内移动 / 桌面牌移动到顶部）
        Card* movedCard;             // 被移动的卡牌
        cocos2d::Vec2 fromPos;       // 移动前的起始位置（可用于回退动画的目标位置）
        Card* oldTopCard;            // 被替换的旧顶部牌（数据回退时需要恢复）
    };
    std::stack<UIMoveRecord> _uiHistory;     // UI 操作历史栈（用于回退时反向动画）

    bool _isAnimating = false;               // 动画进行中标志，防止动画重入导致状态混乱
};

#endif // !_GAME_SCENE_H_