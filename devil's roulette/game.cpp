#include "game.h"
#include "player.h"
#include "gun.h"
#include "prop.h"
#include <QRandomGenerator>
#include <QTimer>
#include <QDebug>

Game::Game(QObject *parent) : QObject(parent)
{
    m_rng = QRandomGenerator::global();
    m_currentRound = 1;
    m_currentTurn = 0;
    m_gameState = GameState::START;
    m_currentBulletVisible = false;
    m_playerSawUsed = false;
    m_npcSawUsed = false;
    m_beerUsed = false;
    m_handcuffsEffect = false;
    m_needGenerateProps = false;
    m_processingRoundEnd = false;
    m_isNewRound = false;
    m_isShowingDialogs = false;
    m_propMusicPlaying = false;
    m_isNPCTakingTurn = false;
}

Game::~Game()
{
    // m_rng 是全局实例，不需要手动删除
}

void Game::initGame()
{
    m_currentRound = 1;
    m_currentTurn = 0;
    m_gameState = GameState::START;
    m_currentBulletVisible = false;
    m_playerSawUsed = false;
    m_npcSawUsed = false;
    m_beerUsed = false;
    m_handcuffsEffect = false;
    m_needGenerateProps = false;
    m_propMusicPlaying = false;
    m_isNPCTakingTurn = false;
}

void Game::triggerPropGeneration()
{
    if (m_needGenerateProps && m_currentRound >= 2) {
        generateProps();
        m_needGenerateProps = false;
    }
}

void Game::emitStateAfterDialogs()
{
    qDebug() << "Emitting state signals after dialogs";
    emit gameStateChanged(m_gameState);
    emit turnChanged(isPlayerTurn());
}

void Game::safeEmitGameStateChanged(GameState state)
{
    if (!m_isShowingDialogs) {
        emit gameStateChanged(state);
    }
}

void Game::safeEmitTurnChanged(bool isPlayerTurn)
{
    if (!m_isShowingDialogs) {
        emit turnChanged(isPlayerTurn);
    }
}

void Game::startGame()
{
    m_currentRound = 1;
    m_currentTurn = 0;
    m_gameState = GameState::PLAYER_TURN;
    m_currentBulletVisible = false;
    m_playerSawUsed = false;
    m_npcSawUsed = false;
    m_beerUsed = false;
    m_handcuffsEffect = false;
    m_needGenerateProps = false;
    m_processingRoundEnd = false;
    m_isNewRound = true;
    
    m_player.setMaxHealth(getRoundMaxHealth(1));
    m_player.heal(getRoundMaxHealth(1));
    m_npc.setMaxHealth(getRoundMaxHealth(1));
    m_npc.heal(getRoundMaxHealth(1));
    m_player.clearProps();
    m_npc.clearProps();
    m_player.setHandcuffsUsedThisRound(false);
    m_npc.setHandcuffsUsedThisRound(false);
    
    emit healthChanged(m_player.getHealth(), m_npc.getHealth());
    
    // 发出轮次开始信号，显示轮次画面（1.5秒），然后由 UI 触发装弹流程
    emit roundStart(m_currentRound);
}

void Game::restartGame()
{
    initGame();
    startGame();
}

void Game::setPlayerTurn(bool isPlayer)
{
    m_currentTurn = isPlayer ? 0 : 1;
    emit turnChanged(isPlayer);
}

