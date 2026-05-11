#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QLabel>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QProgressBar>
#include <QMessageBox>
#include <QDialog>
#include <QListWidget>
#include <QScrollArea>
#include <QTimer>
#include <QKeyEvent>
#include <QPainter>
#include <QTransform>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QUrl>
#include "game.h"

/**
 * @brief 主窗口类
 * 管理游戏的所有Qt界面元素和用户交互
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    


private slots:
    void onStartGame();
    void onShootSelf();
    void onShootNPC();
    void onUseProp();
    void onRestart();
    void onExit();
    void onNextRound();
    void onGameStateChanged(GameState state);
    void onHealthChanged(int playerHealth, int npcHealth);
    void onBulletInfoChanged(const QString& info);
    void onPropsChanged();
    void onMessageChanged(const QString& message);
    void onTurnChanged(bool isPlayerTurn);
    void npcTurnDelay();
    void onShootAnimation();
    void onDamageFlash();
    void onPlayerShooting(bool shootSelf, bool isLiveBullet);
    void onNPCShooting(bool shootSelf, bool isLiveBullet);
    void showPauseMenu();
    void onPauseMenuContinue();
    void onPauseMenuRules();
    void onPauseMenuRestart();
    void onPauseMenuExit();
    void onPropUsed(const QString& propName, bool isPlayer);
    void showVolumeSettings();

protected:
    void keyPressEvent(QKeyEvent* event) override;
    bool eventFilter(QObject* obj, QEvent* event) override;

private:
    void setupUI();
    void setupStartScreen();
    void setupGameScreen();
    void setupEndScreen();
    void updateHealthDisplay();
    void updatePropsDisplay();
    void showBulletVisible();
    void hideBulletVisible();
    void enablePlayerControls(bool enable);
    void showPropSelectionDialog();
    void showRulesDialog();
    void showRoundStartScreen(int round);
    void showBulletLoadInfo(int liveCount, int blankCount);
    void showPropAcquiredScreen(const QVector<Prop>& props);
    void onPropSelectedFromDialog(Prop prop);

    QWidget* m_centralWidget;
    QVBoxLayout* m_mainLayout;

    // 开始界面
    QWidget* m_startWidget;
    QVBoxLayout* m_startLayout;
    QLabel* m_titleLabel;
    QPushButton* m_startButton;
    QPushButton* m_rulesButton;
    QPushButton* m_volumeButtonStart;
    QPushButton* m_exitButtonStart;

    // 游戏界面
    QWidget* m_gameWidget;
    QVBoxLayout* m_gameLayout;

    QLabel* m_roundLabel;
    QLabel* m_turnLabel;
    QLabel* m_messageLabel;

    QLabel* m_npcAvatar;
    QLabel* m_npcNameLabel;
    QList<QLabel*> m_npcHearts;

    QLabel* m_playerAvatar;
    QLabel* m_playerNameLabel;
    QList<QLabel*> m_playerHearts;

    QLabel* m_gunLabel;
    QLabel* m_fireLabel;
    QPixmap m_originalGunPixmap;

    QWidget* m_actionGroup;
    QPushButton* m_shootSelfButton;
    QPushButton* m_shootNPCButton;
    QPushButton* m_usePropButton;

    QVector<Prop> m_currentDialogProps;
    QDialog* m_currentPropDialog;

    // 结束界面
    QWidget* m_endWidget;
    QVBoxLayout* m_endLayout;
    QLabel* m_endIconLabel;
    QLabel* m_endTitleLabel;
    QLabel* m_endMessageLabel;
    QPushButton* m_restartButton;
    QPushButton* m_exitButton;

    // 暂停菜单
    QDialog* m_pauseDialog;

    Game* m_game;
    QTimer* m_npcTimer;
    QTimer* m_shootAnimationTimer;
    QTimer* m_damageFlashTimer;
    int m_shootAnimationFrame;
    
    QMediaPlayer* m_backgroundMusic;
    QAudioOutput* m_audioOutput;
    
    QMediaPlayer* m_sfxPlayer;
    QAudioOutput* m_sfxAudioOutput;
    
    QMediaPlayer* m_propMusicPlayer;
    QAudioOutput* m_propMusicOutput;
    bool m_isPropMusicPlaying;
};

#endif // MAINWINDOW_H
