#ifndef GAME_H
#define GAME_H

#include "player.h"
#include "gun.h"
#include "prop.h"
#include <QObject>
#include <QString>
#include <QRandomGenerator>
#include <QVector>
#include <QTimer>

/**
 * @brief 游戏状态枚举
 */
enum class GameState {
    START,           // 游戏开始界面
    LOADING,         // 装弹中
    PLAYER_TURN,     // 玩家回合
    NPC_TURN,        // NPC回合
    ROUND_WIN,       // 本轮胜利
    ROUND_LOSE,      // 本轮失败
    FINAL_WIN,       // 最终胜利
    FINAL_LOSE,      // 最终失败
    RESTART          // 重新开始
};

/**
 * @brief 游戏核心类
 * 管理游戏的全部逻辑，包括轮次、回合、子弹、道具等
 */
class Game : public QObject {
    Q_OBJECT

public:
    explicit Game(QObject *parent = nullptr);
    ~Game();

    // 游戏初始化
    void initGame();

    // 游戏流程控制
    void startGame();
    void nextRound();
    void restartGame();

    // 回合相关
    bool isPlayerTurn() const { return m_currentTurn == 0; }
    void setPlayerTurn(bool isPlayer);

    // 子弹操作
    BulletType getCurrentBullet() const;
    QString shootToSelf();
    QString shootToNPC();
    QString handleBlankShot();

    // 子弹装填
    void loadBulletsForCurrentRound();

    // 道具操作
    void playerUseProp(int propIndex);
    void npcUseProp();
    void npcDecideAction();

    // 游戏状态查询
    GameState getGameState() const { return m_gameState; }
    int getCurrentRound() const { return m_currentRound; }
    Player* getPlayer() { return &m_player; }
    Player* getNPC() { return &m_npc; }
    Gun* getGun() { return &m_gun; }
    int getPlayerMaxHealth() const;
    int getNPCMaxHealth() const;

    // 手锯效果
    bool hasSawUsed() const { return m_sawUsed; }
    void setSawUsed(bool used) { m_sawUsed = used; }

    // 啤酒效果
    bool hasBeerUsed() const { return m_beerUsed; }
    void setBeerUsed(bool used) { m_beerUsed = used; }

    // 手铐效果
    bool hasHandcuffsEffect() const { return m_handcuffsEffect; }
    void setHandcuffsEffect(bool effect) { m_handcuffsEffect = effect; }
    bool isHandcuffsUsable() const;

    // 子弹可见性
    bool isCurrentBulletVisible() const;
    void setCurrentBulletVisible(bool visible);

    // 消息获取
    QString getLastMessage() const { return m_lastMessage; }
    void setLastMessage(const QString& msg) { m_lastMessage = msg; }

signals:
    void gameStateChanged(GameState state);
    void healthChanged(int playerHealth, int npcHealth);
    void bulletInfoChanged(const QString& info);
    void propsChanged();
    void messageChanged(const QString& message);
    void turnChanged(bool isPlayerTurn);

private:
    void generateProps();
    void checkRoundEnd();
    void advanceTurn();
    int getRoundMaxHealth(int round) const;
    int getBulletLoadCount(int round) const;

    GameState m_gameState;
    int m_currentRound;
    int m_currentTurn;  // 0: 玩家, 1: NPC
    Player m_player;
    Player m_npc;
    Gun m_gun;
    QRandomGenerator* m_rng;

    bool m_sawUsed;
    bool m_beerUsed;
    bool m_handcuffsEffect;
    bool m_currentBulletVisible;

    QString m_lastMessage;
};

#endif // GAME_H