void Game::loadBulletsForCurrentRound()
{
    qDebug() << "loadBulletsForCurrentRound called, m_currentRound=" << m_currentRound;
    
    // 重置轮次结束处理标志
    m_processingRoundEnd = false;
    
    int total;
    int blankCount;
    int liveCount;
    
    // 根据轮次确定装弹数量范围
    switch(m_currentRound) {
        case 1:
            // 第一轮：2-4发
            total = m_rng->bounded(3) + 2;  // 2, 3, 或 4
            break;
        case 2:
            // 第二轮：4-8发
            total = m_rng->bounded(5) + 4;  // 4, 5, 6, 7, 或 8
            break;
        case 3:
            // 第三轮：固定8发
            total = 8;
            break;
        default:
            total = 5;
    }
    
    // 确定空包弹数量：
    // 规则：空包弹 ≤ 实弹，至少1发空包弹，总数>3时空包弹≥2
    int maxBlank = total / 2;  // 空包弹不能超过实弹数量
    int minBlank = (total > 3) ? 2 : 1;  // 总数>3时至少2发空包弹
    
    blankCount = m_rng->bounded(maxBlank - minBlank + 1) + minBlank;
    liveCount = total - blankCount;
    
    m_gun.loadBullets(total, blankCount, m_rng);
    emit bulletLoadInfo(liveCount, blankCount);
    emit bulletInfoChanged(m_gun.getBulletInfo());
    
    // 如果是轮次开始时的装弹（isNewRound为true），由玩家先开枪
    // 如果是中途换弹（isNewRound为false），保持之前的回合状态
    if (m_isNewRound) {
        m_currentTurn = 0;
        m_gameState = GameState::PLAYER_TURN;
        m_isNewRound = false;  // 重置标志
    }
    
    // 如果是第二轮及以后，标记需要生成道具（在装弹信息显示后生成）
    if (m_currentRound >= 2) {
        m_needGenerateProps = true;
    }
}

int Game::getRoundMaxHealth(int round) const
{
    switch(round) {
        case 1: return 2;
        case 2: return 4;
        case 3: return 6;
        default: return 2;
    }
}

int Game::getBulletLoadCount(int round) const
{
    switch(round) {
        case 1: return 5;
        case 2: return 5;
        case 3: return 5;
        default: return 5;
    }
}

void Game::generateProps()
{
    QVector<Prop> props;
    
    // 根据轮次确定道具数量
    int playerPropCount = 0;
    int npcPropCount = 0;
    
    switch(m_currentRound) {
        case 2:
            // 第二轮：玩家和NPC每人随机获得2个道具
            playerPropCount = 2;
            npcPropCount = 2;
            break;
        case 3:
            // 第三轮：玩家和NPC每人随机获得4个道具
            playerPropCount = 4;
            npcPropCount = 4;
            break;
        default:
            // 第一轮不生成道具
            return;
    }
    
    // 生成玩家的道具
    for (int i = 0; i < playerPropCount; i++) {
        PropType type = static_cast<PropType>(m_rng->bounded(1, 6));
        props.append(Prop(type));
    }
    
    // 生成NPC的道具
    for (int i = 0; i < npcPropCount; i++) {
        PropType type = static_cast<PropType>(m_rng->bounded(1, 6));
        props.append(Prop(type));
    }
    
    emit propsAcquired(props);
    
    // 分配道具：前半部分给玩家，后半部分给NPC
    for (int i = 0; i < playerPropCount; i++) {
        m_player.addProp(props[i]);
    }
    for (int i = playerPropCount; i < playerPropCount + npcPropCount; i++) {
        m_npc.addProp(props[i]);
    }
    
    emit propsChanged();
}

