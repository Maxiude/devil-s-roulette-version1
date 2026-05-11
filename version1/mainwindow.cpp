#include "mainwindow.h"
#include <QFont>
#include <QPalette>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_game(new Game(this))
    , m_npcTimer(new QTimer(this))
{
    setupUI();

    connect(m_game, &Game::gameStateChanged, this, &MainWindow::onGameStateChanged);
    connect(m_game, &Game::healthChanged, this, &MainWindow::onHealthChanged);
    connect(m_game, &Game::bulletInfoChanged, this, &MainWindow::onBulletInfoChanged);
    connect(m_game, &Game::propsChanged, this, &MainWindow::onPropsChanged);
    connect(m_game, &Game::messageChanged, this, &MainWindow::onMessageChanged);
    connect(m_game, &Game::turnChanged, this, &MainWindow::onTurnChanged);

    connect(m_npcTimer, &QTimer::timeout, this, &MainWindow::npcTurnDelay);

    m_startWidget->show();
    m_gameWidget->hide();
    m_endWidget->hide();
}

MainWindow::~MainWindow() {
}

void MainWindow::setupUI() {
    setWindowTitle("恶魔轮盘 - Devil's Roulette");
    setFixedSize(700, 600);

    m_centralWidget = new QWidget(this);
    setCentralWidget(m_centralWidget);
    m_mainLayout = new QVBoxLayout(m_centralWidget);

    setupStartScreen();
    setupGameScreen();
    setupEndScreen();
}

void MainWindow::setupStartScreen() {
    m_startWidget = new QWidget();
    m_startLayout = new QVBoxLayout(m_startWidget);

    m_titleLabel = new QLabel("【恶魔轮盘】\nDevil's Roulette");
    m_titleLabel->setAlignment(Qt::AlignCenter);
    QFont titleFont("Microsoft YaHei", 24, QFont::Bold);
    m_titleLabel->setFont(titleFont);

    QLabel* subtitleLabel = new QLabel("南开大学C++大作业");
    subtitleLabel->setAlignment(Qt::AlignCenter);
    QFont subFont("Microsoft YaHei", 12);
    subtitleLabel->setFont(subFont);

    QLabel* rulesLabel = new QLabel(
        "【游戏规则】\n\n"
        "1. 你与恶魔进行俄罗斯轮盘赌对决\n"
        "2. 轮流开枪，可以向自己或对方射击\n"
        "3. 实弹造成伤害，空包弹不造成伤害\n"
        "4. 空包弹后继续开枪，实弹后换对方开枪\n"
        "5. 先将对方血量降至0者获胜\n"
        "6. 必须连胜三轮才能最终胜利\n\n"
        "【道具说明】（第2-3轮可用）\n"
        "手铐: 保持当前开枪者\n"
        "放大镜: 查看当前子弹\n"
        "手锯: 实弹伤害+1\n"
        "香烟: 恢复1点血\n"
        "啤酒: 退出当前子弹"
    );
    rulesLabel->setAlignment(Qt::AlignCenter);
    QFont rulesFont("Microsoft YaHei", 10);
    rulesLabel->setFont(rulesFont);

    m_startButton = new QPushButton("开始游戏");
    m_startButton->setFixedSize(150, 50);
    QFont btnFont("Microsoft YaHei", 14, QFont::Bold);
    m_startButton->setFont(btnFont);

    m_startLayout->addStretch();
    m_startLayout->addWidget(m_titleLabel);
    m_startLayout->addWidget(subtitleLabel);
    m_startLayout->addSpacing(20);
    m_startLayout->addWidget(rulesLabel);
    m_startLayout->addSpacing(20);
    m_startLayout->addWidget(m_startButton, 0, Qt::AlignCenter);
    m_startLayout->addStretch();

    m_mainLayout->addWidget(m_startWidget);

    connect(m_startButton, &QPushButton::clicked, this, &MainWindow::onStartGame);
}

