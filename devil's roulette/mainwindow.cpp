#include "mainwindow.h"
#include <QFont>
#include <QPalette>
#include <QDebug>
#include <QMovie>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QSequentialAnimationGroup>
#include <QEasingCurve>
#include <QKeyEvent>
#include <QFileInfo>
#include <qmediadevices.h>
#include <qaudiodevice.h>
#include <QSlider>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_game(new Game(this))
    , m_npcTimer(new QTimer(this))
    , m_shootAnimationTimer(new QTimer(this))
    , m_damageFlashTimer(new QTimer(this))
    , m_shootAnimationFrame(0)
    , m_pauseDialog(nullptr)
    , m_currentPropDialog(nullptr)
    , m_backgroundMusic(new QMediaPlayer(this))
    , m_audioOutput(new QAudioOutput(this))
    , m_sfxPlayer(new QMediaPlayer(this))
    , m_sfxAudioOutput(new QAudioOutput(this))
    , m_propMusicPlayer(new QMediaPlayer(this))
    , m_propMusicOutput(new QAudioOutput(this))
    , m_isPropMusicPlaying(false)
{
    setupUI();

    connect(m_game, &Game::gameStateChanged, this, &MainWindow::onGameStateChanged);
    connect(m_game, &Game::healthChanged, this, &MainWindow::onHealthChanged);
    connect(m_game, &Game::bulletInfoChanged, this, &MainWindow::onBulletInfoChanged);
    connect(m_game, &Game::propsChanged, this, &MainWindow::onPropsChanged);
    connect(m_game, &Game::messageChanged, this, &MainWindow::onMessageChanged);
    connect(m_game, &Game::turnChanged, this, &MainWindow::onTurnChanged);
    connect(m_game, &Game::roundStart, this, &MainWindow::showRoundStartScreen);
    connect(m_game, &Game::bulletLoadInfo, this, &MainWindow::showBulletLoadInfo);
    connect(m_game, &Game::propsAcquired, this, &MainWindow::showPropAcquiredScreen);
    connect(m_game, &Game::npcShooting, this, &MainWindow::onNPCShooting);
    connect(m_game, &Game::playerShooting, this, &MainWindow::onPlayerShooting);
    connect(m_game, &Game::propUsed, this, &MainWindow::onPropUsed);

    connect(m_npcTimer, &QTimer::timeout, this, &MainWindow::npcTurnDelay);
    
    connect(m_shootAnimationTimer, &QTimer::timeout, this, &MainWindow::onShootAnimation);
    connect(m_damageFlashTimer, &QTimer::timeout, this, &MainWindow::onDamageFlash);
    
    // 初始化背景音乐 - 使用系统默认音频输出设备
    m_audioOutput->setDevice(QMediaDevices::defaultAudioOutput());
    m_backgroundMusic->setAudioOutput(m_audioOutput);
    m_backgroundMusic->setSource(QUrl("qrc:/music/back_ground.mp3"));
    m_audioOutput->setVolume(0.5f);
    m_backgroundMusic->play();
    
    // 初始化音效播放器 - 使用系统默认音频输出设备
    m_sfxAudioOutput->setDevice(QMediaDevices::defaultAudioOutput());
    m_sfxPlayer->setAudioOutput(m_sfxAudioOutput);
    m_sfxAudioOutput->setVolume(0.7f);
    
    // 初始化道具音乐播放器 - 使用系统默认音频输出设备
    m_propMusicOutput->setDevice(QMediaDevices::defaultAudioOutput());
    m_propMusicPlayer->setAudioOutput(m_propMusicOutput);
    m_propMusicOutput->setVolume(1.0f);
    
    // 连接道具音乐播放结束信号
    connect(m_propMusicPlayer, &QMediaPlayer::playbackStateChanged, this, [this](QMediaPlayer::PlaybackState state) {
        if (state == QMediaPlayer::PlaybackState::StoppedState && m_isPropMusicPlaying) {
            m_isPropMusicPlaying = false;
            m_game->setPropMusicPlaying(false);
            m_messageLabel->clear();  // 清空消息日志
            m_messageLabel->hide();   // 隐藏消息标签（包括黑色背景框）
            enablePlayerControls(true);
        }
    });

    m_startWidget->show();
    m_gameWidget->hide();
    m_endWidget->hide();
}

MainWindow::~MainWindow() {
    delete m_shootAnimationTimer;
    delete m_damageFlashTimer;
    if (m_pauseDialog) {
        delete m_pauseDialog;
    }
    delete m_backgroundMusic;
    delete m_audioOutput;
    delete m_sfxPlayer;
    delete m_sfxAudioOutput;
    delete m_propMusicPlayer;
    delete m_propMusicOutput;
}

void MainWindow::setupUI() {
    setWindowTitle("恶魔轮盘 - Devil's Roulette");
    showFullScreen();

    m_centralWidget = new QWidget(this);
    setCentralWidget(m_centralWidget);
    m_mainLayout = new QVBoxLayout(m_centralWidget);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);

    setupStartScreen();
    setupGameScreen();
    setupEndScreen();
}