QString Game::shootToSelf()
{
    if (m_gameState != GameState::PLAYER_TURN) return "";
    
    BulletType bullet = m_gun.popCurrentBullet();
    bool isLiveBullet = (bullet == BulletType::LIVE);
    
    int damage = 1;
    if (isLiveBullet) {
        if (m_playerSawUsed) {
            damage = 2;
        }
        m_player.takeDamage(damage);
        emit healthChanged(m_player.getHealth(), m_npc.getHealth());
    }
    m_playerSawUsed = false;  // 手锯效果在本次射击后消失，不影响以后射击
    
    emit playerShooting(true, isLiveBullet);
    
    QTimer::singleShot(600, this, [this, isLiveBullet, damage]() {
        QString result;
        
        if (isLiveBullet) {
            result = QString("【实弹】你向自己开枪！造成了%1点伤害！你剩余血量：%2")
                        .arg(damage).arg(m_player.getHealth());
            
            if (m_player.isDead()) {
                m_gameState = GameState::FINAL_LOSE;
                safeEmitGameStateChanged(m_gameState);
                setLastMessage("你自杀了...游戏结束！");
                emit messageChanged(m_lastMessage);
                return;
            }
            
            // 实弹：对方继续开枪（切换到NPC回合）
            // 但如果有手铐效果，玩家继续开枪
            if (m_handcuffsEffect) {
                m_currentTurn = 0;
                m_gameState = GameState::PLAYER_TURN;
                m_handcuffsEffect = false;  // 消耗手铐效果
                result += " 但由于手铐效果，你继续开枪！";
            } else {
                m_currentTurn = 1;
                m_gameState = GameState::NPC_TURN;
                result += " 轮到恶魔开枪！";
            }
        } else {
            result = "【空包弹】你向自己开枪！什么都没发生，你继续开枪！";
            
            // 空包弹：被射击者继续开枪（玩家继续回合）
            m_currentTurn = 0;
            m_gameState = GameState::PLAYER_TURN;
        }
        
        setLastMessage(result);
        emit messageChanged(result);
        emit bulletInfoChanged(m_gun.getBulletInfo());
        
        if (m_gun.isEmpty()) {
            QString reloadMsg = "子弹已耗尽！";
            setLastMessage(reloadMsg);
            emit messageChanged(reloadMsg);
            loadBulletsForCurrentRound();
            // 换弹后返回，等待对话框关闭后再继续游戏逻辑
            return;
        }
        
        safeEmitGameStateChanged(m_gameState);
        safeEmitTurnChanged(isPlayerTurn());
        
        checkRoundEnd();
        
        if (m_gameState == GameState::NPC_TURN) {
            QTimer::singleShot(1000, this, &Game::npcDecideAction);
        }
    });
    
    return "";
}

QString Game::shootToNPC()
{
    if (m_gameState != GameState::PLAYER_TURN) return "";
    
    BulletType bullet = m_gun.popCurrentBullet();
    bool isLiveBullet = (bullet == BulletType::LIVE);
    
    int damage = 1;
    if (isLiveBullet) {
        if (m_playerSawUsed) {
            damage = 2;
        }
        m_npc.takeDamage(damage);
        emit healthChanged(m_player.getHealth(), m_npc.getHealth());
    }
    m_playerSawUsed = false;  // 手锯效果在本次射击后消失，不影响以后射击
    
    emit playerShooting(false, isLiveBullet);
    
    QTimer::singleShot(600, this, [this, isLiveBullet, damage]() {
        QString result;
        
        if (isLiveBullet) {
            result = QString("【实弹】你向恶魔开枪！造成了%1点伤害！恶魔剩余血量：%2")
                        .arg(damage).arg(m_npc.getHealth());
            
            if (m_npc.isDead()) {
                if (m_currentRound == 3) {
                    m_gameState = GameState::FINAL_WIN;
                } else {
                    m_gameState = GameState::ROUND_WIN;
                }
                safeEmitGameStateChanged(m_gameState);
                setLastMessage(m_currentRound == 3 
                    ? "恶魔被你射杀了！恭喜！你赢得了最终胜利！"
                    : QString("恶魔被你射杀了！第%1轮胜利！").arg(m_currentRound));
                emit messageChanged(m_lastMessage);
                if (m_gameState == GameState::ROUND_WIN) {
                    checkRoundEnd();
                }
                return;
            }
            
            // 实弹：对方继续开枪（切换到NPC回合）
            // 但如果有手铐效果，玩家继续开枪
            if (m_handcuffsEffect) {
                m_currentTurn = 0;
                m_gameState = GameState::PLAYER_TURN;
                m_handcuffsEffect = false;  // 消耗手铐效果
                result += " 但由于手铐效果，你继续开枪！";
            } else {
                m_currentTurn = 1;
                m_gameState = GameState::NPC_TURN;
                result += " 轮到恶魔开枪！";
            }
        } else {
            result = "【空包弹】你向恶魔开枪！什么都没发生！";
            
            // 空包弹：被射击者继续开枪（恶魔继续回合）
            // 但如果有手铐效果，玩家继续开枪
            if (m_handcuffsEffect) {
                m_currentTurn = 0;
                m_gameState = GameState::PLAYER_TURN;
                m_handcuffsEffect = false;  // 消耗手铐效果
                result += " 但由于手铐效果，你继续开枪！";
            } else {
                m_currentTurn = 1;
                m_gameState = GameState::NPC_TURN;
                result += " 恶魔继续开枪！";
            }
        }
        
        setLastMessage(result);
        emit messageChanged(result);
        emit bulletInfoChanged(m_gun.getBulletInfo());
        
        if (m_gun.isEmpty()) {
            QString reloadMsg = "子弹已耗尽！";
            setLastMessage(reloadMsg);
            emit messageChanged(reloadMsg);
            loadBulletsForCurrentRound();
            // 换弹后返回，等待对话框关闭后再继续游戏逻辑
            return;
        }
        
        safeEmitGameStateChanged(m_gameState);
        safeEmitTurnChanged(isPlayerTurn());
        
        checkRoundEnd();
        
        if (m_gameState == GameState::NPC_TURN) {
            QTimer::singleShot(1000, this, &Game::npcDecideAction);
        }
    });
    
    return "";
}

