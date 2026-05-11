#include "game.h"
#include <QRandomGenerator>

Game::Game(QObject *parent)
    : QObject(parent)
    , m_gameState(GameState::START)
    , m_currentRound(1)
    , m_currentTurn(0)
    , m_sawUsed(false)
    , m_beerUsed(false)
    , m_handcuffsEffect(false)
    , m_currentBulletVisible(false)
    , m_rng(new QRandomGenerator(QRandomGenerator::global()->generate()))
{
    m_player.setName("玩家");
    m_npc.setName("恶魔");
}

Game::~Game() {
    delete m_rng;
}

void Game::initGame() {
    m_currentRound = 1;
    m_currentTurn = 0;
    m_sawUsed = false;
    m_beerUsed = false;
    m_handcuffsEffect = false;
    m_currentBulletVisible = false;
    m_player.clearProps();
    m_npc.clearProps();
    m_player.setMaxHealth(getRoundMaxHealth(1));
    m_npc.setMaxHealth(getRoundMaxHealth(1));
}

void Game::startGame() {
    initGame();
    loadBulletsForCurrentRound();
    m_gameState = GameState::PLAYER_TURN;
    m_currentTurn = 0;
    emit gameStateChanged(m_gameState);
    emit healthChanged(m_player.getHealth(), m_npc.getHealth());
    emit turnChanged(true);
    setLastMessage("第一轮开始！你是先手，请选择操作。");
    emit messageChanged(m_lastMessage);
}

void Game::restartGame() {
    initGame();
    startGame();
}

void Game::loadBulletsForCurrentRound() {
    int loadCount = getBulletLoadCount(m_currentRound);
    int maxBlanks = loadCount / 2;
    int minBlanks = 1;
    if (loadCount > 3) {
        minBlanks = 2;
    }
    
    int blankCount;
    if (m_currentRound == 3) {
        blankCount = maxBlanks;
    } else {
        if (minBlanks > maxBlanks) {
            blankCount = maxBlanks;
        } else {
            blankCount = m_rng->bounded(minBlanks, maxBlanks + 1);
        }
    }
    
    int liveCount = loadCount - blankCount;
    
    QString info = QString("装填完成：共%1发子弹(实弹%2发, 空包弹%3发)")
                        .arg(loadCount).arg(liveCount).arg(blankCount);
    setLastMessage(info);
    emit messageChanged(info);
    
    m_gun.loadBullets(loadCount, blankCount, m_rng);
    emit bulletInfoChanged(m_gun.getBulletInfo());
    
    if (m_currentRound >= 2) {
        generateProps();
    }
}

int Game::getRoundMaxHealth(int round) const {
    switch (round) {
        case 1: return 2;
        case 2: return 4;
        case 3: return 6;
        default: return 2;
    }
}

int Game::getBulletLoadCount(int round) const {
    switch (round) {
        case 1: return m_rng->bounded(2, 5);
        case 2: return m_rng->bounded(4, 9);
        case 3: return 8;
        default: return 4;
    }
}

BulletType Game::getCurrentBullet() const {
    return m_gun.getCurrentBullet();
}

QString Game::shootToSelf() {
    if (m_gameState != GameState::PLAYER_TURN) {
        return "不是你的回合！";
    }
    
    if (m_gun.isEmpty()) {
        loadBulletsForCurrentRound();
        QString msg = "子弹已耗尽，重新装填！";
        setLastMessage(msg);
        emit messageChanged(msg);
        return msg;
    }
    
    BulletType bullet = m_gun.popCurrentBullet();
    QString result;

    if (bullet == BulletType::LIVE) {
        int damage = 1;
        if (m_sawUsed) {
            damage = 2;
            m_sawUsed = false;
        }
        m_player.takeDamage(damage);
        
        result = QString("【实弹】你向自己开枪！造成了%1点伤害！你剩余血量：%2")
                    .arg(damage).arg(m_player.getHealth());

        emit healthChanged(m_player.getHealth(), m_npc.getHealth());

        if (m_player.isDead()) {
            m_gameState = GameState::ROUND_LOSE;
            emit gameStateChanged(m_gameState);
            setLastMessage("你死了...本轮失败！");
            emit messageChanged(m_lastMessage);
            return result;
        }

        if (m_handcuffsEffect) {
            m_handcuffsEffect = false;
            result += "\n【手铐】效果生效，下回合仍由你开枪！";
            m_currentTurn = 0;
            m_gameState = GameState::PLAYER_TURN;
        } else {
            m_currentTurn = 1;
            m_gameState = GameState::NPC_TURN;
        }
    } else {
        result = "【空包弹】你向自己开枪！什么都没发生...你继续开枪！";
        if (m_handcuffsEffect) {
            m_handcuffsEffect = false;
            result += "\n【手铐】效果生效，下回合仍由你开枪！";
        }
        m_currentTurn = 0;
        m_gameState = GameState::PLAYER_TURN;
    }

    m_sawUsed = false;
    m_beerUsed = false;
    
    emit bulletInfoChanged(m_gun.getBulletInfo());
    
    if (m_gun.isEmpty()) {
        loadBulletsForCurrentRound();
        result += "\n子弹已耗尽，自动重新装填！";
    }
    
    setLastMessage(result);
    emit messageChanged(result);
    emit gameStateChanged(m_gameState);
    emit turnChanged(m_currentTurn == 0);
    
    checkRoundEnd();
    
    if (m_gameState == GameState::NPC_TURN) {
        QTimer::singleShot(1000, this, &Game::npcDecideAction);
    }
    
    return result;
}