void MainWindow::setupGameScreen() {
    m_gameWidget = new QWidget();
    m_gameLayout = new QVBoxLayout(m_gameWidget);

    // 轮次和回合显示
    QHBoxLayout* topLayout = new QHBoxLayout();
    m_roundLabel = new QLabel("第 1 轮");
    QFont roundFont("Microsoft YaHei", 16, QFont::Bold);
    m_roundLabel->setFont(roundFont);
    m_turnLabel = new QLabel("你的回合");
    QFont turnFont("Microsoft YaHei", 14);
    m_turnLabel->setFont(turnFont);
    topLayout->addWidget(m_roundLabel);
    topLayout->addStretch();
    topLayout->addWidget(m_turnLabel);

    // 玩家血量显示
    m_playerGroup = new QGroupBox("玩家");
    m_playerLayout = new QVBoxLayout();
    m_playerNameLabel = new QLabel("你");
    m_playerHealthBar = new QProgressBar();
    m_playerHealthBar->setRange(0, 2);
    m_playerHealthBar->setValue(2);
    m_playerHealthBar->setFixedHeight(25);
    m_playerHealthLabel = new QLabel("2 / 2");
    m_playerLayout->addWidget(m_playerNameLabel);
    m_playerLayout->addWidget(m_playerHealthBar);
    m_playerLayout->addWidget(m_playerHealthLabel);
    m_playerGroup->setLayout(m_playerLayout);

    // NPC血量显示
    m_npcGroup = new QGroupBox("恶魔");
    m_npcLayout = new QVBoxLayout();
    m_npcNameLabel = new QLabel("恶魔");
    m_npcHealthBar = new QProgressBar();
    m_npcHealthBar->setRange(0, 2);
    m_npcHealthBar->setValue(2);
    m_npcHealthBar->setFixedHeight(25);
    m_npcHealthLabel = new QLabel("2 / 2");
    m_npcLayout->addWidget(m_npcNameLabel);
    m_npcLayout->addWidget(m_npcHealthBar);
    m_npcLayout->addWidget(m_npcHealthLabel);
    m_npcGroup->setLayout(m_npcLayout);

    // 子弹信息
    QHBoxLayout* bulletLayout = new QHBoxLayout();
    m_bulletInfoLabel = new QLabel("子弹信息：尚未装填");
    QFont bulletFont("Microsoft YaHei", 12);
    m_bulletInfoLabel->setFont(bulletFont);
    m_currentBulletLabel = new QLabel("");
    m_currentBulletLabel->setFont(bulletFont);
    bulletLayout->addWidget(m_bulletInfoLabel);
    bulletLayout->addStretch();
    bulletLayout->addWidget(m_currentBulletLabel);

    // 操作按钮
    m_actionGroup = new QGroupBox("操作");
    m_actionLayout = new QHBoxLayout();
    m_shootSelfButton = new QPushButton("向自己射击");
    m_shootSelfButton->setFixedSize(120, 50);
    QFont actionFont("Microsoft YaHei", 11);
    m_shootSelfButton->setFont(actionFont);
    m_shootNPCButton = new QPushButton("向恶魔射击");
    m_shootNPCButton->setFixedSize(120, 50);
    m_shootNPCButton->setFont(actionFont);
    m_usePropButton = new QPushButton("使用道具");
    m_usePropButton->setFixedSize(120, 50);
    m_usePropButton->setFont(actionFont);
    m_actionLayout->addWidget(m_shootSelfButton);
    m_actionLayout->addWidget(m_shootNPCButton);
    m_actionLayout->addWidget(m_usePropButton);
    m_actionGroup->setLayout(m_actionLayout);

    // 道具栏
    m_propsGroup = new QGroupBox("我的道具");
    m_propsLayout = new QVBoxLayout();
    m_propsListWidget = new QListWidget();
    m_propsListWidget->setMaximumHeight(80);
    m_propsLayout->addWidget(m_propsListWidget);
    m_propsGroup->setLayout(m_propsLayout);

    // 日志区
    m_logGroup = new QGroupBox("游戏日志");
    QVBoxLayout* logLayout = new QVBoxLayout();
    m_logTextEdit = new QTextEdit();
    m_logTextEdit->setReadOnly(true);
    m_logTextEdit->setMaximumHeight(120);
    logLayout->addWidget(m_logTextEdit);
    m_logGroup->setLayout(logLayout);

    // 添加到主布局
    m_gameLayout->addLayout(topLayout);
    m_gameLayout->addWidget(m_playerGroup);
    m_gameLayout->addWidget(m_npcGroup);
    m_gameLayout->addLayout(bulletLayout);
    m_gameLayout->addWidget(m_actionGroup);
    m_gameLayout->addWidget(m_propsGroup);
    m_gameLayout->addWidget(m_logGroup);

    m_mainLayout->addWidget(m_gameWidget);

    connect(m_shootSelfButton, &QPushButton::clicked, this, &MainWindow::onShootSelf);
    connect(m_shootNPCButton, &QPushButton::clicked, this, &MainWindow::onShootNPC);
    connect(m_usePropButton, &QPushButton::clicked, this, &MainWindow::onUseProp);
}