QString Game::handleBlankShot()
{
    return "空包弹";
}

void Game::playerUseProp(int propIndex)
{
    if (m_gameState != GameState::PLAYER_TURN) return;
    
    QVector<Prop> props = m_player.getProps();
    if (propIndex < 0 || propIndex >= props.size()) return;
    
    PropType type = props[propIndex].type;
    
    if (type == PropType::CIGARETTE && m_player.getHealth() < getPlayerMaxHealth()) {
        m_player.removeProp(propIndex);
        m_player.heal(1);
        setLastMessage("你使用了【香烟】，恢复了1点血量！");
        emit messageChanged(m_lastMessage);
        emit propsChanged();
        emit healthChanged(m_player.getHealth(), m_npc.getHealth());
        emit propUsed("cigarette", true);
        return;
    }
    
    if (type == PropType::SAW) {
        if (m_playerSawUsed) {
            setLastMessage("手锯效果尚未结束，无法再次使用！");
            emit messageChanged(m_lastMessage);
            return;
        }
        m_player.removeProp(propIndex);
        m_playerSawUsed = true;
        setLastMessage("你使用了【手锯】，本次开枪伤害翻倍！");
        emit messageChanged(m_lastMessage);
        emit propsChanged();
        emit propUsed("hand_saw", true);
        return;
    }
    
    if (type == PropType::BEER && !m_gun.isEmpty()) {
        m_player.removeProp(propIndex);
        BulletType removed = m_gun.popCurrentBullet();
        setLastMessage(QString("你使用了【啤酒】，退出了当前子弹【%1】！")
                            .arg(removed == BulletType::LIVE ? "实弹" : "空包弹"));
        emit messageChanged(m_lastMessage);
        emit bulletInfoChanged(m_gun.getBulletInfo());
        emit propsChanged();
        emit propUsed("bear", true);
        return;
    }
    
    if (type == PropType::MAGNIFIER) {
        m_player.removeProp(propIndex);
        m_currentBulletVisible = true;
        setLastMessage(QString("你使用了【放大镜】，当前子弹是：【%1】")
                            .arg(getCurrentBullet() == BulletType::LIVE ? "实弹" : "空包弹"));
        emit messageChanged(m_lastMessage);
        emit propsChanged();
        emit propUsed("magnifier", true);
        return;
    }
    
    if (type == PropType::HANDCUFFS) {
        m_player.removeProp(propIndex);
        m_handcuffsEffect = true;
        setLastMessage("你使用了【手铐】，对方的行动被限制！");
        emit messageChanged(m_lastMessage);
        emit propsChanged();
        emit propUsed("handcuffs", true);
        return;
    }
}

