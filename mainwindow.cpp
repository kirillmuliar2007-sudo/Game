#include "mainwindow.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDialog>
#include <QRadioButton>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPen>
#include <QMouseEvent>
#include <QLibrary>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QProcess>
#include <QtMath>

#ifdef Q_OS_WIN
#include <windows.h>
#include <mmsystem.h>
#endif

// ==================== BoardWidget (поле, крестики, нолики, анимация) ====================

BoardWidget::BoardWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(320, 320);
    animTimer = new QTimer(this);
    connect(animTimer, &QTimer::timeout, this, [this]() {
        winProgress += 0.06;
        if (winProgress >= 1.0) {
            winProgress = 1.0;
            animTimer->stop();
        }
        update();
    });
}

void BoardWidget::setBoardData(const int newBoard[9])
{
    for (int i = 0; i < 9; ++i) {
        board[i] = newBoard[i];
    }
    update();
}

void BoardWidget::setInteractive(bool enabled)
{
    interactive = enabled;
    setCursor(enabled ? Qt::PointingHandCursor : Qt::ArrowCursor);
}

void BoardWidget::startWinAnimation(int startCell, int endCell, int winnerSymbol)
{
    hasWinLine = true;
    winStartCell = startCell;
    winEndCell = endCell;
    winSymbol = winnerSymbol;
    winProgress = 0.0;
    animTimer->start(16);
    update();
}

void BoardWidget::clearWinAnimation()
{
    animTimer->stop();
    hasWinLine = false;
    winProgress = 0.0;
    update();
}

QRectF BoardWidget::cellRect(int index) const
{
    qreal side = qMin(width(), height()) - 20.0;
    qreal left = (width() - side) / 2.0;
    qreal top = (height() - side) / 2.0;
    qreal cellSize = side / 3.0;

    int row = index / 3;
    int col = index % 3;
    return QRectF(left + col * cellSize, top + row * cellSize, cellSize, cellSize);
}

void BoardWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    qreal side = qMin(width(), height()) - 20.0;
    qreal left = (width() - side) / 2.0;
    qreal top = (height() - side) / 2.0;
    qreal step = side / 3.0;

    // 1. Чёрные линии сетки (#)
    QPen gridPen(Qt::black, 4, Qt::SolidLine, Qt::RoundCap);
    p.setPen(gridPen);
    for (int i = 1; i <= 2; ++i) {
        p.drawLine(QPointF(left + i * step, top), QPointF(left + i * step, top + side));
        p.drawLine(QPointF(left, top + i * step), QPointF(left + side, top + i * step));
    }

    // 2. Красные крестики и синие нолики
    qreal pad = step * 0.22;
    for (int i = 0; i < 9; ++i) {
        QRectF r = cellRect(i).adjusted(pad, pad, -pad, -pad);
        if (board[i] == 1) {
            p.setPen(QPen(Qt::red, 6, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(r.topLeft(), r.bottomRight());
            p.drawLine(r.topRight(), r.bottomLeft());
        } else if (board[i] == 2) {
            p.setPen(QPen(Qt::blue, 6, Qt::SolidLine, Qt::RoundCap));
            p.drawEllipse(r);
        }
    }

    // 3. Анимация победной черты цветом победителя
    if (hasWinLine && winStartCell >= 0 && winEndCell >= 0) {
        QPointF p1 = cellRect(winStartCell).center();
        QPointF p2 = cellRect(winEndCell).center();
        QPointF currentEnd = p1 + (p2 - p1) * winProgress;

        QColor lineColor = (winSymbol == 1) ? Qt::red : Qt::blue;
        p.setPen(QPen(lineColor, 8, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(p1, currentEnd);
    }
}

void BoardWidget::mousePressEvent(QMouseEvent *event)
{
    if (!interactive || event->button() != Qt::LeftButton) return;

    for (int i = 0; i < 9; ++i) {
        if (cellRect(i).contains(event->position())) {
            emit cellClicked(i);
            return;
        }
    }
}

// ==================== MainWindow ====================

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUiLayout();
    resetBoardState();

    if (!chooseRoleAndConnect()) {
        QTimer::singleShot(0, this, &QWidget::close);
    }
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUiLayout()
{
    setWindowTitle("Крестики-нолики");
    resize(440, 520);

    auto *central = new QWidget(this);
    auto *mainLayout = new QVBoxLayout(central);
    mainLayout->setSpacing(10);

    auto *topButtonsLayout = new QHBoxLayout();
    btnNewGame = new QPushButton("Новая игра", central);
    btnExit = new QPushButton("Выход", central);

    QFont btnFont;
    btnFont.setPointSize(11);
    btnFont.setBold(true);
    btnNewGame->setFont(btnFont);
    btnExit->setFont(btnFont);
    btnNewGame->setMinimumHeight(36);
    btnExit->setMinimumHeight(36);

    btnNewGame->setEnabled(false);
    btnExit->setEnabled(true);

    topButtonsLayout->addWidget(btnNewGame);
    topButtonsLayout->addWidget(btnExit);
    mainLayout->addLayout(topButtonsLayout);

    auto *scoreLayout = new QHBoxLayout();
    myScoreLabel = new QLabel("Вы: 0", central);
    oppScoreLabel = new QLabel("Соперник: 0", central);

    QFont scoreFont;
    scoreFont.setPointSize(12);
    scoreFont.setBold(true);
    myScoreLabel->setFont(scoreFont);
    oppScoreLabel->setFont(scoreFont);

    myScoreLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    oppScoreLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    scoreLayout->addWidget(myScoreLabel);
    scoreLayout->addWidget(oppScoreLabel);
    mainLayout->addLayout(scoreLayout);

    boardWidget = new BoardWidget(central);
    mainLayout->addWidget(boardWidget, 1);

    statusLabel = new QLabel("Инициализация...", central);
    statusLabel->setAlignment(Qt::AlignCenter);
    QFont statusFont;
    statusFont.setPointSize(11);
    statusFont.setBold(true);
    statusLabel->setFont(statusFont);
    mainLayout->addWidget(statusLabel);

    setCentralWidget(central);

    connect(btnNewGame, &QPushButton::clicked, this, &MainWindow::onNewGameClicked);
    connect(btnExit, &QPushButton::clicked, this, &QWidget::close);
    connect(boardWidget, &BoardWidget::cellClicked, this, &MainWindow::onCellClicked);
}

bool MainWindow::chooseRoleAndConnect()
{
    QDialog dlg(this);
    dlg.setWindowTitle("Выбор режима подключения");
    dlg.setModal(true);

    auto *layout = new QVBoxLayout(&dlg);
    auto *radioServer = new QRadioButton("Я сервер (Крестики - красные)", &dlg);
    auto *radioClientManual = new QRadioButton("Я клиент: ввести IP сервера вручную", &dlg);
    auto *radioClientEnv = new QRadioButton("Я клиент: взять IP из переменной среды MULYAR", &dlg);
    radioServer->setChecked(true);

    auto *ipEdit = new QLineEdit("127.0.0.1", &dlg);
    ipEdit->setPlaceholderText("IP-адрес сервера");
    ipEdit->setEnabled(false);

    auto *portEdit = new QLineEdit("12345", &dlg);
    portEdit->setPlaceholderText("Порт (по умолчанию 12345)");

    connect(radioClientManual, &QRadioButton::toggled, ipEdit, &QLineEdit::setEnabled);

    auto *btnStart = new QPushButton("Запустить", &dlg);
    layout->addWidget(radioServer);
    layout->addWidget(radioClientManual);
    layout->addWidget(radioClientEnv);
    layout->addWidget(ipEdit);
    layout->addWidget(portEdit);
    layout->addWidget(btnStart);

    connect(btnStart, &QPushButton::clicked, &dlg, [&]() {
        bool ok = false;
        quint16 port = portEdit->text().toUShort(&ok);
        if (!ok || port == 0) {
            QMessageBox::warning(&dlg, "Ошибка", "Введите корректный порт.");
            return;
        }

        if (radioServer->isChecked()) {
            tcpServer = new QTcpServer(this);
            connect(tcpServer, &QTcpServer::newConnection, this, &MainWindow::onNewConnection);

            if (!tcpServer->listen(QHostAddress::AnyIPv4, port)) {
                QMessageBox::critical(&dlg, "Ошибка сервера", tcpServer->errorString());
                tcpServer->deleteLater();
                tcpServer = nullptr;
                return;
            }

            mySymbol = 1;
            statusLabel->setText("Ожидается подключение второго игрока...");
            dlg.accept();
        } else {
            QString host;
            if (radioClientEnv->isChecked()) {
                if (!qEnvironmentVariableIsSet("MULYAR") || qEnvironmentVariableIsEmpty("MULYAR")) {
                    QMessageBox::warning(
                        &dlg,
                        "Переменная среды не найдена",
                        "Переменная среды MULYAR не задана!\n"
                        "Создайте её в системе или выберите ручной ввод IP."
                        );
                    return;
                }
                host = qEnvironmentVariable("MULYAR").trimmed();
            } else {
                host = ipEdit->text().trimmed();
            }

            if (host.isEmpty()) {
                QMessageBox::warning(&dlg, "Ошибка", "Введите IP-адрес сервера.");
                return;
            }

            mySymbol = 2;
            peerSocket = new QTcpSocket(this);
            readBuffer.clear();

            connect(peerSocket, &QTcpSocket::connected, this, [this]() {
                isConnected = true;
                btnNewGame->setEnabled(true);
                statusLabel->setText("Подключено к серверу! Нажмите «Новая игра»");
            });
            connect(peerSocket, &QTcpSocket::readyRead, this, &MainWindow::onReadyRead);
            connect(peerSocket, &QTcpSocket::disconnected, this, &MainWindow::onDisconnected);
            connect(peerSocket, &QTcpSocket::errorOccurred, this, &MainWindow::onSocketError);

            statusLabel->setText("Подключение к серверу " + host + "...");
            peerSocket->connectToHost(host, port);
            dlg.accept();
        }
    });

    return dlg.exec() == QDialog::Accepted;
}

void MainWindow::onNewConnection()
{
    if (peerSocket) {
        QTcpSocket *extra = tcpServer->nextPendingConnection();
        extra->disconnectFromHost();
        extra->deleteLater();
        return;
    }

    peerSocket = tcpServer->nextPendingConnection();
    readBuffer.clear();

    connect(peerSocket, &QTcpSocket::readyRead, this, &MainWindow::onReadyRead);
    connect(peerSocket, &QTcpSocket::disconnected, this, &MainWindow::onDisconnected);

    isConnected = true;
    btnNewGame->setEnabled(true);
    statusLabel->setText("Второй игрок подключился! Нажмите «Новая игра»");
}

void MainWindow::onNewGameClicked()
{
    if (!isConnected || gameActive) return;
    startNewRound(true);
}

void MainWindow::startNewRound(bool broadcast)
{
    resetBoardState();
    gameActive = true;
    btnNewGame->setEnabled(false);

    currentTurn = startingSymbol;
    bool myTurn = (currentTurn == mySymbol);
    boardWidget->setInteractive(myTurn);

    statusLabel->setText(myTurn
                             ? "Игра началась! Ваш ход"
                             : "Игра началась! Ожидание хода соперника...");

    if (broadcast) {
        sendMessage(QString("START %1").arg(startingSymbol));
    }
}

void MainWindow::onCellClicked(int index)
{
    if (!gameActive || currentTurn != mySymbol || board[index] != 0) return;

    board[index] = mySymbol;
    boardWidget->setBoardData(board);
    boardWidget->setInteractive(false);
    sendMessage(QString("MOVE %1").arg(index));

    int winLine[3] = {-1, -1, -1};
    int result = callDynamicCheckWinner(winLine);
    if (result != 0) {
        gameActive = false;
        btnNewGame->setEnabled(true);
        startingSymbol = (startingSymbol == 1) ? 2 : 1;

        if (result == 3) {
            statusLabel->setText("Ничья!");
        } else {
            boardWidget->startWinAnimation(winLine[0], winLine[2], result);
            if (result == mySymbol) {
                myWins++;
                updateScoreLabels();
                statusLabel->setText("Вы победили!");
                playResultSound(true);
            } else {
                oppWins++;
                updateScoreLabels();
                statusLabel->setText("Вы проиграли!");
                playResultSound(false);
            }
        }
        return;
    }

    currentTurn = (mySymbol == 1) ? 2 : 1;
    statusLabel->setText("Ход соперника...");
}

void MainWindow::onReadyRead()
{
    if (!peerSocket) return;

    readBuffer.append(peerSocket->readAll());

    while (true) {
        int newlineIndex = readBuffer.indexOf('\n');
        if (newlineIndex == -1) break;

        QByteArray rawLine = readBuffer.left(newlineIndex);
        readBuffer.remove(0, newlineIndex + 1);

        QString command = QString::fromUtf8(rawLine).trimmed();
        if (!command.isEmpty()) {
            processCommand(command);
        }
    }
}

void MainWindow::processCommand(const QString &cmd)
{
    if (cmd.startsWith("START ")) {
        bool ok = false;
        int starter = cmd.mid(6).toInt(&ok);
        if (ok && (starter == 1 || starter == 2)) {
            startingSymbol = starter;
            startNewRound(false);
        }
    } else if (cmd.startsWith("MOVE ")) {
        bool ok = false;
        int idx = cmd.mid(5).toInt(&ok);
        if (!ok || idx < 0 || idx >= 9 || board[idx] != 0 || !gameActive) return;

        int opponentSymbol = (mySymbol == 1) ? 2 : 1;
        board[idx] = opponentSymbol;
        boardWidget->setBoardData(board);

        int winLine[3] = {-1, -1, -1};
        int result = callDynamicCheckWinner(winLine);
        if (result != 0) {
            gameActive = false;
            btnNewGame->setEnabled(true);
            startingSymbol = (startingSymbol == 1) ? 2 : 1;

            if (result == 3) {
                statusLabel->setText("Ничья!");
            } else {
                boardWidget->startWinAnimation(winLine[0], winLine[2], result);
                if (result == mySymbol) {
                    myWins++;
                    updateScoreLabels();
                    statusLabel->setText("Вы победили!");
                    playResultSound(true);
                } else {
                    oppWins++;
                    updateScoreLabels();
                    statusLabel->setText("Вы проиграли!");
                    playResultSound(false);
                }
            }
            return;
        }

        currentTurn = mySymbol;
        boardWidget->setInteractive(true);
        statusLabel->setText("Ваш ход!");
    }
}

void MainWindow::onDisconnected()
{
    isConnected = false;
    gameActive = false;
    boardWidget->setInteractive(false);
    btnNewGame->setEnabled(false);
    statusLabel->setText("Соперник отключился.");

    if (peerSocket) {
        peerSocket->deleteLater();
        peerSocket = nullptr;
    }
}

void MainWindow::onSocketError()
{
    if (!peerSocket) return;
    statusLabel->setText("Ошибка сети: " + peerSocket->errorString());
}

void MainWindow::sendMessage(const QString &msg)
{
    if (peerSocket && peerSocket->state() == QAbstractSocket::ConnectedState) {
        peerSocket->write((msg + "\n").toUtf8());
        peerSocket->flush();
    }
}

void MainWindow::resetBoardState()
{
    for (int i = 0; i < 9; ++i) {
        board[i] = 0;
    }
    boardWidget->clearWinAnimation();
    boardWidget->setBoardData(board);
    boardWidget->setInteractive(false);
}

void MainWindow::updateScoreLabels()
{
    myScoreLabel->setText(QString("Вы: %1").arg(myWins));
    oppScoreLabel->setText(QString("Соперник: %1").arg(oppWins));
}

int MainWindow::callDynamicCheckWinner(int outLine[3])
{
    QString libPath = QDir(QCoreApplication::applicationDirPath()).filePath("GameLogic");
    QLibrary lib(libPath);

    if (!lib.load()) {
        lib.setFileName("GameLogic");
        if (!lib.load()) {
            QMessageBox::critical(this, "Ошибка библиотеки",
                                  "Не удалось загрузить GameLogic: " + lib.errorString());
            return 0;
        }
    }

    typedef int (*CheckWinnerFunc)(const int*);
    typedef int (*GetWinLineFunc)(const int*, int*);

    auto checkFunc = reinterpret_cast<CheckWinnerFunc>(lib.resolve("checkWinner"));
    auto lineFunc = reinterpret_cast<GetWinLineFunc>(lib.resolve("getWinLine"));

    if (!checkFunc) {
        lib.unload();
        return 0;
    }

    int result = checkFunc(board);
    if (lineFunc && (result == 1 || result == 2)) {
        lineFunc(board, outLine);
    }

    lib.unload();
    return result;
}

void MainWindow::playResultSound(bool isWin)
{
    QString tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    QString wavPath;

    if (isWin) {
        // Твой встроенный звук победы из ресурсов (:/win.wav)
        wavPath = QDir(tempDir).filePath("ttt_custom_win.wav");
        if (QFile::exists(wavPath)) {
            QFile::remove(wavPath);
        }
        QFile::copy(":/win.wav", wavPath);
    } else {
        // Прежний генерируемый звук поражения (нисходящие ноты)
        wavPath = QDir(tempDir).filePath("ttt_lose.wav");
        if (!QFile::exists(wavPath)) {
            const int sampleRate = 22050;
            const double notesLose[3] = {392.00, 349.23, 293.66}; // G4 -> F4 -> D4
            const int noteSamples = sampleRate / 6;
            const int totalSamples = noteSamples * 3;
            const int dataBytes = totalSamples * 2;

            QByteArray wav;
            wav.reserve(44 + dataBytes);

            auto appendInt32 = [&](quint32 v) {
                wav.append(reinterpret_cast<const char*>(&v), 4);
            };
            auto appendInt16 = [&](quint16 v) {
                wav.append(reinterpret_cast<const char*>(&v), 2);
            };

            wav.append("RIFF", 4);
            appendInt32(36 + dataBytes);
            wav.append("WAVEfmt ", 8);
            appendInt32(16);
            appendInt16(1);
            appendInt16(1);
            appendInt32(sampleRate);
            appendInt32(sampleRate * 2);
            appendInt16(2);
            appendInt16(16);
            wav.append("data", 4);
            appendInt32(dataBytes);

            for (int n = 0; n < 3; ++n) {
                double freq = notesLose[n];
                for (int i = 0; i < noteSamples; ++i) {
                    double t = static_cast<double>(i) / sampleRate;
                    double env = 1.0 - (static_cast<double>(i) / noteSamples) * 0.4;
                    qint16 sample = static_cast<qint16>(32000.0 * env * qSin(2.0 * M_PI * freq * t));
                    appendInt16(static_cast<quint16>(sample));
                }
            }

            QFile f(wavPath);
            if (f.open(QIODevice::WriteOnly)) {
                f.write(wav);
                f.close();
            }
        }
    }

#ifdef Q_OS_WIN
    PlaySoundW(reinterpret_cast<const wchar_t*>(wavPath.utf16()), nullptr, SND_FILENAME | SND_ASYNC);
#elif defined(Q_OS_LINUX)
    if (!QProcess::startDetached("paplay", {wavPath})) {
        QProcess::startDetached("aplay", {"-q", wavPath});
    }
#endif
}
