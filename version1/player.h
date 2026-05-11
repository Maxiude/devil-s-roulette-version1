#ifndef PLAYER_H
#define PLAYER_H

#include "prop.h"
#include <QVector>
#include <QString>

/**
 * @brief 玩家类
 * 表示玩家或NPC，拥有血量和道具
 */
class Player {
public:
    Player();

    void setMaxHealth(int health);
    int getHealth() const { return m_health; }
    int getMaxHealth() const { return m_maxHealth; }

    bool isDead() const { return m_health <= 0; }

    void takeDamage(int damage = 1);
    void heal(int amount = 1);

    void addProp(const Prop& prop);
    void removeProp(int index);
    QVector<Prop> getProps() const { return m_props; }
    bool hasProps() const { return !m_props.isEmpty(); }
    void clearProps();

    void setHandcuffsUsedThisRound(bool used) { m_handcuffsUsedThisRound = used; }
    bool hasHandcuffsUsedThisRound() const { return m_handcuffsUsedThisRound; }

    QString getName() const { return m_name; }
    void setName(const QString& name) { m_name = name; }

private:
    QString m_name;
    int m_health;
    int m_maxHealth;
    QVector<Prop> m_props;
    bool m_handcuffsUsedThisRound;
};

#endif // PLAYER_H