void Game::npcUseProp()
{
    QVector<Prop> props = m_npc.getProps();
    if (props.isEmpty()) return;
    
    bool canInfer = npcCanInferBulletType();
    BulletType inferredBullet = npcInferCurrentBullet();
    
    for (int i = 0; i < props.size(); i++) {
        PropType type = props[i].type;
        
        if (type == PropType::CIGARETTE && m_npc.getHealth() < getNPCMaxHealth()) {
            m_npc.removeProp(i);
            m_npc.heal(1);
            setLastMessage("恶魔使用了【香烟】，恢复了1点血量！");
            emit messageChanged(m_lastMessage);
            emit propsChanged();
            emit healthChanged(m_player.getHealth(), m_npc.getHealth());
            emit propUsed("cigarette", false);
            return;
        }
        
        if (type == PropType::MAGNIFIER) {
            m_npc.removeProp(i);
            m_currentBulletVisible = true;
            setLastMessage(QString("恶魔使用了【放大镜】，当前子弹是：【%1】")
                                .arg(getCurrentBullet() == BulletType::LIVE ? "实弹" : "空包弹"));
            emit messageChanged(m_lastMessage);
            emit propsChanged();
            emit propUsed("magnifier", false);
            return;
        }
        
        if (type == PropType::BEER && !m_gun.isEmpty()) {
            BulletType removed = m_gun.popCurrentBullet();
            m_npc.removeProp(i);
            setLastMessage(QString("恶魔使用了【啤酒】，退出了当前子弹【%1】！")
                                .arg(removed == BulletType::LIVE ? "实弹" : "空包弹"));
            emit messageChanged(m_lastMessage);
            emit bulletInfoChanged(m_gun.getBulletInfo());
            emit propsChanged();
            emit propUsed("bear", false);
            return;
        }
        
        if (type == PropType::SAW && !m_npcSawUsed) {
            if (canInfer && inferredBullet == BulletType::LIVE) {
                m_npc.removeProp(i);
                m_npcSawUsed = true;
                setLastMessage("恶魔使用了【手锯】，本次开枪伤害翻倍！");
                emit messageChanged(m_lastMessage);
                emit propsChanged();
                emit propUsed("hand_saw", false);
                return;
            }
        }
        
        if (type == PropType::HANDCUFFS && isHandcuffsUsable()) {
            m_npc.removeProp(i);
            m_npc.setHandcuffsUsedThisRound(true);
            m_handcuffsEffect = true;
            setLastMessage("恶魔使用了【手铐】，对方的行动被限制！");
            emit messageChanged(m_lastMessage);
            emit propsChanged();
            emit propUsed("handcuffs", false);
            return;
        }
    }
    
    for (int i = 0; i < props.size(); i++) {
        PropType type = props[i].type;
        if (type == PropType::SAW && !m_npcSawUsed) {
            m_npc.removeProp(i);
            m_npcSawUsed = true;
            setLastMessage("恶魔使用了【手锯】，本次开枪伤害翻倍！");
            emit messageChanged(m_lastMessage);
            emit propsChanged();
            emit propUsed("hand_saw", false);
            return;
        }
    }
}

void Game::npcUseSpecificProp(PropType type)
{
    QVector<Prop> props = m_npc.getProps();
    for (int i = 0; i < props.size(); i++) {
        if (props[i].type != type) continue;
        
        m_npc.removeProp(i);
        
        switch (type) {
            case PropType::CIGARETTE:
                m_npc.heal(1);
                setLastMessage("恶魔使用了【香烟】，恢复了1点血量！");
                emit healthChanged(m_player.getHealth(), m_npc.getHealth());
                emit propUsed("cigarette", false);
                break;
            case PropType::MAGNIFIER:
                m_currentBulletVisible = true;
                setLastMessage(QString("恶魔使用了【放大镜】，当前子弹是：【%1】")
                                    .arg(getCurrentBullet() == BulletType::LIVE ? "实弹" : "空包弹"));
                emit propUsed("magnifier", false);
                break;
            case PropType::BEER: {
                BulletType removed = m_gun.popCurrentBullet();
                setLastMessage(QString("恶魔使用了【啤酒】，退出了当前子弹【%1】！")
                                    .arg(removed == BulletType::LIVE ? "实弹" : "空包弹"));
                emit bulletInfoChanged(m_gun.getBulletInfo());
                emit propUsed("bear", false);
                break;
            }
            case PropType::SAW:
                m_npcSawUsed = true;
                setLastMessage("恶魔使用了【手锯】，本次开枪伤害翻倍！");
                emit propUsed("hand_saw", false);
                break;
            case PropType::HANDCUFFS:
                m_npc.setHandcuffsUsedThisRound(true);
                m_handcuffsEffect = true;
                setLastMessage("恶魔使用了【手铐】，对方的行动被限制！");
                emit propUsed("handcuffs", false);
                break;
            default:
                break;
        }
        
        emit messageChanged(m_lastMessage);
        emit propsChanged();
        return;
    }
}