void MainWindow::setupEndScreen() {
    m_endWidget = new QWidget();
    m_endLayout = new QVBoxLayout(m_endWidget);

    m_endTitleLabel = new QLabel("");
    m_endTitleLabel->setAlignment(Qt::AlignCenter);
    QFont titleFont("Microsoft YaHei", 28, QFont::Bold);
    m_endTitleLabel->setFont(titleFont);

    m_endMessageLabel = new QLabel("");
    m_endMessageLabel->setAlignment(Qt::AlignCenter);
    m_endMessageLabel->setWordWrap(true);
    QFont msgFont("Microsoft YaHei", 14);
    m_endMessageLabel->setFont(msgFont);

    QHBoxLayout* btnLayout = new QHBoxLayout();
    m_restartButton = new QPushButton("重新开始");
    m_restartButton->setFixedSize(120, 45);
    QFont btnFont("Microsoft YaHei", 12);
    m_restartButton->setFont(btnFont);
    m_exitButton = new QPushButton("退出游戏");
    m_exitButton->setFixedSize(120, 45);
    m_exitButton->setFont(btnFont);
    btnLayout->addWidget(m_restartButton);
    btnLayout->addWidget(m_exitButton);

    m_endLayout->addStretch();
    m_endLayout->addWidget(m_endTitleLabel);
    m_endLayout->addSpacing(20);
    m_endLayout->addWidget(m_endMessageLabel);
    m_endLayout->addSpacing(30);
    m_endLayout->addLayout(btnLayout);
    m_endLayout->addStretch();

    m_mainLayout->addWidget(m_endWidget);

    connect(m_restartButton, &QPushButton::clicked, this, &MainWindow::onRestart);
    connect(m_exitButton, &QPushButton::clicked, this, &MainWindow::onExit);
}

void MainWindow::onStartGame() {
    m_game->startGame();

    m_startWidget->hide();
    m_gameWidget->show();
    m_endWidget->hide();

    m_logTextEdit->clear();
    updateHealthDisplay();
    updatePropsDisplay();
    updateBulletDisplay();
    hideBulletVisible();
}

void MainWindow::onShootSelf() {
    enablePlayerControls(false);
    m_game->shootToSelf();
    showBulletVisible();
}

void MainWindow::onShootNPC() {
    enablePlayerControls(false);
    m_game->shootToNPC();
    showBulletVisible();
}

void MainWindow::onUseProp() {
    showPropSelectionDialog();
}

