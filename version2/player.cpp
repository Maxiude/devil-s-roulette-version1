#include "player.h"

Player::Player()
    : m_name("Player")
    , m_health(2)
    , m_maxHealth(2)
    , m_handcuffsUsedThisRound(false)
{
}

void Player::setMaxHealth(int health) {
    m_maxHealth = health;
    m_health = health;
}

void Player::takeDamage(int damage) {
    m_health -= damage;
    if (m_health < 0) m_health = 0;
}

void Player::heal(int amount) {
    m_health += amount;
    if (m_health > m_maxHealth) {
        m_health = m_maxHealth;
    }
}

void Player::addProp(const Prop& prop) {
    m_props.append(prop);
}

void Player::removeProp(int index) {
    if (index >= 0 && index < m_props.size()) {
        m_props.remove(index);
    }
}

void Player::clearProps() {
    m_props.clear();
    m_handcuffsUsedThisRound = false;
}