void Game::npcDecideAction()
{
    qDebug() << "========== npcDecideAction called ==========";
    qDebug() << "m_gameState=" << (int)m_gameState << "Expected NPC_TURN=" << (int)GameState::NPC_TURN;
    qDebug() << "m_propMusicPlaying=" << m_propMusicPlaying << "m_isShowingDialogs=" << m_isShowingDialogs;
    qDebug() << "m_currentRound=" << m_currentRound << "m_currentTurn=" << m_currentTurn;
    qDebug() << "m_isNPCTakingTurn=" << m_isNPCTakingTurn;
    
    if (m_isNPCTakingTurn) {
        qDebug() << "Early return: NPC is already taking turn";
        return;
    }
    
    if (m_gameState != GameState::NPC_TURN) {
        qDebug() << "Early return: gameState is not NPC_TURN";
        return;
    }
    
    if (m_propMusicPlaying || m_isShowingDialogs) {
        qDebug() << "Delaying: prop music or dialogs showing";
        QTimer::singleShot(100, this, &Game::npcDecideAction);
        return;
    }

    if (m_gun.isEmpty()) {
        qDebug() << "NPC found empty gun, calling loadBulletsForCurrentRound";
        m_isNPCTakingTurn = true;
        loadBulletsForCurrentRound();
        return;
    }

    qDebug() << "NPC proceeding with decision...";
    m_isNPCTakingTurn = true;
    bool canInfer = npcCanInferBulletType();
    BulletType inferredBullet = npcInferCurrentBullet();
    
    if (m_npc.hasProps()) {
        QVector<Prop> props = m_npc.getProps();
        PropType propToUse = PropType::NONE;
        
        for (const Prop& prop : props) {
            if (prop.type == PropType::CIGARETTE && m_npc.getHealth() < getNPCMaxHealth()) {
                propToUse = PropType::CIGARETTE;
                break;
            }
        }
        
        if (propToUse == PropType::NONE) {
            for (const Prop& prop : props) {
                if (prop.type == PropType::MAGNIFIER && !canInfer && !m_npcSawUsed && m_rng->bounded(100) < 30) {
                    propToUse = PropType::MAGNIFIER;
                    break;
                }
            }
        }
        
        if (propToUse == PropType::NONE) {
            for (const Prop& prop : props) {
                if (prop.type == PropType::SAW && !m_npcSawUsed) {
                    if (canInfer && inferredBullet == BulletType::LIVE) {
                        propToUse = PropType::SAW;
                        break;
                    }
                }
            }
        }
        
        if (propToUse == PropType::NONE) {
            for (const Prop& prop : props) {
                bool onlyOneTypeLeft = npcCanInferBulletType();
                if (prop.type == PropType::HANDCUFFS && isHandcuffsUsable() && !onlyOneTypeLeft && m_rng->bounded(100) < 30) {
                    propToUse = PropType::HANDCUFFS;
                    break;
                }
            }
        }
        
        if (propToUse == PropType::NONE) {
            for (const Prop& prop : props) {
                if (prop.type == PropType::SAW && !m_npcSawUsed && !canInfer) {
                    propToUse = PropType::SAW;
                    break;
                }
            }
        }
        
        if (propToUse == PropType::NONE) {
            for (const Prop& prop : props) {
                if (prop.type == PropType::BEER && !m_gun.isEmpty() && !canInfer) {
                    propToUse = PropType::BEER;
                    break;
                }
            }
        }
        
        if (propToUse != PropType::NONE) {
            npcUseSpecificProp(propToUse);
            m_isNPCTakingTurn = false;
            QTimer::singleShot(1000, this, &Game::npcDecideAction);
            return;
        }
    }

    bool shootSelf = false;
    bool sawUsedThisShot = m_npcSawUsed;
    
    if (m_handcuffsEffect) {
        shootSelf = true;
        m_handcuffsEffect = false;
    } else if (canInfer) {
        if (inferredBullet == BulletType::LIVE) {
            shootSelf = false;
        } else {
            shootSelf = true;
        }
    } else if (m_npcSawUsed) {
        shootSelf = false;
    } else {
        shootSelf = (m_npc.getHealth() > m_player.getHealth()) 
                    ? (m_rng->bounded(100) < 60) 
                    : (m_rng->bounded(100) < 40);
    }

    BulletType firedBullet = m_gun.popCurrentBullet();
    bool isLiveBullet = (firedBullet == BulletType::LIVE);

    if (shootSelf && isLiveBullet) {
        int damage = sawUsedThisShot ? 2 : 1;
        m_npc.takeDamage(damage);
        emit healthChanged(m_player.getHealth(), m_npc.getHealth());
    } else if (!shootSelf && isLiveBullet) {
        int damage = sawUsedThisShot ? 2 : 1;
        m_player.takeDamage(damage);
        emit healthChanged(m_player.getHealth(), m_npc.getHealth());
    }
    m_npcSawUsed = false;
    m_currentBulletVisible = false;

    qDebug() << "Emitting npcShooting signal: shootSelf=" << shootSelf << "isLiveBullet=" << isLiveBullet;
    emit npcShooting(shootSelf, isLiveBullet);
    
    QTimer::singleShot(600, this, [this, shootSelf, isLiveBullet]() {
        qDebug() << "========== NPC shooting callback ==========";
        qDebug() << "shootSelf=" << shootSelf << "isLiveBullet=" << isLiveBullet;
        qDebug() << "Before state change: m_gameState=" << (int)m_gameState << "m_currentTurn=" << m_currentTurn;
        QString result;

        if (shootSelf) {
            if (isLiveBullet) {
                result = QString("【实弹】恶魔向自己开枪！造成了1点伤害！恶魔剩余血量：%1")
                            .arg(m_npc.getHealth());

                if (m_npc.isDead()) {
                    if (m_currentRound == 3) {
                        m_gameState = GameState::FINAL_WIN;
                    } else {
                        m_gameState = GameState::ROUND_WIN;
                    }
                    safeEmitGameStateChanged(m_gameState);
                    setLastMessage(m_currentRound == 3 
                        ? "恶魔自裁身亡！恭喜！你赢得了最终胜利！"
                        : QString("恶魔自裁身亡！第%1轮胜利！").arg(m_currentRound));
                    emit messageChanged(m_lastMessage);
                    m_isNPCTakingTurn = false;
                    if (m_gameState == GameState::ROUND_WIN) {
                        checkRoundEnd();
                    }
                    return;
                }

                m_currentTurn = 0;
                m_gameState = GameState::PLAYER_TURN;
                m_isNPCTakingTurn = false;
                qDebug() << "NPC self-shot live bullet: switching to PLAYER_TURN";
            } else {
                result = "【空包弹】恶魔向自己开枪！什么都没发生...恶魔继续开枪！";
                m_currentTurn = 1;
                m_gameState = GameState::NPC_TURN;
                m_isNPCTakingTurn = false;
                qDebug() << "NPC self-shot blank: staying NPC_TURN";
            }
        } else {
            if (isLiveBullet) {
                result = QString("【实弹】恶魔向你开枪！造成了1点伤害！你剩余血量：%1")
                            .arg(m_player.getHealth());

                if (m_player.isDead()) {
                    m_gameState = GameState::FINAL_LOSE;
                    safeEmitGameStateChanged(m_gameState);
                    setLastMessage("你被恶魔射杀了...游戏结束！");
                    emit messageChanged(m_lastMessage);
                    m_isNPCTakingTurn = false;
                    return;
                }

                // 实弹：对方继续开枪（切换到玩家回合）
                m_currentTurn = 0;
                m_gameState = GameState::PLAYER_TURN;
                result += " 轮到你开枪！";
                m_isNPCTakingTurn = false;
                qDebug() << "NPC shot player live bullet: switching to PLAYER_TURN";
            } else {
                result = "【空包弹】恶魔向你开枪！什么都没发生，你继续开枪！";

                // 空包弹：被射击者继续开枪（玩家继续回合）
                m_currentTurn = 0;
                m_gameState = GameState::PLAYER_TURN;
                m_isNPCTakingTurn = false;
                qDebug() << "NPC shot player blank: switching to PLAYER_TURN";
            }
        }

        setLastMessage(result);
        emit messageChanged(result);
        
        emit bulletInfoChanged(m_gun.getBulletInfo());
        
        if (m_gun.isEmpty()) {
            QString reloadMsg = "子弹已耗尽！";
            setLastMessage(reloadMsg);
            emit messageChanged(reloadMsg);
            loadBulletsForCurrentRound();
        }
        
        safeEmitGameStateChanged(m_gameState);
        safeEmitTurnChanged(m_currentTurn == 0);
        
        checkRoundEnd();
        
        if (m_gameState == GameState::NPC_TURN) {
            QTimer::singleShot(1000, this, &Game::npcDecideAction);
        }
    });
}