void MainWindow::setupStartScreen() {
    m_startWidget = new QWidget();
    m_startLayout = new QVBoxLayout(m_startWidget);
    m_startLayout->setContentsMargins(0, 0, 0, 0);
    m_startLayout->setSpacing(20);

    QPalette palette;
    QPixmap bg(":/images/initial_background.png");
    if (!bg.isNull()) {
        palette.setBrush(QPalette::Window, bg.scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    } else {
        palette.setBrush(QPalette::Window, QColor(15, 15, 30));
    }
    m_startWidget->setPalette(palette);
    m_startWidget->setAutoFillBackground(true);

    int iconSize = qMin(width(), height()) * 0.18;
    QLabel* logoLabel = new QLabel();
    QPixmap gunIcon(":/images/shoutgun.png");
    if (!gunIcon.isNull()) {
        logoLabel->setPixmap(gunIcon.scaled(iconSize, iconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    logoLabel->setAlignment(Qt::AlignCenter);
    logoLabel->setObjectName("logoLabel");

    m_titleLabel = new QLabel("恶魔轮盘");
    m_titleLabel->setAlignment(Qt::AlignCenter);
    int titleFontSize = qMin(width(), height()) * 0.08;
    QFont titleFont("Microsoft YaHei", titleFontSize, QFont::Bold);
    m_titleLabel->setFont(titleFont);
    m_titleLabel->setStyleSheet(R"(
        QLabel {
            color: #FFFFFF; 
            text-shadow: 2px 2px 4px rgba(0,0,0,1), 0 0 20px rgba(255,100,100,0.8), 0 0 40px rgba(220,20,60,0.5);
            animation: pulse 2s ease-in-out infinite;
            font-weight: bold;
        }
        @keyframes pulse {
            0%, 100% { opacity: 1; }
            50% { opacity: 0.8; }
        }
    )");

    QLabel* subtitleLabel = new QLabel("Devil's Roulette");
    subtitleLabel->setAlignment(Qt::AlignCenter);
    int subFontSize = qMin(width(), height()) * 0.025;
    QFont subFont("Arial", subFontSize, QFont::StyleItalic);
    subtitleLabel->setFont(subFont);
    subtitleLabel->setStyleSheet("color: #FFD700; text-shadow: 0 0 15px rgba(255,215,0,0.3);");

    m_startButton = new QPushButton("开始游戏");
    int btnWidth = width() * 0.25;
    int btnHeight = height() * 0.08;
    m_startButton->setFixedSize(btnWidth, btnHeight);
    int btnFontSize = qMin(width(), height()) * 0.028;
    QFont btnFont("Microsoft YaHei", btnFontSize, QFont::Bold);
    m_startButton->setFont(btnFont);
    m_startButton->setStyleSheet(R"(
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #8B0000, stop:1 #4A0000);
            color: white;
            border-radius: 20px;
            border: 3px solid #FFD700;
            font-weight: bold;
            padding: 10px 20px;
            transition: all 0.3s ease;
        }
        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #A52A2A, stop:1 #6B0000);
            border-color: #FFEC8B;
            box-shadow: 0 0 30px rgba(255,215,0,0.6), inset 0 0 20px rgba(255,255,255,0.1);
            transform: scale(1.08);
        }
        QPushButton:pressed {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #6B0000, stop:1 #3A0000);
            transform: scale(0.96);
        }
    )");

    m_rulesButton = new QPushButton("游戏规则");
    m_rulesButton->setFixedSize(btnWidth, btnHeight);
    m_rulesButton->setFont(btnFont);
    m_rulesButton->setStyleSheet(R"(
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #2F4F4F, stop:1 #1A2A2A);
            color: white;
            border-radius: 20px;
            border: 3px solid #87CEEB;
            padding: 10px 20px;
            transition: all 0.3s ease;
        }
        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #3D5C5C, stop:1 #2A3A3A);
            border-color: #B0E0E6;
            box-shadow: 0 0 30px rgba(135,206,235,0.6), inset 0 0 20px rgba(255,255,255,0.1);
            transform: scale(1.08);
        }
        QPushButton:pressed {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #1F3F3F, stop:1 #0A1A1A);
            transform: scale(0.96);
        }
    )");

    m_exitButtonStart = new QPushButton("退出游戏");
    m_exitButtonStart->setFixedSize(btnWidth, btnHeight);
    m_exitButtonStart->setFont(btnFont);
    m_exitButtonStart->setStyleSheet(R"(
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #8B0000, stop:1 #4A0000);
            color: white;
            border-radius: 20px;
            border: 3px solid #DC143C;
            padding: 10px 20px;
            transition: all 0.3s ease;
        }
        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #A52A2A, stop:1 #6B0000);
            border-color: #FF6B6B;
            box-shadow: 0 0 30px rgba(220,20,60,0.6), inset 0 0 20px rgba(255,255,255,0.1);
            transform: scale(1.08);
        }
        QPushButton:pressed {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #6B0000, stop:1 #3A0000);
            transform: scale(0.96);
        }
    )");

    m_volumeButtonStart = new QPushButton("音量设置");
    m_volumeButtonStart->setFixedSize(btnWidth, btnHeight);
    m_volumeButtonStart->setFont(btnFont);
    m_volumeButtonStart->setStyleSheet(R"(
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #2E8B57, stop:1 #1A4A2E);
            color: white;
            border-radius: 20px;
            border: 3px solid #3CB371;
            padding: 10px 20px;
            transition: all 0.3s ease;
        }
        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #3D9C68, stop:1 #2A5A3E);
            border-color: #66CDAA;
            box-shadow: 0 0 30px rgba(60,179,113,0.6), inset 0 0 20px rgba(255,255,255,0.1);
            transform: scale(1.08);
        }
        QPushButton:pressed {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #1E7B47, stop:1 #0A3A1E);
            transform: scale(0.96);
        }
    )");

    // 使用2x2网格布局
    QGridLayout* buttonLayout = new QGridLayout();
    buttonLayout->addWidget(m_startButton, 0, 0);
    buttonLayout->addWidget(m_rulesButton, 0, 1);
    buttonLayout->addWidget(m_volumeButtonStart, 1, 0);
    buttonLayout->addWidget(m_exitButtonStart, 1, 1);
    buttonLayout->setSpacing(25);

    m_startLayout->addStretch();
    m_startLayout->addWidget(logoLabel);
    m_startLayout->addSpacing(25);
    m_startLayout->addWidget(m_titleLabel);
    m_startLayout->addWidget(subtitleLabel);
    m_startLayout->addSpacing(80);
    m_startLayout->addLayout(buttonLayout);
    m_startLayout->addStretch();

    m_mainLayout->addWidget(m_startWidget);

    connect(m_startButton, &QPushButton::clicked, this, &MainWindow::onStartGame);
    connect(m_rulesButton, &QPushButton::clicked, this, &MainWindow::showRulesDialog);
    connect(m_volumeButtonStart, &QPushButton::clicked, this, &MainWindow::showVolumeSettings);
    connect(m_exitButtonStart, &QPushButton::clicked, this, &MainWindow::onExit);

    QPropertyAnimation* logoAnim = new QPropertyAnimation(logoLabel, "geometry");
    logoAnim->setDuration(2000);
    logoAnim->setStartValue(QRect(350, -120, 120, 120));
    logoAnim->setEndValue(QRect(350, 80, 120, 120));
    logoAnim->setEasingCurve(QEasingCurve::OutBounce);
    logoAnim->start();

    QPropertyAnimation* titleAnim = new QPropertyAnimation(m_titleLabel, "opacity");
    titleAnim->setDuration(1500);
    titleAnim->setStartValue(0);
    titleAnim->setEndValue(1);
    QTimer::singleShot(500, this, [=]() { titleAnim->start(); });

    QGraphicsOpacityEffect* btnEffect = new QGraphicsOpacityEffect(m_startButton);
    m_startButton->setGraphicsEffect(btnEffect);
    QPropertyAnimation* btnAnim = new QPropertyAnimation(btnEffect, "opacity");
    btnAnim->setDuration(500);
    btnAnim->setStartValue(0);
    btnAnim->setEndValue(1);
    QTimer::singleShot(800, this, [=]() { btnAnim->start(); });
    
    QGraphicsOpacityEffect* rulesBtnEffect = new QGraphicsOpacityEffect(m_rulesButton);
    m_rulesButton->setGraphicsEffect(rulesBtnEffect);
    QPropertyAnimation* rulesBtnAnim = new QPropertyAnimation(rulesBtnEffect, "opacity");
    rulesBtnAnim->setDuration(500);
    rulesBtnAnim->setStartValue(0);
    rulesBtnAnim->setEndValue(1);
    QTimer::singleShot(900, this, [=]() { rulesBtnAnim->start(); });
}

void MainWindow::showRulesDialog() {
    QDialog* rulesDialog = new QDialog(this);
    rulesDialog->setWindowTitle("游戏规则");
    rulesDialog->setFixedSize(450, 400);

    QVBoxLayout* layout = new QVBoxLayout(rulesDialog);

    QLabel* titleLabel = new QLabel("【游戏规则】");
    titleLabel->setAlignment(Qt::AlignCenter);
    QFont titleFont("Microsoft YaHei", 16, QFont::Bold);
    titleLabel->setFont(titleFont);

    QLabel* rulesLabel = new QLabel(
        "<p style='margin: 10px;'>1. 你与恶魔进行俄罗斯轮盘赌对决</p>"
        "<p style='margin: 10px;'>2. 轮流开枪，可以向自己或对方射击</p>"
        "<p style='margin: 10px;'>3. 实弹造成伤害，空包弹不造成伤害</p>"
        "<p style='margin: 10px;'>4. 射出空包弹换被射击者开枪，射出实弹后换对方开枪</p>"
        "<p style='margin: 10px;'>5. 先将对方血量降至0者获胜</p>"
        "<p style='margin: 10px;'>6. 必须连胜三轮才能最终胜利</p>"
        "<p style='margin: 15px 10px 10px; font-weight: bold;'>【道具说明】（第2-3轮可用）</p>"
        "<p style='margin: 10px;'>🔗 手铐: 保持当前开枪者</p>"
        "<p style='margin: 10px;'>🔍 放大镜: 查看当前子弹</p>"
        "<p style='margin: 10px;'>🪚 手锯: 实弹伤害+1</p>"
        "<p style='margin: 10px;'>🚬 香烟: 恢复1点血</p>"
        "<p style='margin: 10px;'>🍺 啤酒: 退出当前子弹</p>"
    );
    rulesLabel->setWordWrap(true);
    QFont rulesFont("Microsoft YaHei", 12);
    rulesLabel->setFont(rulesFont);

    QPushButton* closeButton = new QPushButton("关闭");
    closeButton->setFixedSize(100, 40);
    closeButton->setFont(QFont("Microsoft YaHei", 12));
    connect(closeButton, &QPushButton::clicked, rulesDialog, &QDialog::close);

    layout->addWidget(titleLabel);
    layout->addWidget(rulesLabel);
    layout->addWidget(closeButton, 0, Qt::AlignCenter);

    rulesDialog->exec();
}