QString Game::shootToNPC() {
    if (m_gameState != GameState::PLAYER_TURN) {
        return "不是你的回合！";
    }
    
    if (m_gun.isEmpty()) {
        loadBulletsForCurrentRound();
        QString msg = "子弹已耗尽，重新装填！";
        setLastMessage(msg);
        emit messageChanged(msg);
        return msg;
    }
    
    BulletType bullet = m_gun.popCurrentBullet();
    QString result;

    if (bullet == BulletType::LIVE) {
        int damage = 1;
        if (m_sawUsed) {
            damage = 2;
            m_sawUsed = false;
        }
        m_npc.takeDamage(damage);
        
        result = QString("【实弹】你向恶魔开枪！造成了%1点伤害！恶魔剩余血量：%2")
                    .arg(damage).arg(m_npc.getHealth());

        emit healthChanged(m_player.getHealth(), m_npc.getHealth());

        if (m_npc.isDead()) {
            if (m_currentRound == 3) {
                m_gameState = GameState::FINAL_WIN;
                emit gameStateChanged(m_gameState);
                setLastMessage("恭喜！你击败了恶魔！最终胜利！");
                emit messageChanged(m_lastMessage);
            } else {
                m_gameState = GameState::ROUND_WIN;
                emit gameStateChanged(m_gameState);
                setLastMessage(QString("你击败了恶魔！第%1轮胜利！").arg(m_currentRound));
                emit messageChanged(m_lastMessage);
                checkRoundEnd();
            }
            return result;
        }

        if (m_handcuffsEffect) {
            m_handcuffsEffect = false;
            result += "\n【手铐】效果生效，下回合仍由你开枪！";
            m_currentTurn = 0;
            m_gameState = GameState::PLAYER_TURN;
        } else {
            m_currentTurn = 1;
            m_gameState = GameState::NPC_TURN;
        }
    } else {
        result = "【空包弹】你向恶魔开枪！什么都没发生...轮到恶魔开枪！";
        m_currentTurn = 1;
        m_gameState = GameState::NPC_TURN;
    }

    m_sawUsed = false;
    m_beerUsed = false;
    
    emit bulletInfoChanged(m_gun.getBulletInfo());
    
    if (m_gun.isEmpty()) {
        loadBulletsForCurrentRound();
        result += "\n子弹已耗尽，自动重新装填！";
    }
    
    setLastMessage(result);
    emit messageChanged(result);
    emit gameStateChanged(m_gameState);
    emit turnChanged(m_currentTurn == 0);
    
    checkRoundEnd();
    
    if (m_gameState == GameState::NPC_TURN) {
        QTimer::singleShot(1000, this, &Game::npcDecideAction);
    }
    
    return result;
}

void Game::setPlayerTurn(bool isPlayer) {
    m_currentTurn = isPlayer ? 0 : 1;
    emit turnChanged(isPlayer);
}

void Game::advanceTurn() {
    if (m_currentTurn == 0) {
        m_currentTurn = 1;
        m_gameState = GameState::NPC_TURN;
    } else {
        m_currentTurn = 0;
        m_gameState = GameState::PLAYER_TURN;
    }
    emit gameStateChanged(m_gameState);
    emit turnChanged(m_currentTurn == 0);
}

void Game::generateProps() {
    int propCount = (m_currentRound == 2) ? 2 : 4;

    QVector<Prop> playerProps = PropManager::generateRandomProps(propCount, m_rng);
    QVector<Prop> npcProps = PropManager::generateRandomProps(propCount, m_rng);

    for (const Prop& p : playerProps) {
        m_player.addProp(p);
    }
    for (const Prop& p : npcProps) {
        m_npc.addProp(p);
    }

    emit propsChanged();
}

