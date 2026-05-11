#ifndef GUN_H
#define GUN_H

#include <QVector>
#include <QRandomGenerator>
#include <QString>

/**
 * @brief 子弹类型枚举
 */
enum class BulletType {
    LIVE,      // 实弹
    BLANK      // 空包弹
};

/**
 * @brief 子弹类
 * 表示一颗子弹，具有类型
 */
struct Bullet {
    BulletType type;

    Bullet(BulletType t) : type(t) {}

    QString toString() const {
        return (type == BulletType::LIVE) ? "实弹" : "空包弹";
    }
};

/**
 * @brief 枪类
 * 管理霰弹枪的子弹装填和发射
 */
class Gun {
public:
    Gun();

    void loadBullets(int total, int blankCount, QRandomGenerator* rng);
    BulletType getCurrentBullet() const;
    BulletType popCurrentBullet();
    int getRemainingBullets() const;
    int getRemainingLiveBullets() const;
    int getRemainingBlankBullets() const;
    bool isEmpty() const;
    QString getBulletInfo() const;

    bool hasMagnifierUsed() const { return m_magnifierUsed; }
    void setMagnifierUsed(bool used) { m_magnifierUsed = used; }
    void resetMagnifierUsed() { m_magnifierUsed = false; }

private:
    QVector<Bullet> m_bullets;      // 子弹容器
    bool m_magnifierUsed;          // 放大镜是否已用于查看当前子弹

    void shuffleBullets(QRandomGenerator* rng);
};

#endif // GUN_H