void MainWindow::setupGameScreen() {
    m_gameWidget = new QWidget();
    m_gameLayout = new QVBoxLayout(m_gameWidget);
    m_gameLayout->setContentsMargins(0, 0, 0, 0);
    m_gameLayout->setSpacing(5);

    QPalette palette;
    QPixmap bg(":/images/game_background.png");
    if (!bg.isNull()) {
        palette.setBrush(QPalette::Window, bg.scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    } else {
        palette.setBrush(QPalette::Window, QColor(20, 20, 40));
    }
    m_gameWidget->setPalette(palette);
    m_gameWidget->setAutoFillBackground(true);

    int iconSize = qMin(width(), height()) * 0.18;
    int heartSize = qMin(width(), height()) * 0.15;
    int btnWidth = width() * 0.12;
    int btnHeight = height() * 0.05;

    QHBoxLayout* topLayout = new QHBoxLayout();
    topLayout->setContentsMargins(20, 15, 20, 0);

    m_roundLabel = new QLabel("第 1 轮");
    int roundFontSize = qMin(width(), height()) * 0.03;
    QFont roundFont("Microsoft YaHei", roundFontSize, QFont::Bold);
    m_roundLabel->setFont(roundFont);
    m_roundLabel->setStyleSheet("color: #FFD700; text-shadow: 2px 2px 4px rgba(0,0,0,0.8);");

    m_turnLabel = new QLabel("你的回合");
    int turnFontSize = qMin(width(), height()) * 0.025;
    QFont turnFont("Microsoft YaHei", turnFontSize, QFont::Bold);
    m_turnLabel->setFont(turnFont);
    m_turnLabel->setStyleSheet("color: #87CEEB; text-shadow: 1px 1px 3px rgba(0,0,0,0.8);");

    topLayout->addWidget(m_roundLabel);
    topLayout->addStretch();
    topLayout->addWidget(m_turnLabel);

    m_messageLabel = new QLabel("");
    int msgFontSize = qMin(width(), height()) * 0.02;
    QFont msgFont("Microsoft YaHei", msgFontSize);
    m_messageLabel->setFont(msgFont);
    m_messageLabel->setStyleSheet("color: #FFFFFF; background-color: rgba(0,0,0,150); padding: 5px 10px; border-radius: 5px;");
    m_messageLabel->setAlignment(Qt::AlignCenter);
    m_messageLabel->setFixedHeight(msgFontSize * 2 + 20);

    m_gameLayout->addLayout(topLayout);
    m_gameLayout->addWidget(m_messageLabel, 0, Qt::AlignHCenter);

    QWidget* npcArea = new QWidget();
    npcArea->setStyleSheet("background: transparent;");
    QHBoxLayout* npcAreaLayout = new QHBoxLayout(npcArea);
    npcAreaLayout->setContentsMargins(30, 20, 0, 0);
    npcAreaLayout->setSpacing(15);

    m_npcAvatar = new QLabel();
    QPixmap devilIcon(":/images/devil_avatar.png");
    if (!devilIcon.isNull()) {
        m_npcAvatar->setPixmap(devilIcon.scaled(iconSize, iconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        m_npcAvatar->setStyleSheet("background-color: #DC143C; border-radius: 10px;");
        m_npcAvatar->setFixedSize(iconSize, iconSize);
    }
    m_npcAvatar->setObjectName("npcAvatar");

    QWidget* npcInfoWidget = new QWidget();
    npcInfoWidget->setStyleSheet("background: transparent;");
    QVBoxLayout* npcInfoLayout = new QVBoxLayout(npcInfoWidget);
    npcInfoLayout->setContentsMargins(0, 0, 0, 0);
    npcInfoLayout->setSpacing(5);

    m_npcNameLabel = new QLabel("恶魔");
    m_npcNameLabel->setStyleSheet(QString("color: #DC143C; font-weight: bold; font-size: %1px; text-shadow: 1px 1px 2px rgba(0,0,0,0.8);").arg(turnFontSize));

    QHBoxLayout* npcHeartsLayout = new QHBoxLayout();
    npcHeartsLayout->setSpacing(3);
    m_npcHearts.clear();

    QPixmap healthIcon(":/images/health.png");
    for (int i = 0; i < 6; ++i) {
        QLabel* heart = new QLabel();
        heart->setFixedSize(heartSize, heartSize);
        heart->setStyleSheet("background: transparent;");
        if (!healthIcon.isNull()) {
            heart->setPixmap(healthIcon.scaled(heartSize, heartSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        } else {
            heart->setText("♥");
            heart->setStyleSheet(QString("color: #DC143C; font-size: %1px; background: transparent;").arg(heartSize * 0.8));
        }
        heart->setObjectName(QString("npcHeart_%1").arg(i));
        heart->setVisible(false);
        m_npcHearts.append(heart);
        npcHeartsLayout->addWidget(heart);
    }
    npcInfoLayout->addWidget(m_npcNameLabel);
    npcInfoLayout->addLayout(npcHeartsLayout);

    npcAreaLayout->addWidget(m_npcAvatar);
    npcAreaLayout->addWidget(npcInfoWidget);

    QPixmap gunPic(":/images/shoutgun.png");
    int gunWidth = iconSize * 2;
    int gunHeight = iconSize * 0.8;
    
    // 创建正方形标签以避免旋转时图片变形
    int gunSize = qMax(gunWidth, gunHeight);
    m_gunLabel = new QLabel();
    if (!gunPic.isNull()) {
        m_originalGunPixmap = gunPic.scaled(gunWidth, gunHeight, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        m_gunLabel->setPixmap(m_originalGunPixmap);
    }
    // 设置正方形固定大小，防止旋转时图片变形
    m_gunLabel->setFixedSize(gunSize, gunSize);
    m_gunLabel->setAlignment(Qt::AlignCenter);
    m_gunLabel->setObjectName("gunLabel");
    m_gunLabel->setStyleSheet("background: transparent;");

    QPixmap firePic(":/images/fire.png");
    int fireWidth = iconSize * 0.8;
    int fireHeight = iconSize * 0.5;
    m_fireLabel = new QLabel();
    if (!firePic.isNull()) {
        m_fireLabel->setPixmap(firePic.scaled(fireWidth, fireHeight, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    m_fireLabel->setAlignment(Qt::AlignCenter);
    m_fireLabel->setVisible(false);
    m_fireLabel->setObjectName("fireLabel");
    m_fireLabel->setStyleSheet("background: transparent;");

    QWidget* playerArea = new QWidget();
    playerArea->setStyleSheet("background: transparent;");
    QHBoxLayout* playerAreaLayout = new QHBoxLayout(playerArea);
    playerAreaLayout->setContentsMargins(0, 0, 30, 20);
    playerAreaLayout->setSpacing(15);

    QWidget* playerInfoWidget = new QWidget();
    playerInfoWidget->setStyleSheet("background: transparent;");
    QVBoxLayout* playerInfoLayout = new QVBoxLayout(playerInfoWidget);
    playerInfoLayout->setContentsMargins(0, 0, 0, 0);
    playerInfoLayout->setSpacing(5);

    m_playerNameLabel = new QLabel("你");
    m_playerNameLabel->setAlignment(Qt::AlignRight);
    m_playerNameLabel->setStyleSheet(QString("color: #87CEEB; font-weight: bold; font-size: %1px; text-shadow: 1px 1px 2px rgba(0,0,0,0.8);").arg(turnFontSize));

    QHBoxLayout* playerHeartsLayout = new QHBoxLayout();
    playerHeartsLayout->setSpacing(3);
    m_playerHearts.clear();

    for (int i = 0; i < 6; ++i) {
        QLabel* heart = new QLabel();
        heart->setFixedSize(heartSize, heartSize);
        heart->setStyleSheet("background: transparent;");
        if (!healthIcon.isNull()) {
            heart->setPixmap(healthIcon.scaled(heartSize, heartSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        } else {
            heart->setText("♥");
            heart->setStyleSheet(QString("color: #87CEEB; font-size: %1px; background: transparent;").arg(heartSize * 0.8));
        }
        heart->setAlignment(Qt::AlignRight);
        heart->setObjectName(QString("playerHeart_%1").arg(i));
        heart->setVisible(false);
        m_playerHearts.append(heart);
        playerHeartsLayout->addWidget(heart);
    }
    playerInfoLayout->addWidget(m_playerNameLabel);
    playerInfoLayout->addLayout(playerHeartsLayout);

    m_playerAvatar = new QLabel();
    QPixmap playerIcon(":/images/player_avatar.png");
    if (!playerIcon.isNull()) {
        m_playerAvatar->setPixmap(playerIcon.scaled(iconSize, iconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        m_playerAvatar->setStyleSheet("background-color: #4A90D9; border-radius: 10px;");
        m_playerAvatar->setFixedSize(iconSize, iconSize);
    }
    m_playerAvatar->setObjectName("playerAvatar");

    playerAreaLayout->addWidget(playerInfoWidget);
    playerAreaLayout->addWidget(m_playerAvatar);

    QHBoxLayout* centerLayout = new QHBoxLayout();
    centerLayout->setContentsMargins(50, 0, 50, 0);
    centerLayout->addWidget(m_gunLabel, 0, Qt::AlignVCenter);
    centerLayout->addWidget(m_fireLabel, 0, Qt::AlignVCenter);

    QWidget* actionWidget = new QWidget();
    actionWidget->setStyleSheet("background: rgba(0,0,0,0.6); border-radius: 12px;");
    QHBoxLayout* actionLayout = new QHBoxLayout(actionWidget);
    actionLayout->setContentsMargins(15, 10, 15, 10);
    actionLayout->setSpacing(15);

    int actionBtnFontSize = qMin(width(), height()) * 0.018;
    QFont actionBtnFont("Microsoft YaHei", actionBtnFontSize, QFont::Bold);

    m_shootSelfButton = new QPushButton("向自己射击");
    m_shootSelfButton->setFixedSize(btnWidth, btnHeight);
    m_shootSelfButton->setFont(actionBtnFont);
    m_shootSelfButton->setStyleSheet(R"(
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #DC143C, stop:1 #8B0000);
            color: white;
            border-radius: 8px;
            border: 2px solid #FF6B6B;
        }
        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #FF4444, stop:1 #A52A2A);
            box-shadow: 0 0 10px rgba(220,20,60,0.5);
        }
        QPushButton:disabled {
            background: #333;
            border-color: #555;
            color: #666;
        }
    )");

    m_shootNPCButton = new QPushButton("向恶魔射击");
    m_shootNPCButton->setFixedSize(btnWidth, btnHeight);
    m_shootNPCButton->setFont(actionBtnFont);
    m_shootNPCButton->setStyleSheet(R"(
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #2E8B57, stop:1 #1A5C3A);
            color: white;
            border-radius: 8px;
            border: 2px solid #3CB371;
        }
        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #3CB371, stop:1 #2E8B57);
            box-shadow: 0 0 10px rgba(46,139,87,0.5);
        }
        QPushButton:disabled {
            background: #333;
            border-color: #555;
            color: #666;
        }
    )");

    m_usePropButton = new QPushButton("使用道具");
    m_usePropButton->setFixedSize(btnWidth, btnHeight);
    m_usePropButton->setFont(actionBtnFont);
    m_usePropButton->setStyleSheet(R"(
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #4A4A4A, stop:1 #2A2A2A);
            color: white;
            border-radius: 8px;
            border: 2px solid #87CEEB;
        }
        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #5A5A5A, stop:1 #3A3A3A);
            box-shadow: 0 0 10px rgba(135,206,235,0.5);
        }
        QPushButton:disabled {
            background: #333;
            border-color: #555;
            color: #666;
        }
    )");

    actionLayout->addWidget(m_shootSelfButton);
    actionLayout->addWidget(m_shootNPCButton);
    actionLayout->addWidget(m_usePropButton);

    m_actionGroup = actionWidget;

    m_gameLayout->addLayout(topLayout);
    m_gameLayout->addWidget(npcArea, 0, Qt::AlignTop | Qt::AlignLeft);
    m_gameLayout->addStretch();
    m_gameLayout->addLayout(centerLayout, 0);
    m_gameLayout->addStretch();
    m_gameLayout->addWidget(playerArea, 0, Qt::AlignBottom | Qt::AlignRight);
    m_gameLayout->addWidget(m_actionGroup, 0, Qt::AlignCenter);

    m_mainLayout->addWidget(m_gameWidget);

    connect(m_shootSelfButton, &QPushButton::clicked, this, &MainWindow::onShootSelf);
    connect(m_shootNPCButton, &QPushButton::clicked, this, &MainWindow::onShootNPC);
    connect(m_usePropButton, &QPushButton::clicked, this, &MainWindow::onUseProp);
}

void MainWindow::setupEndScreen() {
    m_endWidget = new QWidget();
    m_endLayout = new QVBoxLayout(m_endWidget);
    m_endLayout->setContentsMargins(0, 0, 0, 0);

    QPalette palette;
    QPixmap bg(":/images/initial_background.png");
    if (!bg.isNull()) {
        palette.setBrush(QPalette::Window, bg.scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    } else {
        palette.setBrush(QPalette::Window, QColor(15, 15, 30));
    }
    m_endWidget->setPalette(palette);
    m_endWidget->setAutoFillBackground(true);

    m_endIconLabel = new QLabel();
    m_endIconLabel->setAlignment(Qt::AlignCenter);
    m_endIconLabel->setObjectName("endIconLabel");

    m_endTitleLabel = new QLabel("");
    m_endTitleLabel->setAlignment(Qt::AlignCenter);
    int endTitleFontSize = qMin(width(), height()) * 0.07;
    QFont titleFont("Microsoft YaHei", endTitleFontSize, QFont::Bold);
    m_endTitleLabel->setFont(titleFont);

    m_endMessageLabel = new QLabel("");
    m_endMessageLabel->setAlignment(Qt::AlignCenter);
    m_endMessageLabel->setWordWrap(true);
    int msgFontSize = qMin(width(), height()) * 0.025;
    QFont msgFont("Microsoft YaHei", msgFontSize);
    m_endMessageLabel->setFont(msgFont);
    m_endMessageLabel->setStyleSheet("color: #E0E0E0;");

    QHBoxLayout* btnLayout = new QHBoxLayout();
    m_restartButton = new QPushButton("重新开始");
    int endBtnWidth = width() * 0.22;
    int endBtnHeight = height() * 0.08;
    m_restartButton->setFixedSize(endBtnWidth, endBtnHeight);
    int endBtnFontSize = qMin(width(), height()) * 0.028;
    QFont btnFont("Microsoft YaHei", endBtnFontSize, QFont::Bold);
    m_restartButton->setFont(btnFont);
    m_restartButton->setStyleSheet(R"(
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #2E8B57, stop:1 #1A5C3A);
            color: white;
            border-radius: 15px;
            border: 3px solid #3CB371;
            padding: 10px;
            transition: all 0.3s ease;
        }
        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #3CB371, stop:1 #2E8B57);
            box-shadow: 0 0 25px rgba(46,139,87,0.7);
            transform: scale(1.08);
        }
        QPushButton:pressed {
            transform: scale(0.96);
        }
    )");
    
    m_exitButton = new QPushButton("退出游戏");
    m_exitButton->setFixedSize(endBtnWidth, endBtnHeight);
    m_exitButton->setFont(btnFont);
    m_exitButton->setStyleSheet(R"(
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #8B0000, stop:1 #4A0000);
            color: white;
            border-radius: 15px;
            border: 3px solid #DC143C;
            padding: 10px;
            transition: all 0.3s ease;
        }
        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #A52A2A, stop:1 #8B0000);
            box-shadow: 0 0 25px rgba(220,20,60,0.7);
            transform: scale(1.08);
        }
        QPushButton:pressed {
            transform: scale(0.96);
        }
    )");
    
    btnLayout->addStretch();
    btnLayout->addWidget(m_restartButton);
    btnLayout->addSpacing(50);
    btnLayout->addWidget(m_exitButton);
    btnLayout->addStretch();

    m_endLayout->addStretch();
    m_endLayout->addWidget(m_endIconLabel);
    m_endLayout->addWidget(m_endTitleLabel);
    m_endLayout->addSpacing(25);
    m_endLayout->addWidget(m_endMessageLabel);
    m_endLayout->addSpacing(40);
    m_endLayout->addLayout(btnLayout);
    m_endLayout->addStretch();

    m_mainLayout->addWidget(m_endWidget);

    connect(m_restartButton, &QPushButton::clicked, this, &MainWindow::onRestart);
    connect(m_exitButton, &QPushButton::clicked, this, &MainWindow::onExit);
}

void MainWindow::onStartGame() {
    // 停止背景音乐
    m_backgroundMusic->stop();
    
    m_startWidget->hide();
    m_gameWidget->show();
    m_endWidget->hide();

    m_game->startGame();
    
    updateHealthDisplay();
}

void MainWindow::onShootSelf() {
    enablePlayerControls(false);
    m_game->shootToSelf();
}

void MainWindow::onShootNPC() {
    enablePlayerControls(false);
    m_game->shootToNPC();
}

void MainWindow::onPlayerShooting(bool shootSelf, bool isLiveBullet) {
    qDebug() << "onPlayerShooting called: shootSelf=" << shootSelf << "isLiveBullet=" << isLiveBullet;
    
    if (m_originalGunPixmap.isNull()) {
        qDebug() << "Error: m_originalGunPixmap is null in onPlayerShooting";
        return;
    }
    
    // 播放开枪音效（与动画同步）
    m_sfxPlayer->stop();
    if (isLiveBullet) {
        m_sfxPlayer->setSource(QUrl("qrc:/music/fire.wav"));
    } else {
        m_sfxPlayer->setSource(QUrl("qrc:/music/none.wav"));
    }
    m_sfxPlayer->play();
    
    QTransform transform;
    if (shootSelf) {
        // 玩家向自己开枪（对玩家开枪），顺时针旋转45度
        transform.rotate(45);
    } else {
        // 玩家向恶魔开枪（对恶魔开枪），逆时针旋转135度
        transform.rotate(-135);
    }
    
    // 显示旋转后的枪支
    QPixmap rotatedGun = m_originalGunPixmap.transformed(transform, Qt::SmoothTransformation);
    QPixmap squareGun(m_gunLabel->size());
    squareGun.fill(Qt::transparent);
    QPainter painter(&squareGun);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    int x = (squareGun.width() - rotatedGun.width()) / 2;
    int y = (squareGun.height() - rotatedGun.height()) / 2;
    painter.drawPixmap(x, y, rotatedGun);
    m_gunLabel->setPixmap(squareGun);
    
    // 实弹显示火焰效果
    if (isLiveBullet) {
        QTimer::singleShot(200, this, [this, transform]() {
            QPixmap firePic(":/images/fire.png");
            QPixmap scaledFire = firePic.scaled(m_originalGunPixmap.size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
            QPixmap rotatedFire = scaledFire.transformed(transform, Qt::SmoothTransformation);
            
            QPixmap squareFire(m_gunLabel->size());
            squareFire.fill(Qt::transparent);
            QPainter firePainter(&squareFire);
            firePainter.setRenderHint(QPainter::SmoothPixmapTransform);
            int fx = (squareFire.width() - rotatedFire.width()) / 2;
            int fy = (squareFire.height() - rotatedFire.height()) / 2;
            firePainter.drawPixmap(fx, fy, rotatedFire);
            m_gunLabel->setPixmap(squareFire);
        });
    }
    
    // 600ms 后恢复原始状态
    QTimer::singleShot(600, this, [this]() {
        QPixmap squareOriginal(m_gunLabel->size());
        squareOriginal.fill(Qt::transparent);
        QPainter originalPainter(&squareOriginal);
        originalPainter.setRenderHint(QPainter::SmoothPixmapTransform);
        int ox = (squareOriginal.width() - m_originalGunPixmap.width()) / 2;
        int oy = (squareOriginal.height() - m_originalGunPixmap.height()) / 2;
        originalPainter.drawPixmap(ox, oy, m_originalGunPixmap);
        m_gunLabel->setPixmap(squareOriginal);
    });
}

void MainWindow::onNPCShooting(bool shootSelf, bool isLiveBullet) {
    qDebug() << "onNPCShooting called: shootSelf=" << shootSelf << "isLiveBullet=" << isLiveBullet;
    
    if (m_originalGunPixmap.isNull()) {
        qDebug() << "Error: m_originalGunPixmap is null in onNPCShooting";
        return;
    }
    
    if (!m_gunLabel) {
        qDebug() << "Error: m_gunLabel is null in onNPCShooting";
        return;
    }
    
    // 播放开枪音效（与动画同步）
    m_sfxPlayer->stop();
    if (isLiveBullet) {
        m_sfxPlayer->setSource(QUrl("qrc:/music/fire.wav"));
    } else {
        m_sfxPlayer->setSource(QUrl("qrc:/music/none.wav"));
    }
    m_sfxPlayer->play();
    
    QTransform transform;
    if (shootSelf) {
        // 恶魔向自己开枪（对恶魔开枪），逆时针旋转135度
        transform.rotate(-135);
    } else {
        // 恶魔向玩家开枪（对玩家开枪），顺时针旋转45度
        transform.rotate(45);
    }
    
    // 创建旋转后的图片，保持原始宽高比
    QPixmap rotatedGun = m_originalGunPixmap.transformed(transform, Qt::SmoothTransformation);
    
    // 在正方形画布上居中显示旋转后的图片
    QPixmap squareGun(m_gunLabel->size());
    squareGun.fill(Qt::transparent);
    QPainter painter(&squareGun);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    int x = (squareGun.width() - rotatedGun.width()) / 2;
    int y = (squareGun.height() - rotatedGun.height()) / 2;
    painter.drawPixmap(x, y, rotatedGun);
    m_gunLabel->setPixmap(squareGun);
    
    // 延迟显示火焰效果（模拟射击延迟）
    QTimer::singleShot(200, this, [this, transform, isLiveBullet]() {
        if (isLiveBullet) {
            // 实弹：将枪替换为 fire 图片
            QPixmap firePic(":/images/fire.png");
            QPixmap scaledFire = firePic.scaled(m_originalGunPixmap.size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
            QPixmap rotatedFire = scaledFire.transformed(transform, Qt::SmoothTransformation);
            
            QPixmap squareFire(m_gunLabel->size());
            squareFire.fill(Qt::transparent);
            QPainter firePainter(&squareFire);
            firePainter.setRenderHint(QPainter::SmoothPixmapTransform);
            int fx = (squareFire.width() - rotatedFire.width()) / 2;
            int fy = (squareFire.height() - rotatedFire.height()) / 2;
            firePainter.drawPixmap(fx, fy, rotatedFire);
            m_gunLabel->setPixmap(squareFire);
        }
    });
    
    // 600ms 后恢复枪支原始状态
    QTimer::singleShot(600, this, [this]() {
        QPixmap squareOriginal(m_gunLabel->size());
        squareOriginal.fill(Qt::transparent);
        QPainter originalPainter(&squareOriginal);
        originalPainter.setRenderHint(QPainter::SmoothPixmapTransform);
        int ox = (squareOriginal.width() - m_originalGunPixmap.width()) / 2;
        int oy = (squareOriginal.height() - m_originalGunPixmap.height()) / 2;
        originalPainter.drawPixmap(ox, oy, m_originalGunPixmap);
        m_gunLabel->setPixmap(squareOriginal);
    });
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

    m_currentDialogProps = props;
    m_currentPropDialog = new QDialog(this);
    m_currentPropDialog->setWindowTitle("选择道具");
    m_currentPropDialog->setFixedSize(360, 400);
    m_currentPropDialog->setModal(true);

    QVBoxLayout* mainLayout = new QVBoxLayout(m_currentPropDialog);
    mainLayout->setSpacing(10);

    QLabel* titleLabel = new QLabel("点击道具使用：");
    titleLabel->setFont(QFont("Microsoft YaHei", 12, QFont::Bold));
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("color: #BA55D3;");
    mainLayout->addWidget(titleLabel);

    // 添加滚动区域
    QScrollArea* scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setStyleSheet("QScrollArea { border: 1px solid #BA55D3; border-radius: 5px; }"
                              "QScrollBar:vertical { width: 15px; background: rgba(0,0,0,0.3); border-radius: 7px; }"
                              "QScrollBar::handle:vertical { background: #BA55D3; border-radius: 7px; min-height: 30px; }"
                              "QScrollBar::add-line:vertical { height: 0px; }"
                              "QScrollBar::sub-line:vertical { height: 0px; }");

    QWidget* scrollWidget = new QWidget();
    QGridLayout* propGrid = new QGridLayout(scrollWidget);
    propGrid->setSpacing(15);
    propGrid->setContentsMargins(10, 10, 10, 10);

    int propSize = 70;

    for (int i = 0; i < props.size(); ++i) {
        QVBoxLayout* propLayout = new QVBoxLayout();
        propLayout->setSpacing(5);

        QLabel* propImg = new QLabel();
        propImg->setObjectName(QString("prop_%1").arg(i));
        QString imageName = props[i].getImageName();
        QString iconPath = QString(":/images/%1.png").arg(imageName);
        QPixmap propIcon(iconPath);
        if (!propIcon.isNull()) {
            propImg->setPixmap(propIcon.scaled(propSize, propSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        } else {
            propImg->setText(props[i].getName());
            propImg->setStyleSheet("color: white; background: rgba(0,0,0,0.5); padding: 10px; border-radius: 8px;");
            propImg->setAlignment(Qt::AlignCenter);
        }
        propImg->setCursor(Qt::PointingHandCursor);
        propImg->installEventFilter(this);

        propLayout->addWidget(propImg);

        int row = i / 2;
        int col = i % 2;
        propGrid->addLayout(propLayout, row, col);
    }

    scrollArea->setWidget(scrollWidget);
    mainLayout->addWidget(scrollArea);

    m_currentPropDialog->show();
}

void MainWindow::onRestart() {
    m_npcTimer->stop();

    m_endWidget->hide();
    m_gameWidget->show();
    m_startWidget->hide();

    m_game->restartGame();

    updateHealthDisplay();
}

void MainWindow::onExit() {
    close();
}

void MainWindow::onGameStateChanged(GameState state) {
    switch (state) {
        case GameState::START:
            break;

        case GameState::PLAYER_TURN: {
            m_roundLabel->setText(QString("第 %1 轮").arg(m_game->getCurrentRound()));
            m_turnLabel->setText("你的回合");
            enablePlayerControls(true);
            break;
        }

        case GameState::NPC_TURN: {
            m_roundLabel->setText(QString("第 %1 轮").arg(m_game->getCurrentRound()));
            m_turnLabel->setText("恶魔的回合");
            enablePlayerControls(false);
            break;
        }

        case GameState::ROUND_WIN: {
            // 延迟显示下一轮界面，让射击动画播放完成
            QTimer::singleShot(600, this, [this]() {
                onNextRound();
            });
            break;
        }

        case GameState::ROUND_LOSE: {
            // 延迟显示结束界面，让射击动画播放完成
            QTimer::singleShot(600, this, [this]() {
                QPixmap loseIcon(":/images/devil_avatar.png");
                if (!loseIcon.isNull()) {
                    m_endIconLabel->setPixmap(loseIcon.scaled(120, 120, Qt::KeepAspectRatio, Qt::SmoothTransformation));
                }
                m_endTitleLabel->setText("本轮失败");
                m_endTitleLabel->setStyleSheet("color: #FF0000; text-shadow: 0 0 30px rgba(255,0,0,0.5); animation: shake 0.5s ease-in-out;");
                m_endMessageLabel->setText("你被恶魔射杀了...\n游戏结束！");
                m_gameWidget->hide();
                m_endWidget->show();
                
                QPropertyAnimation* loseAnim = new QPropertyAnimation(m_endTitleLabel, "scale");
                loseAnim->setDuration(500);
                loseAnim->setStartValue(0.5);
                loseAnim->setEndValue(1);
                loseAnim->setEasingCurve(QEasingCurve::OutElastic);
                loseAnim->start();
            });
            break;
            }

        case GameState::FINAL_WIN: {
            // 延迟显示胜利界面，让射击动画播放完成
            QTimer::singleShot(600, this, [this]() {
                // 播放胜利音效
                m_sfxPlayer->stop();
                m_sfxPlayer->setSource(QUrl("qrc:/music/win.mp3"));
                m_sfxPlayer->play();
                
                // 设置更大的玩家头像，居中显示
                QPixmap winIcon(":/images/player_avatar.png");
                int iconSize = qMin(width(), height()) * 0.25;
                if (!winIcon.isNull()) {
                    m_endIconLabel->setPixmap(winIcon.scaled(iconSize, iconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
                }
                m_endTitleLabel->setText("最终胜利！！");
                m_endTitleLabel->setStyleSheet("color: #FFD700; text-shadow: 0 0 30px rgba(255,215,0,0.6); animation: pulse 1s ease-in-out infinite;");
                m_endMessageLabel->setText("恭喜你！你连胜了三轮，\n成功击败了恶魔！\n你是真正的赢家！");
                m_gameWidget->hide();
                m_endWidget->show();
                
                QPropertyAnimation* winAnim = new QPropertyAnimation(m_endTitleLabel, "scale");
                winAnim->setDuration(800);
                winAnim->setStartValue(0.5);
                winAnim->setEndValue(1);
                winAnim->setEasingCurve(QEasingCurve::OutElastic);
                winAnim->start();
                
                // 头像弹跳动画
                QPropertyAnimation* iconBounce = new QPropertyAnimation(m_endIconLabel, "geometry");
                iconBounce->setDuration(1000);
                int centerX = (width() - iconSize) / 2;
                iconBounce->setStartValue(QRect(centerX, height() * 0.15, iconSize, iconSize));
                iconBounce->setEndValue(QRect(centerX, height() * 0.1, iconSize, iconSize));
                iconBounce->setEasingCurve(QEasingCurve::OutBounce);
                iconBounce->start();
            });
            break;
            }

        case GameState::FINAL_LOSE: {
            // 延迟显示失败界面，让射击动画播放完成
            QTimer::singleShot(600, this, [this]() {
                // 播放失败音效
                m_sfxPlayer->stop();
                m_sfxPlayer->setSource(QUrl("qrc:/music/lose.mp3"));
                m_sfxPlayer->play();
                
                QPixmap finalLoseIcon(":/images/devil_avatar.png");
                if (!finalLoseIcon.isNull()) {
                    m_endIconLabel->setPixmap(finalLoseIcon.scaled(120, 120, Qt::KeepAspectRatio, Qt::SmoothTransformation));
                }
                m_endTitleLabel->setText("游戏失败");
                m_endTitleLabel->setStyleSheet("color: #FF0000; text-shadow: 0 0 30px rgba(255,0,0,0.5);");
                m_endMessageLabel->setText("你在某一轮被恶魔击败了...\n游戏结束！");
                m_gameWidget->hide();
                m_endWidget->show();
            });
            break;
            }

        default:
            break;
    }
}

void MainWindow::onHealthChanged(int playerHealth, int npcHealth) {
    Q_UNUSED(playerHealth);
    Q_UNUSED(npcHealth);
    updateHealthDisplay();
}

void MainWindow::onBulletInfoChanged(const QString& info) {
    Q_UNUSED(info);
}

void MainWindow::onPropsChanged() {
    if (m_game->getGameState() == GameState::PLAYER_TURN) {
        m_usePropButton->setEnabled(m_game->getPlayer()->hasProps());
    }
}

void MainWindow::onMessageChanged(const QString& message) {
    if (message.contains("使用了")) {
        m_messageLabel->setText(message);
        m_messageLabel->setStyleSheet("color: #FFFFFF; background-color: rgba(0,0,0,180); padding: 8px 15px; border-radius: 8px;");
        m_messageLabel->show();  // 显示消息标签（包括黑色背景框）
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
    int playerMaxHealth = player->getMaxHealth();
    int npcMaxHealth = npc->getMaxHealth();

    QPixmap healthIcon(":/images/health.png");
    QPixmap grayIcon(":/images/health_gray.png");

    for (int i = 0; i < m_playerHearts.size(); ++i) {
        if (i < playerMaxHealth) {
            m_playerHearts[i]->setVisible(true);
            m_playerHearts[i]->setStyleSheet("background: transparent;");
            if (i < player->getHealth()) {
                if (!healthIcon.isNull()) {
                    m_playerHearts[i]->setPixmap(healthIcon.scaled(m_playerHearts[i]->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
                } else {
                    m_playerHearts[i]->setStyleSheet("color: #87CEEB; background: transparent;");
                    m_playerHearts[i]->setText("♥");
                }
            } else {
                if (!grayIcon.isNull()) {
                    m_playerHearts[i]->setPixmap(grayIcon.scaled(m_playerHearts[i]->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
                } else {
                    m_playerHearts[i]->setStyleSheet("color: #555555; background: transparent;");
                    m_playerHearts[i]->setText("♥");
                }
            }
        } else {
            m_playerHearts[i]->setVisible(false);
        }
    }

    for (int i = 0; i < m_npcHearts.size(); ++i) {
        if (i < npcMaxHealth) {
            m_npcHearts[i]->setVisible(true);
            m_npcHearts[i]->setStyleSheet("background: transparent;");
            if (i < npc->getHealth()) {
                if (!healthIcon.isNull()) {
                    m_npcHearts[i]->setPixmap(healthIcon.scaled(m_npcHearts[i]->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
                } else {
                    m_npcHearts[i]->setStyleSheet("color: #DC143C; background: transparent;");
                    m_npcHearts[i]->setText("♥");
                }
            } else {
                if (!grayIcon.isNull()) {
                    m_npcHearts[i]->setPixmap(grayIcon.scaled(m_npcHearts[i]->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
                } else {
                    m_npcHearts[i]->setStyleSheet("color: #555555; background: transparent;");
                    m_npcHearts[i]->setText("♥");
                }
            }
        } else {
            m_npcHearts[i]->setVisible(false);
        }
    }
}

void MainWindow::showBulletVisible() {
    if (m_game->isCurrentBulletVisible()) {
        BulletType bullet = m_game->getCurrentBullet();
        QString bulletStr = (bullet == BulletType::LIVE) ? "实弹" : "空包弹";
        QMessageBox::information(this, "当前子弹", QString("当前子弹：%1").arg(bulletStr));

        QTimer::singleShot(3000, this, &MainWindow::hideBulletVisible);
    }
}

void MainWindow::hideBulletVisible() {
}

void MainWindow::showRoundStartScreen(int round) {
    qDebug() << "showRoundStartScreen called with round" << round;
    m_game->setShowingDialogs(true);  // 标记开始显示对话框
    QDialog* dialog = new QDialog(this);
    dialog->setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    dialog->setModal(true);
    dialog->setFixedSize(this->size());
    dialog->setStyleSheet("background-color: rgba(0,0,0,220);");

    QLabel* roundLabel = new QLabel(QString("第 %1 轮").arg(round), dialog);
    roundLabel->setAlignment(Qt::AlignCenter);

    int fontSize = qMin(width(), height()) * 0.1;
    QFont font("Microsoft YaHei", fontSize, QFont::Bold);
    roundLabel->setFont(font);
    roundLabel->setStyleSheet("color: #FFD700; text-shadow: 2px 2px 6px rgba(0,0,0,0.9);");

    QVBoxLayout* layout = new QVBoxLayout(dialog);
    layout->addWidget(roundLabel, 0, Qt::AlignCenter);

    dialog->show();
    
    // 1.5秒后触发装弹流程并关闭轮次对话框
    QTimer::singleShot(1500, this, [this, dialog]() {
        qDebug() << "Round screen closing, calling loadBulletsForCurrentRound";
        
        // 先触发装弹流程（发射 bulletLoadInfo 信号，装弹界面会在信号处理中创建）
        m_game->loadBulletsForCurrentRound();
        
        // 延迟100ms后再关闭轮次对话框，确保装弹界面已显示，避免闪烁
        QTimer::singleShot(100, dialog, &QDialog::accept);
    });
}

void MainWindow::showBulletLoadInfo(int liveCount, int blankCount) {
    // 播放换弹音效
    m_sfxPlayer->setSource(QUrl("qrc:/music/change.wav"));
    m_sfxPlayer->play();
    
    enablePlayerControls(false);  // 禁用玩家控制
    m_game->setShowingDialogs(true);  // 标记开始显示对话框
    QDialog* dialog = new QDialog(this);
    dialog->setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    dialog->setModal(true);
    dialog->setFixedSize(this->size());
    dialog->setStyleSheet("background-color: rgba(0,0,0,220);");

    QVBoxLayout* layout = new QVBoxLayout(dialog);
    layout->setAlignment(Qt::AlignCenter);
    layout->setSpacing(30);

    QPixmap liveIcon(":/images/live_round.png");
    QPixmap blankIcon(":/images/blank_round.png");

    int iconSize = qMin(width(), height()) * 0.05;
    int fontSize = qMin(width(), height()) * 0.03;

    QFont font("Microsoft YaHei", fontSize, QFont::Bold);

    QHBoxLayout* liveLayout = new QHBoxLayout();
    liveLayout->setSpacing(20);
    liveLayout->addStretch();  // 左边添加 stretch
    if (!liveIcon.isNull()) {
        QLabel* liveImg = new QLabel();
        liveImg->setPixmap(liveIcon.scaled(iconSize, iconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        liveLayout->addWidget(liveImg);
    }
    QLabel* liveLabel = new QLabel(QString("实弹 × %1").arg(liveCount));
    liveLabel->setFont(font);
    liveLabel->setStyleSheet("color: #FF4444;");
    liveLabel->setAlignment(Qt::AlignCenter);
    liveLayout->addWidget(liveLabel);
    liveLayout->addStretch();  // 右边添加 stretch

    QHBoxLayout* blankLayout = new QHBoxLayout();
    blankLayout->setSpacing(20);
    blankLayout->addStretch();  // 左边添加 stretch
    if (!blankIcon.isNull()) {
        QLabel* blankImg = new QLabel();
        blankImg->setPixmap(blankIcon.scaled(iconSize, iconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        blankLayout->addWidget(blankImg);
    }
    QLabel* blankLabel = new QLabel(QString("空包弹 × %1").arg(blankCount));
    blankLabel->setFont(font);
    blankLabel->setStyleSheet("color: #AAAAAA;");
    blankLabel->setAlignment(Qt::AlignCenter);
    blankLayout->addWidget(blankLabel);
    blankLayout->addStretch();  // 右边添加 stretch

    layout->addLayout(liveLayout);
    layout->addLayout(blankLayout);

    dialog->show();
    
    // 对话框关闭后继续游戏流程
    QTimer::singleShot(2000, this, [this, dialog]() {
        if (m_game->needGenerateProps()) {
            // 需要生成道具，先触发道具生成
            // 道具界面会在信号处理中创建，这里延迟一小段时间确保道具界面显示
            m_game->triggerPropGeneration();
            
            // 延迟100ms后再关闭装弹信息对话框，确保道具界面已显示
            QTimer::singleShot(100, dialog, &QDialog::accept);
        } else {
            dialog->accept();
            
            // 等待对话框完全关闭后再触发后续逻辑
            QTimer::singleShot(50, this, [this]() {
                m_game->setShowingDialogs(false);  // 标记对话框显示结束
                enablePlayerControls(true);  // 重新启用玩家控制
                // 此时装弹对话框已完全关闭，才发出回合状态信号
                m_game->emitStateAfterDialogs();
                
                if (m_game->getGameState() == GameState::NPC_TURN) {
                    // 如果是恶魔的回合，触发NPC开枪
                    qDebug() << "NPC turn after bullet load, calling npcDecideAction";
                    QTimer::singleShot(500, this, [this]() {
                        m_game->npcDecideAction();
                    });
                }
            });
        }
    });
}

void MainWindow::showPropAcquiredScreen(const QVector<Prop>& props) {
    if (props.isEmpty()) return;

    enablePlayerControls(false);  // 禁用玩家控制
    m_game->setShowingDialogs(true);  // 标记开始显示对话框
    QDialog* dialog = new QDialog(this);
    dialog->setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    dialog->setModal(true);
    dialog->setFixedSize(this->size());
    dialog->setStyleSheet("background-color: rgba(0,0,0,220);");

    QVBoxLayout* layout = new QVBoxLayout(dialog);
    layout->setAlignment(Qt::AlignCenter);
    layout->setSpacing(25);

    QLabel* titleLabel = new QLabel("获得道具", dialog);
    int titleFontSize = qMin(width(), height()) * 0.035;
    QFont titleFont("Microsoft YaHei", titleFontSize, QFont::Bold);
    titleLabel->setFont(titleFont);
    titleLabel->setStyleSheet("color: #BA55D3;");
    titleLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(titleLabel);

    int propSize = qMin(width(), height()) * 0.07;
    int fontSize = qMin(width(), height()) * 0.02;
    QFont labelFont("Microsoft YaHei", fontSize, QFont::Bold);

    // 道具分配：前半部分给玩家，后半部分给NPC
    int playerCount = props.size() / 2;
    int npcCount = props.size() - playerCount;

    // 敌方道具放在上方
    QVBoxLayout* npcPropLayout = new QVBoxLayout();
    npcPropLayout->setSpacing(10);
    npcPropLayout->setAlignment(Qt::AlignCenter);

    QLabel* npcLabel = new QLabel("敌方获得");
    npcLabel->setFont(labelFont);
    npcLabel->setStyleSheet("color: #FF6B6B;");
    npcLabel->setAlignment(Qt::AlignCenter);
    npcPropLayout->addWidget(npcLabel);

    // 显示NPC的所有道具
    QHBoxLayout* npcGrid = new QHBoxLayout();
    npcGrid->setSpacing(15);
    for (int i = playerCount; i < playerCount + npcCount; i++) {
        QVBoxLayout* propItem = new QVBoxLayout();
        propItem->setSpacing(5);

        QLabel* propImg = new QLabel();
        QString imageName = props[i].getImageName();
        QString iconPath = QString(":/images/%1.png").arg(imageName);
        QPixmap propIcon(iconPath);
        if (!propIcon.isNull()) {
            propImg->setPixmap(propIcon.scaled(propSize, propSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        } else {
            propImg->setText(props[i].getName());
            propImg->setStyleSheet("color: white; font-size: 12px;");
        }
        propImg->setAlignment(Qt::AlignCenter);
        propItem->addWidget(propImg);

        npcGrid->addLayout(propItem);
    }
    npcPropLayout->addLayout(npcGrid);
    layout->addLayout(npcPropLayout);

    // 添加分隔线
    QFrame* separator = new QFrame();
    separator->setFrameShape(QFrame::HLine);
    separator->setFrameShadow(QFrame::Sunken);
    separator->setStyleSheet("color: #666666;");
    layout->addWidget(separator);

    // 我方道具放在下方
    QVBoxLayout* playerPropLayout = new QVBoxLayout();
    playerPropLayout->setSpacing(10);
    playerPropLayout->setAlignment(Qt::AlignCenter);

    QLabel* playerLabel = new QLabel("我方获得");
    playerLabel->setFont(labelFont);
    playerLabel->setStyleSheet("color: #4ECDC4;");
    playerLabel->setAlignment(Qt::AlignCenter);
    playerPropLayout->addWidget(playerLabel);

    // 显示玩家的所有道具
    QHBoxLayout* playerGrid = new QHBoxLayout();
    playerGrid->setSpacing(15);
    for (int i = 0; i < playerCount; i++) {
        QVBoxLayout* propItem = new QVBoxLayout();
        propItem->setSpacing(5);

        QLabel* propImg = new QLabel();
        QString imageName = props[i].getImageName();
        QString iconPath = QString(":/images/%1.png").arg(imageName);
        QPixmap propIcon(iconPath);
        if (!propIcon.isNull()) {
            propImg->setPixmap(propIcon.scaled(propSize, propSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        } else {
            propImg->setText(props[i].getName());
            propImg->setStyleSheet("color: white; font-size: 12px;");
        }
        propImg->setAlignment(Qt::AlignCenter);
        propItem->addWidget(propImg);

        playerGrid->addLayout(propItem);
    }
    playerPropLayout->addLayout(playerGrid);
    layout->addLayout(playerPropLayout);

    dialog->show();
    
    // 2秒后关闭对话框并继续游戏流程
    QTimer::singleShot(2000, this, [this, dialog]() {
        dialog->accept();
        
        // 等待对话框完全关闭后再触发后续逻辑
        QTimer::singleShot(50, this, [this]() {
            m_game->setShowingDialogs(false);  // 标记对话框显示结束
            enablePlayerControls(true);  // 重新启用玩家控制
            // 此时道具对话框已完全关闭，才发出回合状态信号
            m_game->emitStateAfterDialogs();
            
            // 道具显示完成后，检查当前游戏状态并继续
            if (m_game->getGameState() == GameState::NPC_TURN) {
                // 如果是恶魔的回合，触发NPC开枪
                QTimer::singleShot(500, this, [this]() {
                    m_game->npcDecideAction();
                });
            }
            // 如果是玩家回合，不需要额外操作，玩家可以直接操作
        });
    });
}

void MainWindow::onPropSelectedFromDialog(Prop prop) {
    Q_UNUSED(prop);
}

void MainWindow::enablePlayerControls(bool enable) {
    m_shootSelfButton->setEnabled(enable);
    m_shootNPCButton->setEnabled(enable);
    m_usePropButton->setEnabled(enable && m_game->getPlayer()->hasProps());
}

void MainWindow::onNextRound() {
    m_game->nextRound();
}

void MainWindow::onShootAnimation() {
    m_shootAnimationFrame++;
    
    if (m_shootAnimationFrame <= 3) {
        m_gunLabel->setStyleSheet(QString("transform: rotate(%1deg);").arg(m_shootAnimationFrame * 15));
    } else {
        m_gunLabel->setStyleSheet("transform: rotate(0deg);");
        m_shootAnimationTimer->stop();
        m_shootAnimationFrame = 0;
    }
}

void MainWindow::onDamageFlash() {
    static int flashCount = 0;
    
    if (flashCount % 2 == 0) {
        m_playerAvatar->setStyleSheet("filter: brightness(2) saturate(0);");
    } else {
        m_playerAvatar->setStyleSheet("");
    }
    
    flashCount++;
    if (flashCount >= 6) {
        m_playerAvatar->setStyleSheet("");
        m_damageFlashTimer->stop();
        flashCount = 0;
    }
}

void MainWindow::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape) {
        if (m_gameWidget->isVisible()) {
            showPauseMenu();
        }
    }
    QMainWindow::keyPressEvent(event);
}

bool MainWindow::eventFilter(QObject* obj, QEvent* event) {
    if (event->type() == QEvent::MouseButtonPress) {
        QString objName = obj->objectName();
        if (objName.startsWith("prop_")) {
            int index = objName.mid(5).toInt();
            if (index >= 0 && index < m_currentDialogProps.size()) {
                Prop prop = m_currentDialogProps[index];
                m_game->playerUseProp(index);
                if (m_currentPropDialog) {
                    m_currentPropDialog->accept();
                    m_currentPropDialog->deleteLater();
                    m_currentPropDialog = nullptr;
                }
                updateHealthDisplay();
                return true;
            }
        }
    }
    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::showPauseMenu() {
    if (m_pauseDialog) {
        delete m_pauseDialog;
    }

    m_pauseDialog = new QDialog(this);
    m_pauseDialog->setWindowTitle("游戏暂停");
    m_pauseDialog->setModal(true);
    m_pauseDialog->setStyleSheet(R"(
        QDialog {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #2A2A2A, stop:1 #1A1A1A);
            color: white;
        }
        QLabel {
            color: white;
            font-size: 24px;
            font-weight: bold;
        }
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #4A4A4A, stop:1 #2A2A2A);
            color: white;
            border-radius: 10px;
            border: 2px solid #666;
            padding: 15px 30px;
            font-size: 18px;
            font-weight: bold;
        }
        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #5A5A5A, stop:1 #3A3A3A);
            border-color: #888;
        }
        QPushButton:pressed {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #3A3A3A, stop:1 #1A1A1A);
        }
    )");

    QVBoxLayout* layout = new QVBoxLayout(m_pauseDialog);
    layout->setSpacing(20);
    layout->setContentsMargins(40, 40, 40, 40);

    QLabel* titleLabel = new QLabel("游戏暂停");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 36px; color: #FFD700; text-shadow: 2px 2px 4px rgba(0,0,0,0.8);");

    QPushButton* continueButton = new QPushButton("继续游戏");
    QPushButton* restartButton = new QPushButton("重新开始");
    QPushButton* rulesButton = new QPushButton("游戏规则");
    QPushButton* volumeButton = new QPushButton("音量设置");
    QPushButton* exitButton = new QPushButton("退出游戏");

    int btnWidth = width() * 0.2;
    int btnHeight = height() * 0.06;
    continueButton->setFixedSize(btnWidth, btnHeight);
    restartButton->setFixedSize(btnWidth, btnHeight);
    rulesButton->setFixedSize(btnWidth, btnHeight);
    volumeButton->setFixedSize(btnWidth, btnHeight);
    exitButton->setFixedSize(btnWidth, btnHeight);

    connect(continueButton, &QPushButton::clicked, this, &MainWindow::onPauseMenuContinue);
    connect(restartButton, &QPushButton::clicked, this, &MainWindow::onPauseMenuRestart);
    connect(rulesButton, &QPushButton::clicked, this, &MainWindow::onPauseMenuRules);
    connect(volumeButton, &QPushButton::clicked, this, &MainWindow::showVolumeSettings);
    connect(exitButton, &QPushButton::clicked, this, &MainWindow::onPauseMenuExit);

    layout->addStretch();
    layout->addWidget(titleLabel);
    layout->addSpacing(40);
    layout->addWidget(continueButton, 0, Qt::AlignCenter);
    layout->addWidget(restartButton, 0, Qt::AlignCenter);
    layout->addWidget(rulesButton, 0, Qt::AlignCenter);
    layout->addWidget(volumeButton, 0, Qt::AlignCenter);
    layout->addWidget(exitButton, 0, Qt::AlignCenter);
    layout->addStretch();

    m_pauseDialog->exec();
}

void MainWindow::onPauseMenuContinue() {
    if (m_pauseDialog) {
        m_pauseDialog->accept();
    }
}

void MainWindow::onPauseMenuRules() {
    if (m_pauseDialog) {
        m_pauseDialog->accept();
    }
    showRulesDialog();
}

void MainWindow::onPauseMenuRestart() {
    if (m_pauseDialog) {
        m_pauseDialog->accept();
    }
    m_game->restartGame();
}

void MainWindow::onPauseMenuExit() {
    if (m_pauseDialog) {
        m_pauseDialog->accept();
    }
    onExit();
}

void MainWindow::onPropUsed(const QString& propName, bool isPlayer) {
    // 禁用玩家控制
    enablePlayerControls(false);
    
    // 播放道具音乐
    QString musicPath = QString("qrc:/music/%1.mp3").arg(propName.toLower());
    m_propMusicPlayer->stop();
    m_propMusicPlayer->setSource(QUrl(musicPath));
    m_isPropMusicPlaying = true;
    m_game->setPropMusicPlaying(true);
    m_propMusicPlayer->play();
}

void MainWindow::showVolumeSettings() {
    QDialog* volumeDialog = new QDialog(this);
    volumeDialog->setWindowTitle("音量设置");
    volumeDialog->setModal(true);
    volumeDialog->setStyleSheet(R"(
        QDialog {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #2A2A2A, stop:1 #1A1A1A);
            color: white;
        }
        QLabel {
            color: white;
            font-size: 20px;
            font-weight: bold;
        }
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #4A4A4A, stop:1 #2A2A2A);
            color: white;
            border-radius: 10px;
            border: 2px solid #666;
            padding: 12px 25px;
            font-size: 18px;
            font-weight: bold;
        }
        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #5A5A5A, stop:1 #3A3A3A);
            border-color: #888;
        }
        QPushButton:pressed {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #3A3A3A, stop:1 #1A1A1A);
        }
        QSlider::groove:horizontal {
            height: 10px;
            background: #3A3A3A;
            border-radius: 5px;
        }
        QSlider::handle:horizontal {
            width: 24px;
            height: 24px;
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #FFD700, stop:1 #B8860B);
            border-radius: 12px;
            margin: -7px 0;
        }
    )");

    QVBoxLayout* layout = new QVBoxLayout(volumeDialog);
    layout->setSpacing(25);
    layout->setContentsMargins(40, 40, 40, 40);

    QLabel* titleLabel = new QLabel("音量设置");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 32px; color: #FFD700; text-shadow: 2px 2px 4px rgba(0,0,0,0.8);");

    // 总音量控制（控制所有音频）
    QLabel* volumeLabel = new QLabel("总音量");
    QSlider* volumeSlider = new QSlider(Qt::Horizontal);
    volumeSlider->setRange(0, 100);
    // 取当前三个音量的平均值作为初始值
    int avgVolume = (m_audioOutput->volume() + m_sfxAudioOutput->volume() + m_propMusicOutput->volume()) / 3 * 100;
    volumeSlider->setValue(avgVolume);
    QLabel* volumeValueLabel = new QLabel(QString::number(volumeSlider->value()) + "%");
    volumeValueLabel->setStyleSheet("color: #FFD700; font-size: 18px;");

    QHBoxLayout* volumeLayout = new QHBoxLayout();
    volumeLayout->addWidget(volumeLabel);
    volumeLayout->addWidget(volumeSlider);
    volumeLayout->addWidget(volumeValueLabel);

    QPushButton* closeButton = new QPushButton("关闭");

    // 连接信号 - 一个滑块控制所有音量
    connect(volumeSlider, &QSlider::valueChanged, this, [=](int value) {
        volumeValueLabel->setText(QString::number(value) + "%");
        float volume = value / 100.0;
        m_audioOutput->setVolume(volume);
        m_sfxAudioOutput->setVolume(volume);
        m_propMusicOutput->setVolume(volume);
    });

    connect(closeButton, &QPushButton::clicked, volumeDialog, &QDialog::accept);

    layout->addStretch();
    layout->addWidget(titleLabel);
    layout->addSpacing(30);
    layout->addLayout(volumeLayout);
    layout->addSpacing(30);
    layout->addWidget(closeButton, 0, Qt::AlignCenter);
    layout->addStretch();

    volumeDialog->exec();
}


