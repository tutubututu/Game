#ifndef _CARD_MOVE_H_
#define _CAARD_MOVE_H_

#include "cocos2d.h"
#include "card.h"
#include <vector>
#include <stack>
#include <functional>

struct CardSlot 
{
    cocos2d::Sprite* sprite;
    Card* card;
    bool isActive; 
};

struct GameState 
{
    std::vector<CardSlot> mainSlots;   
    std::vector<Card*> handCards;    
};

class CardMove
{
public:
    static void init(std::vector<CardSlot>& slots, std::vector<Card*>& handCards, cocos2d::Node* parent);
    static bool tryMoveHandToMain(int handIdx, int slotIdx = -1);
    static void undo();
    static void setStateChangeCallback(std::function<void()> callback);
    static void clearHistory();

private:
    static void saveState();
    static void restoreState(const GameState& state);
    static void refreshSpritesFromState();  

    static std::vector<CardSlot> _mainSlots;
    static std::vector<Card*> _handCards;
    static cocos2d::Node* _parentNode;
    static std::stack<GameState> _history;
    static std::function<void()> _onStateChange;
    static int _currentActiveSlot;  

};


#endif // !_CARD_MOVE_H_
