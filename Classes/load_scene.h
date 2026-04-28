#ifndef _LOAD_SCENE_H_
#define _LOAD_SCENE_H_

#include "cocos2d.h"
#include "card.h"

// 资源加载场景：在进入游戏之前异步加载所有卡牌所需的图片资源
class LoadScene : public cocos2d::Scene
{
public:
    // 创建场景实例（自动调用 init）
    static cocos2d::Scene* createScene();

    // 初始化场景：创建加载提示标签，构建资源列表，启动异步加载
    virtual bool init();

    // 使用 CREATE_FUNC 宏自动实现 create 方法（需与 init 配合）
    CREATE_FUNC(LoadScene)

private:
    // 构造函数和析构函数设为默认（内部使用，不对外公开）
    LoadScene() = default;
    ~LoadScene() = default;

    // ========== 资源管理 ==========
    void buildResourceList();          // 构建需要预加载的图片资源路径列表（背景、花色、数字等）
    void startAsyncLoading();          // 开始异步加载所有资源
    void onImageLoaded(cocos2d::Texture2D* texture); // 单张图片加载完成时的回调
    void onLoadComplete();             // 所有资源加载完成后的处理（显示成功/失败，并等待用户点击）
    bool onTouchBegan(cocos2d::Touch* touch, cocos2d::Event* event); // 触摸开始回调（用户点击后跳转到游戏场景）

private:
    // UI 组件：显示加载进度的文字标签
    cocos2d::Label* _statusLabel = nullptr;

    // 资源列表：存储所有需要预加载的图片文件路径
    std::vector<std::string> _resList;

    // 统计计数器：总资源数、已加载数、失败数
    int _totalResCount = 0;
    int _loadedResCount = 0;
    int _failedResCount = 0;
};

#endif // !_LOAD_SCENE_H_