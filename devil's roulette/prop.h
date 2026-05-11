#ifndef PROP_H
#define PROP_H

#include <QString>
#include <QVector>
#include <QRandomGenerator>

/**
 * @brief 道具类型枚举
 */
enum class PropType {
    NONE,
    HANDCUFFS,    // 手铐：保持当前开枪者
    MAGNIFIER,    // 放大镜：查看当前子弹
    SAW,          // 手锯：实弹伤害+1
    CIGARETTE,    // 香烟：恢复1滴血
    BEER          // 啤酒：退出当前子弹
};

/**
 * @brief 道具类
 * 表示一个道具，具有类型和名称
 */
struct Prop {
    PropType type;  // 道具类型

    Prop(PropType t) : type(t) {}

    QString getName() const {
        switch (type) {
            case PropType::HANDCUFFS: return "手铐";
            case PropType::MAGNIFIER: return "放大镜";
            case PropType::SAW: return "手锯";
            case PropType::CIGARETTE: return "香烟";
            case PropType::BEER: return "啤酒";
        }
        return "";
    }

    QString getImageName() const {
        switch (type) {
            case PropType::HANDCUFFS: return "handcuffs";
            case PropType::MAGNIFIER: return "magnifier";
            case PropType::SAW: return "hand_saw";
            case PropType::CIGARETTE: return "cigarette";
            case PropType::BEER: return "bear";
        }
        return "";
    }

    QString getDescription() const {
        switch (type) {
            case PropType::HANDCUFFS: return "本次结束后，下一轮仍由你开枪";
            case PropType::MAGNIFIER: return "查看当前子弹类型";
            case PropType::SAW: return "实弹伤害+1";
            case PropType::CIGARETTE: return "恢复1滴血";
            case PropType::BEER: return "退出当前子弹";
        }
        return "";
    }
};

/**
 * @brief 道具管理类
 * 提供道具的随机生成功能
 */
class PropManager {
public:
    static QVector<Prop> generateRandomProps(int count, QRandomGenerator* rng) {
        QVector<Prop> props;
        for (int i = 0; i < count; ++i) {
            int randVal = rng->bounded(5);
            props.append(Prop(static_cast<PropType>(randVal)));
        }
        return props;
    }
};

#endif // PROP_H
