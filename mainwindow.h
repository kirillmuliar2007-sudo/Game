#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QTcpServer>
#include <QTcpSocket>
#include <QByteArray>
#include <QTimer>

class BoardWidget : public QWidget
{
    Q_OBJECT
public:
    explicit BoardWidget(QWidget *parent = nullptr);

    void setBoardData(const int newBoard[9]);
    void setInteractive(bool enabled);
    void startWinAnimation(int startCell, int endCell, int winnerSymbol);
    void clearWinAnimation();

signals:
    void cellClicked(int index);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    QRectF cellRect(int index) const;

    int board[9]{};
    bool interactive = false;

    bool hasWinLine = false;
    int winStartCell = -1;
    int winEndCell = -1;
    int winSymbol = 0;
    qreal winProgress = 0.0;
    QTimer *animTimer = nullptr;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onNewConnection();
    void onReadyRead();
    void onDisconnected();
    void onSocketError();
    void onCellClicked(int index);
    void onNewGameClicked();

private:
    void setupUiLayout();
    bool chooseRoleAndConnect();
    void startNewRound(bool broadcast);
    void resetBoardState();
    void updateScoreLabels();
    void sendMessage(const QString &msg);
    void processCommand(const QString &cmd);
    int callDynamicCheckWinner(int outLine[3]);
    void playResultSound(bool isWin);

    QPushButton *btnNewGame = nullptr;
    QPushButton *btnExit = nullptr;
    QLabel *myScoreLabel = nullptr;
    QLabel *oppScoreLabel = nullptr;
    QLabel *statusLabel = nullptr;
    BoardWidget *boardWidget = nullptr;

    QTcpServer *tcpServer = nullptr;
    QTcpSocket *peerSocket = nullptr;
    QByteArray readBuffer;

    int board[9]{};
    int mySymbol = 0;         // 1 = X (Сервер), 2 = O (Клиент)
    int startingSymbol = 1;   // Кто ходит первым в текущей партии (чередуется)
    int currentTurn = 1;
    bool isConnected = false;
    bool gameActive = false;

    int myWins = 0;
    int oppWins = 0;
};

#endif // MAINWINDOW_H