void Game::playerUseProp(int propIndex) {
    if (propIndex < 0 || propIndex >= m_player.getProps().size()) {
        return;
    }

    Prop prop = m_player.getProps().at(propIndex);
    m_player.removeProp(propIndex);
    QString result;

    switch (prop.type) {
        case PropType::HANDCUFFS:
            if (!isHandcuffsUsable()) {
                result = "手铐本回合已使用过，无法再次使用！";
                m_player.addProp(prop);
            } else {
                m_handcuffsEffect = true;
                result = "你使用了【手铐】！本回合开枪结束后，下一轮仍由你开枪！";
                m_player.setHandcuffsUsedThisRound(true);
            }
            break;

        case PropType::MAGNIFIER:
            m_currentBulletVisible = true;
            result = QString("你使用了【放大镜】！当前子弹是：%1")
                        .arg(getCurrentBullet() == BulletType::LIVE ? "实弹" : "空包弹");
            break;

        case PropType::SAW:
            m_sawUsed = true;
            result = "你使用了【手锯】！下次开枪如果射出实弹，伤害+1！";
            break;

        case PropType::CIGARETTE:
            if (m_player.getHealth() < getPlayerMaxHealth()) {
                m_player.heal(1);
                result = QString("你使用了【香烟】！恢复了1点血量！当前血量：%1/%2")
                            .arg(m_player.getHealth()).arg(getPlayerMaxHealth());
                emit healthChanged(m_player.getHealth(), m_npc.getHealth());
            } else {
                result = "你使用了【香烟】，但血量已满！没有任何效果。";
                m_player.addProp(prop);
            }
            break;

        case PropType::BEER:
            if (!m_gun.isEmpty()) {
                BulletType removed = m_gun.popCurrentBullet();
                result = QString("你使用了【啤酒】！退出了当前子弹【%1】，该子弹作废！")
                            .arg(removed == BulletType::LIVE ? "实弹" : "空包弹");
                emit bulletInfoChanged(m_gun.getBulletInfo());
            } else {
                result = "枪已空，啤酒没有任何效果！";
                m_player.addProp(prop);
            }
            break;
    }

    setLastMessage(result);
    emit messageChanged(result);
    emit propsChanged();
}

bool Game::isHandcuffsUsable() const {
    return !m_player.hasHandcuffsUsedThisRound();
}

void Game::npcUseProp() {
    if (m_npc.getProps().isEmpty()) return;

    for (int i = 0; i < m_npc.getProps().size(); ++i) {
        PropType type = m_npc.getProps().at(i).type;
        
        if (type == PropType::CIGARETTE && m_npc.getHealth() < getNPCMaxHealth()) {
            m_npc.removeProp(i);
            m_npc.heal(1);
            setLastMessage("恶魔使用了【香烟】恢复了1点血量！");
            emit messageChanged(m_lastMessage);
            emit propsChanged();
            emit healthChanged(m_player.getHealth(), m_npc.getHealth());
            return;
        }
        
        if (type == PropType::BEER && !m_gun.isEmpty()) {
            BulletType removed = m_gun.popCurrentBullet();
            m_npc.removeProp(i);
            setLastMessage(QString("恶魔使用了【啤酒】！退出了当前子弹【%1】！")
                                .arg(removed == BulletType::LIVE ? "实弹" : "空包弹"));
            emit messageChanged(m_lastMessage);
            emit bulletInfoChanged(m_gun.getBulletInfo());
            emit propsChanged();
            return;
        }
        
        if (type == PropType::MAGNIFIER) {
            m_npc.removeProp(i);
            m_currentBulletVisible = true;
            setLastMessage(QString("恶魔使用了【放大镜】！当前子弹是：%1")
                                .arg(getCurrentBullet() == BulletType::LIVE ? "实弹" : "空包弹"));
            emit messageChanged(m_lastMessage);
            emit propsChanged();
            return;
        }
    }
}