void Game::checkRoundEnd()
{
    qDebug() << "checkRoundEnd called, m_gameState=" << (int)m_gameState << "m_currentRound=" << m_currentRound << "m_processingRoundEnd=" << m_processingRoundEnd;
    if (m_gameState == GameState::ROUND_WIN && !m_processingRoundEnd) {
        if (m_currentRound < 3) {
            m_processingRoundEnd = true;  // 设置标志防止重复调用
            qDebug() << "Proceeding to round" << (m_currentRound + 1);
            m_currentRound++;
            m_player.setMaxHealth(getRoundMaxHealth(m_currentRound));
            m_npc.setMaxHealth(getRoundMaxHealth(m_currentRound));
            m_player.setHandcuffsUsedThisRound(false);
            m_npc.setHandcuffsUsedThisRound(false);
            m_handcuffsEffect = false;
            m_currentBulletVisible = false;
            m_playerSawUsed = false;
            m_npcSawUsed = false;
            m_beerUsed = false;
            m_isNPCTakingTurn = false;
            m_isNewRound = true;  // 标记新轮次开始
            
            // 保留未使用的道具到下一轮
            // 不重置回合状态，让 loadBulletsForCurrentRound() 决定先手
            emit healthChanged(m_player.getHealth(), m_npc.getHealth());
            setLastMessage(QString("第%1轮开始！双方血量已恢复！").arg(m_currentRound));
            emit messageChanged(m_lastMessage);
            
            // 发出轮次开始信号，显示轮次画面
            qDebug() << "Emitting roundStart signal for round" << m_currentRound;
            emit roundStart(m_currentRound);
        }
    }
}

