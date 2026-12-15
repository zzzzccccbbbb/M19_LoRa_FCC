#ifndef LORAFORM_H
#define LORAFORM_H

#include <QByteArray>
#include <QElapsedTimer>
#include <QQueue>
#include <QSerialPort>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QWidget>

QT_BEGIN_NAMESPACE
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QFile;
class QFrame;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTabWidget;
class QTableWidget;
class QTextBrowser;
class QTimer;
class QVBoxLayout;
QT_END_NAMESPACE

// LoRa FCC page: ESP32-S3 (m19/w15/w16 lora_fcc firmware family) over USB
// Serial/JTAG using the firmware's plain-text line protocol. One radio
// activity at a time.
class LoRaForm : public QWidget {
    Q_OBJECT
public:
    explicit LoRaForm(QWidget *parent = nullptr);
    ~LoRaForm() override;

    void setEnglish(bool english);
    void setActiveTab(int index);

private:
    struct Card {
        QFrame *frame;
        QVBoxLayout *body;
    };

    struct TextItem {
        QObject *target;
        QString zh;
        QString en;
    };

    struct StatusInfo {
        bool hasSubgFreq = false, hasG2Freq = false;
        bool hasSubgPower = false, hasG2Power = false;
        bool hasBw = false, hasSf = false;
        double subgMhz = 0, g2Mhz = 0, bwKhz = 0;
        int subgDbm = 0, g2Dbm = 0, sf = 0;

        void clear() { *this = StatusInfo(); }
        bool any() const
        {
            return hasSubgFreq || hasG2Freq || hasSubgPower || hasG2Power || hasBw || hasSf;
        }
    };

    enum class Activity {
        Idle,
        SubgCw,
        SubgMod,
        G2Cw,
        G2Mod,
        SubgCwDuty,
        SubgModDuty,
        G2CwDuty,
        G2ModDuty,
        RxSubg,
        RxG2
    };

    // ui helpers
    Card makeCard(const char *zh, const char *en);
    QLabel *fieldLabel(const char *zh, const char *en);
    QPushButton *pushButton(const char *zh, const char *en, const char *styleName = nullptr);
    void bindText(QObject *target, const char *zh, const char *en);
    QString text(const char *zh, const char *en) const;

    QFrame *buildConnectionCard();
    QFrame *buildParameterCard();
    QFrame *buildContinuousCard();
    QFrame *buildDutyCard();
    QFrame *buildPacketCard();
    QFrame *buildReceiveCard();
    QFrame *buildLogCard();
    QFrame *buildHelpCard();
    QWidget *buildStatusBar();
    QString helpHtml() const;

    // serial port
    void refreshPorts();
    void openPort();
    void closePort();
    void handleSerialError(QSerialPort::SerialPortError error);
    void readSerial();
    void ingestLine(const QByteArray &line);
    void handlePrompt();
    void sendCommand(const QString &command);
    void pump();
    void writeLine(const QString &command);
    void writeRaw(const QString &command);

    // radio actions
    void applySubg();
    void applyG2();
    void applyBwSf();
    void startContinuous(bool subg, bool cw);
    void startDuty(bool subg, bool cw);
    void sendPacket(bool subg);
    void stopTx();
    void stopRx();
    void stopAll();
    void beginActivity(Activity target, const QString &command);

    // view state
    void setCommandEnabled(bool enabled);
    void updateLinkLabel();
    void updateActivityLabel();
    void updateDeviceStateLabel();
    void updateRxCountLabel();
    void setHeaders();
    void appendLog(const QString &message, const QString &color);
    void note(const char *zh, const char *en);
    void appendSend(const QString &command);
    void writeSessionLog(const QString &direction, const QString &message);
    void openSessionLog(const QString &portName);
    void saveLogToFile();
    bool payloadArgument(QString *argument);
    void parseStatusLine(const QString &line);
    bool validDutyCycle();

    bool transmitting() const
    {
        return activity_ != Activity::Idle && activity_ != Activity::RxSubg && activity_ != Activity::RxG2;
    }
    bool receiving() const { return activity_ == Activity::RxSubg || activity_ == Activity::RxG2; }

    // connection card
    QComboBox *portCombo_ = nullptr;
    QPushButton *refreshButton_ = nullptr;
    QComboBox *baudCombo_ = nullptr;
    QPushButton *openButton_ = nullptr;
    QLabel *linkLabel_ = nullptr;
    QCheckBox *autoStatus_ = nullptr;
    QPushButton *helpButton_ = nullptr;
    QPushButton *statusButton_ = nullptr;

    // parameter card
    QDoubleSpinBox *subgFreq_ = nullptr;
    QSpinBox *subgPower_ = nullptr;
    QDoubleSpinBox *g2Freq_ = nullptr;
    QSpinBox *g2Power_ = nullptr;
    QComboBox *bwCombo_ = nullptr;
    QComboBox *sfCombo_ = nullptr;
    QPushButton *applySubg_ = nullptr;
    QPushButton *applyG2_ = nullptr;
    QPushButton *applyBwSf_ = nullptr;
    QLabel *deviceState_ = nullptr;

    // transmit card
    QPushButton *subgCw_ = nullptr;
    QPushButton *subgMod_ = nullptr;
    QPushButton *g2Cw_ = nullptr;
    QPushButton *g2Mod_ = nullptr;
    QPushButton *subgCwDuty_ = nullptr;
    QPushButton *subgModDuty_ = nullptr;
    QPushButton *g2CwDuty_ = nullptr;
    QPushButton *g2ModDuty_ = nullptr;
    QSpinBox *tonSpin_ = nullptr;
    QSpinBox *toffSpin_ = nullptr;
    QLineEdit *payloadEdit_ = nullptr;
    QPushButton *subgPacket_ = nullptr;
    QPushButton *g2Packet_ = nullptr;
    QPushButton *stopTxButton_ = nullptr;
    QPushButton *stopDutyButton_ = nullptr;
    QPushButton *stopAllButton_ = nullptr;
    QLabel *activityLabel_ = nullptr;

    // receive card
    QPushButton *startSubgRx_ = nullptr;
    QPushButton *startG2Rx_ = nullptr;
    QPushButton *stopRxButton_ = nullptr;
    QLabel *rxCountLabel_ = nullptr;
    QTableWidget *rxTable_ = nullptr;

    // log card
    QPlainTextEdit *logView_ = nullptr;
    QCheckBox *autoScroll_ = nullptr;
    QPushButton *clearLogButton_ = nullptr;
    QPushButton *saveLogButton_ = nullptr;

    // help card
    QTextBrowser *helpView_ = nullptr;

    QTabWidget *tabs_ = nullptr;

    // state
    QSerialPort port_;
    QQueue<QString> queue_;
    QTimer *promptTimer_ = nullptr;
    QByteArray pendingLine_;
    QStringList recentSent_;
    QElapsedTimer sentAt_;
    QVector<TextItem> texts_;
    StatusInfo status_;
    Activity activity_ = Activity::Idle;
    bool english_ = false;
    bool awaitingPrompt_ = false;
    bool collectingStatus_ = false;
    bool linkReady_ = false;
    bool promptWarned_ = false;
    int rxCount_ = 0;
    quint64 rxTotal_ = 0;
    QString preferredPort_;
    QFile *sessionLog_ = nullptr;
    QString sessionLogPath_;
};

#endif // LORAFORM_H