void MainWindow::showPropSelectionDialog() {
    QVector<Prop> props = m_game->getPlayer()->getProps();
    if (props.isEmpty()) {
        QMessageBox::information(this, "道具", "你没有道具！");
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("选择道具");
    dialog.setFixedSize(350, 200);

    QVBoxLayout layout(&dialog);
    QLabel titleLabel("选择要使用的道具：");
    titleLabel.setFont(QFont("Microsoft YaHei", 11));
    layout.addWidget(&titleLabel);

    QListWidget listWidget;
    listWidget.setFont(QFont("Microsoft YaHei", 10));
    for (int i = 0; i < props.size(); ++i) {
        QString itemText = QString("%1 - %2").arg(props[i].getName()).arg(props[i].getDescription());
        listWidget.addItem(itemText);
    }
    layout.addWidget(&listWidget);

    QPushButton confirmBtn("确定");
    confirmBtn.setFixedSize(80, 30);
    confirmBtn.setFont(QFont("Microsoft YaHei", 10));
    layout.addWidget(&confirmBtn, 0, Qt::AlignCenter);

    connect(&confirmBtn, &QPushButton::clicked, [&]() {
        int index = listWidget.currentRow();
        if (index >= 0 && index < props.size()) {
            m_game->playerUseProp(index);
            dialog.accept();
        }
    });

    dialog.exec();
}

void MainWindow::onRestart() {
    m_npcTimer->stop();
    m_game->restartGame();

    m_endWidget->hide();
    m_gameWidget->show();
    m_startWidget->hide();

    m_logTextEdit->clear();
    updateHealthDisplay();
    updatePropsDisplay();
    updateBulletDisplay();
    hideBulletVisible();
}

void MainWindow::onExit() {
    close();
}

void MainWindow::onGameStateChanged(GameState state) {
    switch (state) {
        case GameState::START:
            break;

        case GameState::PLAYER_TURN:
            m_roundLabel->setText(QString("第 %1 轮").arg(m_game->getCurrentRound()));
            m_turnLabel->setText("你的回合");
            enablePlayerControls(true);
            break;

        case GameState::NPC_TURN:
            m_roundLabel->setText(QString("第 %1 轮").arg(m_game->getCurrentRound()));
            m_turnLabel->setText("恶魔的回合");
            enablePlayerControls(false);
            break;

        case GameState::ROUND_WIN:
            break;

        case GameState::ROUND_LOSE:
            m_endTitleLabel->setText("本轮失败");
            m_endTitleLabel->setStyleSheet("color: #FF0000;");
            m_endMessageLabel->setText("你被恶魔射杀了...\n游戏结束！");
            m_gameWidget->hide();
            m_endWidget->show();
            break;

        case GameState::FINAL_WIN:
            m_endTitleLabel->setText("最终胜利！！");
            m_endTitleLabel->setStyleSheet("color: #FFD700;");
            m_endMessageLabel->setText("恭喜你！你连胜了三轮，\n成功击败了恶魔！\n你是真正的赢家！");
            m_gameWidget->hide();
            m_endWidget->show();
            break;

        case GameState::FINAL_LOSE:
            m_endTitleLabel->setText("游戏失败");
            m_endTitleLabel->setStyleSheet("color: #FF0000;");
            m_endMessageLabel->setText("你在某一轮被恶魔击败了...\n游戏结束！");
            m_gameWidget->hide();
            m_endWidget->show();
            break;

        default:
            break;
    }
}

void MainWindow::onHealthChanged(int playerHealth, int npcHealth) {
    Player* player = m_game->getPlayer();
    Player* npc = m_game->getNPC();

    m_playerHealthBar->setRange(0, player->getMaxHealth());
    m_playerHealthBar->setValue(playerHealth);
    m_playerHealthLabel->setText(QString("%1 / %2").arg(playerHealth).arg(player->getMaxHealth()));

    m_npcHealthBar->setRange(0, npc->getMaxHealth());
    m_npcHealthBar->setValue(npcHealth);
    m_npcHealthLabel->setText(QString("%1 / %2").arg(npcHealth).arg(npc->getMaxHealth()));

    if (playerHealth < m_playerHealthBar->value()) {
        m_playerHealthBar->setStyleSheet("QProgressBar::chunk { background-color: #FF4444; }");
        QTimer::singleShot(300, [this]() {
            m_playerHealthBar->setStyleSheet("");
        });
    }

    if (npcHealth < m_npcHealthBar->value()) {
        m_npcHealthBar->setStyleSheet("QProgressBar::chunk { background-color: #FF4444; }");
        QTimer::singleShot(300, [this]() {
            m_npcHealthBar->setStyleSheet("");
        });
    }
}

void MainWindow::onBulletInfoChanged(const QString& info) {
    m_bulletInfoLabel->setText(QString("【子弹】%1").arg(info));
    updateBulletDisplay();
}

void MainWindow::onPropsChanged() {
    updatePropsDisplay();
}

void MainWindow::onMessageChanged(const QString& message) {
    if (!message.isEmpty()) {
        m_logTextEdit->append(message);
    }
}

void MainWindow::onTurnChanged(bool isPlayerTurn) {
    if (isPlayerTurn) {
        m_turnLabel->setText("你的回合");
        enablePlayerControls(true);
    } else {
        m_turnLabel->setText("恶魔的回合");
        enablePlayerControls(false);
    }
}

void MainWindow::npcTurnDelay() {
    m_npcTimer->stop();

    if (m_game->getGameState() == GameState::NPC_TURN) {
        m_game->npcDecideAction();
    } else if (m_game->getGameState() == GameState::PLAYER_TURN) {
        enablePlayerControls(true);
    }
}

void MainWindow::updateHealthDisplay() {
    Player* player = m_game->getPlayer();
    Player* npc = m_game->getNPC();

    m_playerHealthBar->setRange(0, player->getMaxHealth());
    m_playerHealthBar->setValue(player->getHealth());
    m_playerHealthLabel->setText(QString("%1 / %2").arg(player->getHealth()).arg(player->getMaxHealth()));

    m_npcHealthBar->setRange(0, npc->getMaxHealth());
    m_npcHealthBar->setValue(npc->getHealth());
    m_npcHealthLabel->setText(QString("%1 / %2").arg(npc->getHealth()).arg(npc->getMaxHealth()));
}

void MainWindow::updatePropsDisplay() {
    m_propsListWidget->clear();
    QVector<Prop> props = m_game->getPlayer()->getProps();
    for (const Prop& prop : props) {
        m_propsListWidget->addItem(QString("%1: %2").arg(prop.getName()).arg(prop.getDescription()));
    }

    if (m_game->getCurrentRound() >= 2) {
        m_propsGroup->setVisible(true);
    } else {
        m_propsGroup->setVisible(false);
    }
}

void MainWindow::updateBulletDisplay() {
    Gun* gun = m_game->getGun();
    m_bulletInfoLabel->setText(QString("【子弹】%1").arg(gun->getBulletInfo()));
}

void MainWindow::showBulletVisible() {
    if (m_game->isCurrentBulletVisible()) {
        BulletType bullet = m_game->getCurrentBullet();
        QString bulletStr = (bullet == BulletType::LIVE) ? "实弹" : "空包弹";
        m_currentBulletLabel->setText(QString("当前子弹：%1").arg(bulletStr));
        m_currentBulletLabel->setStyleSheet("color: #FF6600; font-weight: bold;");

        QTimer::singleShot(3000, [this]() {
            hideBulletVisible();
        });
    }
}

void MainWindow::hideBulletVisible() {
    m_currentBulletLabel->setText("");
    m_currentBulletLabel->setStyleSheet("");
}

void MainWindow::enablePlayerControls(bool enable) {
    m_shootSelfButton->setEnabled(enable);
    m_shootNPCButton->setEnabled(enable);
    m_usePropButton->setEnabled(enable && m_game->getPlayer()->hasProps());
}

void MainWindow::onNextRound() {
    m_game->nextRound();
}