void Game::npcDecideAction() {
    if (m_gameState != GameState::NPC_TURN) return;

    if (!m_npc.getProps().isEmpty() && m_rng->bounded(100) < 30) {
        npcUseProp();
    }

    if (m_gun.isEmpty()) {
        loadBulletsForCurrentRound();
    }

    BulletType bullet = m_gun.getCurrentBullet();
    bool shootSelf = false;

    if (m_currentBulletVisible && bullet == BulletType::BLANK) {
        shootSelf = false;
    } else if (m_currentBulletVisible && bullet == BulletType::LIVE) {
        shootSelf = m_npc.getHealth() > 1 ? (m_rng->bounded(100) < 40) : true;
    } else {
        shootSelf = (m_npc.getHealth() > m_player.getHealth()) 
                    ? (m_rng->bounded(100) < 60) 
                    : (m_rng->bounded(100) < 40);
    }

    BulletType firedBullet = m_gun.popCurrentBullet();
    QString result;

    if (shootSelf) {
        if (firedBullet == BulletType::LIVE) {
            m_npc.takeDamage(1);
            result = QString("【实弹】恶魔向自己开枪！造成了1点伤害！恶魔剩余血量：%1")
                        .arg(m_npc.getHealth());
            emit healthChanged(m_player.getHealth(), m_npc.getHealth());

            if (m_npc.isDead()) {
                if (m_currentRound == 3) {
                    m_gameState = GameState::FINAL_WIN;
                } else {
                    m_gameState = GameState::ROUND_WIN;
                }
                emit gameStateChanged(m_gameState);
                setLastMessage(m_currentRound == 3 
                    ? "恶魔自裁身亡！恭喜！你赢得了最终胜利！"
                    : QString("恶魔自裁身亡！第%1轮胜利！").arg(m_currentRound));
                emit messageChanged(m_lastMessage);
                if (m_gameState == GameState::ROUND_WIN) {
                    checkRoundEnd();
                }
                return;
            }

            m_currentTurn = 0;
            m_gameState = GameState::PLAYER_TURN;
        } else {
            result = "【空包弹】恶魔向自己开枪！什么都没发生...恶魔继续开枪！";
            m_currentTurn = 1;
            m_gameState = GameState::NPC_TURN;
        }
    } else {
        if (firedBullet == BulletType::LIVE) {
            m_player.takeDamage(1);
            result = QString("【实弹】恶魔向你开枪！造成了1点伤害！你剩余血量：%1")
                        .arg(m_player.getHealth());
            emit healthChanged(m_player.getHealth(), m_npc.getHealth());

            if (m_player.isDead()) {
                m_gameState = GameState::ROUND_LOSE;
                emit gameStateChanged(m_gameState);
                setLastMessage("你被恶魔射杀了...本轮失败！");
                emit messageChanged(m_lastMessage);
                return;
            }

            m_currentTurn = 0;
            m_gameState = GameState::PLAYER_TURN;
        } else {
            result = "【空包弹】恶魔向你开枪！什么都没发生...轮到你开枪！";
            m_currentTurn = 0;
            m_gameState = GameState::PLAYER_TURN;
        }
    }

    emit bulletInfoChanged(m_gun.getBulletInfo());
    
    if (m_gun.isEmpty()) {
        loadBulletsForCurrentRound();
        result += "\n子弹已耗尽，自动重新装填！";
    }
    
    setLastMessage(result);
    emit messageChanged(result);
    emit gameStateChanged(m_gameState);
    emit turnChanged(m_currentTurn == 0);
    
    checkRoundEnd();
    
    if (m_gameState == GameState::NPC_TURN) {
        QTimer::singleShot(1000, this, &Game::npcDecideAction);
    }
}

void Game::checkRoundEnd() {
    if (m_gameState == GameState::ROUND_WIN) {
        if (m_currentRound < 3) {
            m_currentRound++;
            m_player.setMaxHealth(getRoundMaxHealth(m_currentRound));
            m_npc.setMaxHealth(getRoundMaxHealth(m_currentRound));
            m_player.setHandcuffsUsedThisRound(false);
            m_npc.setHandcuffsUsedThisRound(false);
            m_handcuffsEffect = false;
            m_currentBulletVisible = false;
            m_sawUsed = false;
            m_beerUsed = false;
            
            loadBulletsForCurrentRound();
            
            m_currentTurn = 0;
            m_gameState = GameState::PLAYER_TURN;
            
            emit gameStateChanged(m_gameState);
            emit healthChanged(m_player.getHealth(), m_npc.getHealth());
            emit turnChanged(true);
            setLastMessage(QString("第%1轮开始！双方血量已恢复！你继续先手！").arg(m_currentRound));
            emit messageChanged(m_lastMessage);
        }
    }
}

void Game::nextRound() {
    checkRoundEnd();
}

int Game::getPlayerMaxHealth() const {
    return getRoundMaxHealth(m_currentRound);
}

int Game::getNPCMaxHealth() const {
    return getRoundMaxHealth(m_currentRound);
}

bool Game::isCurrentBulletVisible() const {
    return m_currentBulletVisible;
}

void Game::setCurrentBulletVisible(bool visible) {
    m_currentBulletVisible = visible;
}
