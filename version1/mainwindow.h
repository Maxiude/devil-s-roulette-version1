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
#include <QTimer>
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

private:
    void setupUI();
    void setupStartScreen();
    void setupGameScreen();
    void setupEndScreen();
    void updateHealthDisplay();
    void updatePropsDisplay();
    void updateBulletDisplay();
    void showBulletVisible();
    void hideBulletVisible();
    void enablePlayerControls(bool enable);
    void showPropSelectionDialog();

    QWidget* m_centralWidget;
    QVBoxLayout* m_mainLayout;

    // 开始界面
    QWidget* m_startWidget;
    QVBoxLayout* m_startLayout;
    QLabel* m_titleLabel;
    QPushButton* m_startButton;

    // 游戏界面
    QWidget* m_gameWidget;
    QVBoxLayout* m_gameLayout;

    QLabel* m_roundLabel;
    QLabel* m_turnLabel;

    QGroupBox* m_playerGroup;
    QVBoxLayout* m_playerLayout;
    QLabel* m_playerNameLabel;
    QProgressBar* m_playerHealthBar;
    QLabel* m_playerHealthLabel;

    QGroupBox* m_npcGroup;
    QVBoxLayout* m_npcLayout;
    QLabel* m_npcNameLabel;
    QProgressBar* m_npcHealthBar;
    QLabel* m_npcHealthLabel;

    QLabel* m_bulletInfoLabel;
    QLabel* m_currentBulletLabel;

    QGroupBox* m_actionGroup;
    QHBoxLayout* m_actionLayout;
    QPushButton* m_shootSelfButton;
    QPushButton* m_shootNPCButton;
    QPushButton* m_usePropButton;

    QGroupBox* m_propsGroup;
    QVBoxLayout* m_propsLayout;
    QListWidget* m_propsListWidget;

    QGroupBox* m_logGroup;
    QTextEdit* m_logTextEdit;

    // 结束界面
    QWidget* m_endWidget;
    QVBoxLayout* m_endLayout;
    QLabel* m_endTitleLabel;
    QLabel* m_endMessageLabel;
    QPushButton* m_restartButton;
    QPushButton* m_exitButton;

    Game* m_game;
    QTimer* m_npcTimer;
};

#endif // MAINWINDOW_H
