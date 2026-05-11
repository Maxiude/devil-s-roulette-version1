#include "gun.h"
#include <algorithm>

Gun::Gun() : m_magnifierUsed(false) {}

void Gun::loadBullets(int total, int blankCount, QRandomGenerator* rng) {
    m_bullets.clear();
    m_magnifierUsed = false;

    int liveCount = total - blankCount;

    for (int i = 0; i < blankCount; ++i) {
        m_bullets.append(Bullet(BulletType::BLANK));
    }
    for (int i = 0; i < liveCount; ++i) {
        m_bullets.append(Bullet(BulletType::LIVE));
    }

    shuffleBullets(rng);
}

void Gun::shuffleBullets(QRandomGenerator* rng) {
    for (int i = m_bullets.size() - 1; i > 0; --i) {
        int j = rng->bounded(i + 1);
        std::swap(m_bullets[i], m_bullets[j]);
    }
}

BulletType Gun::getCurrentBullet() const {
    if (m_bullets.isEmpty()) {
        return BulletType::BLANK;
    }
    return m_bullets.first().type;
}

BulletType Gun::popCurrentBullet() {
    if (m_bullets.isEmpty()) {
        return BulletType::BLANK;
    }
    m_magnifierUsed = false;
    return m_bullets.takeFirst().type;
}

int Gun::getRemainingBullets() const {
    return m_bullets.size();
}

int Gun::getRemainingLiveBullets() const {
    int count = 0;
    for (const Bullet& bullet : m_bullets) {
        if (bullet.type == BulletType::LIVE) {
            count++;
        }
    }
    return count;
}

int Gun::getRemainingBlankBullets() const {
    int count = 0;
    for (const Bullet& bullet : m_bullets) {
        if (bullet.type == BulletType::BLANK) {
            count++;
        }
    }
    return count;
}

bool Gun::isEmpty() const {
    return m_bullets.isEmpty();
}

QString Gun::getBulletInfo() const {
    if (m_bullets.isEmpty()) {
        return "枪已空";
    }
    
    int liveCount = 0;
    int blankCount = 0;
    for (const Bullet& bullet : m_bullets) {
        if (bullet.type == BulletType::LIVE) {
            liveCount++;
        } else {
            blankCount++;
        }
    }
    
    return QString("剩余子弹: %1发 (实弹:%2, 空包弹:%3)").arg(m_bullets.size()).arg(liveCount).arg(blankCount);
}