void Game::advanceTurn()
{
    m_currentTurn = (m_currentTurn + 1) % 2;
    safeEmitTurnChanged(m_currentTurn == 0);
}

BulletType Game::getCurrentBullet() const
{
    return m_gun.getCurrentBullet();
}

bool Game::isHandcuffsUsable() const
{
    return !m_npc.hasHandcuffsUsedThisRound();
}

bool Game::npcCanInferBulletType() const
{
    if (m_currentBulletVisible) {
        return true;
    }
    int totalBullets = m_gun.getRemainingBullets();
    int liveBullets = m_gun.getRemainingLiveBullets();
    int blankBullets = m_gun.getRemainingBlankBullets();
    if (totalBullets > 0 && (liveBullets == 0 || blankBullets == 0)) {
        return true;
    }
    return false;
}

BulletType Game::npcInferCurrentBullet() const
{
    if (m_currentBulletVisible) {
        return m_gun.getCurrentBullet();
    }
    int liveBullets = m_gun.getRemainingLiveBullets();
    int blankBullets = m_gun.getRemainingBlankBullets();
    if (liveBullets == 0) {
        return BulletType::BLANK;
    }
    if (blankBullets == 0) {
        return BulletType::LIVE;
    }
    return m_gun.getCurrentBullet();
}

void Game::nextRound()
{
    checkRoundEnd();
}

int Game::getPlayerMaxHealth() const
{
    return getRoundMaxHealth(m_currentRound);
}

int Game::getNPCMaxHealth() const
{
    return getRoundMaxHealth(m_currentRound);
}