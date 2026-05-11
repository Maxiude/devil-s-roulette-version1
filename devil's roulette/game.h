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
    bool hasPlayerSawUsed() const { return m_playerSawUsed; }
    void setPlayerSawUsed(bool used) { m_playerSawUsed = used; }
    bool hasNPCSawUsed() const { return m_npcSawUsed; }
    void setNPCSawUsed(bool used) { m_npcSawUsed = used; }

    // 啤酒效果
    bool hasBeerUsed() const { return m_beerUsed; }
    void setBeerUsed(bool used) { m_beerUsed = used; }

    // 手铐效果
    bool hasHandcuffsEffect() const { return m_handcuffsEffect; }
    void setHandcuffsEffect(bool effect) { m_handcuffsEffect = effect; }
    bool isHandcuffsUsable() const;

    // 子弹可见性
    bool isCurrentBulletVisible() const { return m_currentBulletVisible; }
    void setCurrentBulletVisible(bool visible) { m_currentBulletVisible = visible; }
    
    // 道具音乐播放状态
    void setPropMusicPlaying(bool playing) { m_propMusicPlaying = playing; }

    // 消息获取
    QString getLastMessage() const { return m_lastMessage; }
    void setLastMessage(const QString& msg) { m_lastMessage = msg; }
    
    // 对话框关闭后发出状态信号
    void emitStateAfterDialogs();
    // 设置是否正在显示对话框
    void setShowingDialogs(bool showing) { m_isShowingDialogs = showing; }
    
private:
    // 安全地发出游戏状态和回合变化信号（只在没有显示对话框时发出）
    void safeEmitGameStateChanged(GameState state);
    void safeEmitTurnChanged(bool isPlayerTurn);

signals:
    void gameStateChanged(GameState state);
    void healthChanged(int playerHealth, int npcHealth);
    void bulletInfoChanged(const QString& info);
    void propsChanged();
    void messageChanged(const QString& message);
    void turnChanged(bool isPlayerTurn);
    void roundStart(int round);
    void bulletLoadInfo(int liveCount, int blankCount);
    void propsAcquired(const QVector<Prop>& props);
    void npcShooting(bool shootSelf, bool isLiveBullet);
    void playerShooting(bool shootSelf, bool isLiveBullet);
    void propUsed(const QString& propName, bool isPlayer);

public:
    // 道具生成控制
    bool needGenerateProps() const { return m_needGenerateProps; }
    void triggerPropGeneration();

private:
    void generateProps();
    void checkRoundEnd();
    void advanceTurn();
    int getRoundMaxHealth(int round) const;
    int getBulletLoadCount(int round) const;
    
    bool npcCanInferBulletType() const;
    BulletType npcInferCurrentBullet() const;
    void npcUseSpecificProp(PropType type);

    GameState m_gameState;
    int m_currentRound;
    int m_currentTurn;  // 0: 玩家, 1: NPC
    Player m_player;
    Player m_npc;
    Gun m_gun;
    QRandomGenerator* m_rng;

    bool m_playerSawUsed;  // 玩家手锯效果
    bool m_npcSawUsed;     // NPC手锯效果
    bool m_beerUsed;
    bool m_handcuffsEffect;
    bool m_currentBulletVisible;
    bool m_needGenerateProps;  // 标记是否需要生成道具
    bool m_processingRoundEnd; // 防止重复调用轮次结束处理
    bool m_isNewRound;         // 标记是否为新轮次开始
    bool m_isShowingDialogs;   // 标记当前是否有对话框在显示
    bool m_propMusicPlaying;   // 标记道具音乐是否正在播放
    bool m_isNPCTakingTurn;    // 标记NPC是否正在执行回合（防重入）
    
    QString m_lastMessage;
};

#endif // GAME_H
