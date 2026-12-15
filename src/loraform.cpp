#include "loraform.h"
#include "appdata.h"

#include <QAbstractButton>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFont>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QScrollBar>
#include <QSerialPortInfo>
#include <QSettings>
#include <QSpinBox>
#include <QSplitter>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextBrowser>
#include <QTextDocument>
#include <QTimer>
#include <QVBoxLayout>

namespace {

const int kPromptTimeoutMs = 1500;
const int kMaxTableRows = 400;
const int kMaxPayloadLength = 200;

const char *kColorPlain = "#2c3327";
const char *kColorSent = "#8a6a17";
const char *kColorNote = "#868d80";
const char *kColorOk = "#4a8a25";
const char *kColorFail = "#bf4331";
const char *kColorRx = "#2a6c9c";

QString settingsPath()
{
    return appDataDirectory() + QStringLiteral("/LoRaFcc.ini");
}

QStringList baudRates()
{
    QStringList list;
    list << QStringLiteral("115200") << QStringLiteral("9600") << QStringLiteral("57600")
         << QStringLiteral("230400") << QStringLiteral("460800") << QStringLiteral("921600");
    return list;
}

QStringList bandwidths()
{
    QStringList list;
    list << QStringLiteral("7.8") << QStringLiteral("10.4") << QStringLiteral("15.6")
         << QStringLiteral("20.8") << QStringLiteral("31.25") << QStringLiteral("41.7")
         << QStringLiteral("62.5") << QStringLiteral("125") << QStringLiteral("250")
         << QStringLiteral("500");
    return list;
}

QString loraStyleSheet()
{
    return QStringLiteral(
        "QWidget#loraPage{background:#f6f7f4;}"
        "QFrame#card{background:#ffffff;border:1px solid #e3e6dc;border-radius:10px;}"
        "QLabel#cardTitle{color:#20261a;font-weight:bold;font-size:16px;"
        "border-bottom:1px solid #eceee6;padding-bottom:6px;}"
        "QLabel#fieldLabel{color:#6c7466;font-size:15px;}"
        "QLabel#fieldStrong{color:#3d4a2c;font-size:15px;font-weight:bold;}"
        "QLabel#hintLabel{color:#8a9184;font-size:15px;}"
        "QLabel#linkLabel{font-size:15px;}"
        "QLineEdit,QSpinBox,QDoubleSpinBox{background:#ffffff;color:#242b1c;font-size:16px;"
        "border:1px solid #dcdfd4;border-radius:6px;min-height:34px;padding:2px 8px;"
        "selection-background-color:#dcefa9;selection-color:#242b1c;}"
        "QLineEdit:focus,QSpinBox:focus,QDoubleSpinBox:focus{border:1px solid #a9ce4e;}"
        "QComboBox{background:#ffffff;color:#242b1c;font-size:16px;border:1px solid #dcdfd4;"
        "border-radius:6px;min-height:34px;padding:2px 8px;}"
        "QComboBox:focus{border:1px solid #a9ce4e;}"
        "QComboBox::drop-down{border:0px;width:22px;}"
        "QComboBox QAbstractItemView{background:#ffffff;color:#242b1c;font-size:16px;"
        "border:1px solid #dcdfd4;selection-background-color:#eef7d4;selection-color:#242b1c;"
        "outline:0px;}"
        "QCheckBox{color:#4c5446;font-size:15px;}"
        "QCheckBox::indicator{width:16px;height:16px;border:1px solid #cdd2c4;"
        "border-radius:3px;background:#ffffff;}"
        "QCheckBox::indicator:checked{background:#c9f05a;border:1px solid #a9d64a;}"
        "QPushButton{background:#ffffff;color:#3a4232;font-size:16px;border:1px solid #dcdfd4;"
        "border-radius:6px;min-height:36px;padding:2px 14px;}"
        "QPushButton:hover{background:#f5f7ee;}"
        "QPushButton:pressed{background:#edf1e2;}"
        "QPushButton:disabled{background:#f7f8f3;color:#a9aea2;border-color:#e7e9e1;}"
        "QPushButton#txButton{background:#c9f05a;color:#23310b;border:1px solid #b6e33e;"
        "font-weight:bold;}"
        "QPushButton#txButton:hover{background:#d5f77b;}"
        "QPushButton#txButton:pressed{background:#bce34c;}"
        "QPushButton#txButton:disabled{background:#f2f5e8;color:#a9b18f;border-color:#e2e7d2;}"
        "QPushButton#stopButton{background:#ffffff;color:#b4433a;border:1px solid #e6c7c1;"
        "font-weight:bold;}"
        "QPushButton#stopButton:hover{background:#fdf1ef;}"
        "QPushButton#stopButton:pressed{background:#fae7e3;}"
        "QPushButton#stopButton:disabled{background:#f7f8f3;color:#c6b6b2;border-color:#eae7e1;}"
        "QPushButton#tinyButton{min-height:34px;padding:2px 12px;}"
        "QPlainTextEdit#logView{background:#fcfdf8;color:#2c3327;font-size:16px;"
        "border:1px solid #e3e6dc;border-radius:8px;padding:6px;"
        "selection-background-color:#e2f3bd;selection-color:#2c3327;}"
        "QTableWidget#rxTable{background:#ffffff;color:#2c3327;font-size:16px;"
        "border:1px solid #e3e6dc;border-radius:8px;gridline-color:#eef0e7;"
        "selection-background-color:#eef7d4;selection-color:#2c3327;}"
        "QTableWidget#rxTable QHeaderView::section{background:#f6f7f1;color:#5d6557;"
        "font-size:15px;border:0px;border-bottom:1px solid #e6e9df;padding:6px 8px;}"
        "QTableWidget#rxTable QTableCornerButton::section{background:#f6f7f1;border:0px;}"
        "QWidget#statusBar{background:#ffffff;border:1px solid #e3e6dc;border-radius:10px;}"
        "QTextBrowser#helpView{background:#ffffff;border:0px;padding:0px;}"
        "QTabWidget#loraTabs::pane{background:transparent;border:0px;}"
        "QTabWidget#loraTabs QStackedWidget{background:transparent;}"
        "QTabWidget#loraTabs QTabBar{background:transparent;}"
        "QTabWidget#loraTabs QTabBar::tab{background:transparent;color:#6d7466;font-size:16px;"
        "padding:11px 20px;margin-right:2px;border:0px;border-bottom:2px solid transparent;}"
        "QTabWidget#loraTabs QTabBar::tab:hover{color:#3a4232;}"
        "QTabWidget#loraTabs QTabBar::tab:selected{color:#4f7a12;font-weight:bold;"
        "border-bottom:2px solid #a9d64a;}");
}

} // namespace

LoRaForm::LoRaForm(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("loraPage"));
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet(loraStyleSheet());

    promptTimer_ = new QTimer(this);
    promptTimer_->setSingleShot(true);
    connect(promptTimer_, &QTimer::timeout, this, [this] {
        awaitingPrompt_ = false;
        if (!promptWarned_) {
            promptWarned_ = true;
            appendLog(QStringLiteral("[i] ")
                          + text("未等到 esp32> 提示符，改为按超时继续下发队列（只提示一次）。",
                                 "No esp32> prompt within the timeout; falling back to "
                                 "time-based dispatch (this note appears once)."),
                      QString::fromLatin1(kColorNote));
        }
        pump();
    });

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(10);

    root->addWidget(buildStatusBar());

    tabs_ = new QTabWidget;
    tabs_->setObjectName(QStringLiteral("loraTabs"));
    tabs_->setDocumentMode(true);

    // Short pages keep their card at its natural height instead of stretching it
    // over the whole tab; data pages fill the space.
    const auto page = [](QFrame *card, bool expand) {
        auto *wrapper = new QWidget;
        auto *layout = new QVBoxLayout(wrapper);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);
        layout->addWidget(card);
        if (!expand)
            layout->addStretch(1);
        return wrapper;
    };

    tabs_->addTab(page(buildConnectionCard(), false), QString());
    tabs_->addTab(page(buildParameterCard(), false), QString());
    tabs_->addTab(page(buildContinuousCard(), false), QString());
    tabs_->addTab(page(buildDutyCard(), false), QString());
    tabs_->addTab(page(buildPacketCard(), false), QString());
    tabs_->addTab(page(buildReceiveCard(), true), QString());
    tabs_->addTab(page(buildLogCard(), true), QString());
    tabs_->addTab(page(buildHelpCard(), true), QString());
    root->addWidget(tabs_, 1);

    // restore user preferences
    QSettings settings(settingsPath(), QSettings::IniFormat);
    preferredPort_ = settings.value(QStringLiteral("port")).toString();
    const QString baud = settings.value(QStringLiteral("baud")).toString();
    if (!baud.isEmpty())
        baudCombo_->setEditText(baud);
    const QString payload = settings.value(QStringLiteral("payload")).toString();
    if (!payload.isEmpty())
        payloadEdit_->setText(payload);
    autoStatus_->setChecked(settings.value(QStringLiteral("autoStatus"), true).toBool());

    connect(&port_, &QSerialPort::readyRead, this, [this] { readSerial(); });
#if QT_VERSION >= QT_VERSION_CHECK(5, 8, 0)
    // Qt 6 removed the old `error` signal overload; `errorOccurred` is the same thing.
    connect(&port_, &QSerialPort::errorOccurred,
            this, [this](QSerialPort::SerialPortError error) { handleSerialError(error); });
#else
    connect(&port_, static_cast<void (QSerialPort::*)(QSerialPort::SerialPortError)>(&QSerialPort::error),
            this, [this](QSerialPort::SerialPortError error) { handleSerialError(error); });
#endif

    setCommandEnabled(false);
    updateLinkLabel();
    updateActivityLabel();
    updateDeviceStateLabel();
    updateRxCountLabel();
    setHeaders();
    refreshPorts();
    setEnglish(english_);
}

LoRaForm::~LoRaForm()
{
    closePort();
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue(QStringLiteral("port"), portCombo_->currentData().toString());
    settings.setValue(QStringLiteral("baud"), baudCombo_->currentText());
    settings.setValue(QStringLiteral("payload"), payloadEdit_->text());
    settings.setValue(QStringLiteral("autoStatus"), autoStatus_->isChecked());
}

// ---------------------------------------------------------------- ui helpers

void LoRaForm::bindText(QObject *target, const char *zh, const char *en)
{
    TextItem item;
    item.target = target;
    item.zh = QString::fromUtf8(zh);
    item.en = QString::fromUtf8(en);
    texts_.append(item);
    if (auto *label = qobject_cast<QLabel *>(target))
        label->setText(english_ ? item.en : item.zh);
    else if (auto *button = qobject_cast<QAbstractButton *>(target))
        button->setText(english_ ? item.en : item.zh);
}

QString LoRaForm::text(const char *zh, const char *en) const
{
    return QString::fromUtf8(english_ ? en : zh);
}

LoRaForm::Card LoRaForm::makeCard(const char *zh, const char *en)
{
    Card card;
    card.frame = new QFrame(this);
    card.frame->setObjectName(QStringLiteral("card"));
    card.body = new QVBoxLayout(card.frame);
    card.body->setContentsMargins(16, 12, 16, 14);
    card.body->setSpacing(8);

    auto *title = new QLabel(card.frame);
    title->setObjectName(QStringLiteral("cardTitle"));
    bindText(title, zh, en);
    card.body->addWidget(title);
    return card;
}

QLabel *LoRaForm::fieldLabel(const char *zh, const char *en)
{
    auto *label = new QLabel;
    label->setObjectName(QStringLiteral("fieldLabel"));
    bindText(label, zh, en);
    return label;
}

QPushButton *LoRaForm::pushButton(const char *zh, const char *en, const char *styleName)
{
    auto *button = new QPushButton;
    if (styleName)
        button->setObjectName(QString::fromLatin1(styleName));
    button->setMinimumWidth(84);
    button->setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Fixed);
    bindText(button, zh, en);
    return button;
}

QFrame *LoRaForm::buildConnectionCard()
{
    Card card = makeCard("串口连接（选择 ESP32-S3 的 USB 口）",
                         "Serial port (pick the ESP32-S3 USB port)");

    auto *row = new QHBoxLayout;
    row->setSpacing(8);
    row->addWidget(fieldLabel("端口", "Port"));
    portCombo_ = new QComboBox;
    portCombo_->setMinimumWidth(400);
    portCombo_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    row->addWidget(portCombo_, 1);
    refreshButton_ = pushButton("刷新", "Refresh", "tinyButton");
    refreshButton_->setMinimumWidth(88);
    row->addWidget(refreshButton_);
    card.body->addLayout(row);

    auto *row2 = new QHBoxLayout;
    row2->setSpacing(8);
    row2->addWidget(fieldLabel("波特率", "Baud"));
    baudCombo_ = new QComboBox;
    baudCombo_->setEditable(true);
    baudCombo_->addItems(baudRates());
    baudCombo_->setEditText(QStringLiteral("115200"));
    baudCombo_->setMinimumWidth(132);
    row2->addWidget(baudCombo_);
    openButton_ = pushButton("打开", "Open", "txButton");
    openButton_->setMinimumWidth(104);
    row2->addWidget(openButton_);
    row2->addStretch(1);
    card.body->addLayout(row2);

    auto *row3 = new QHBoxLayout;
    row3->setSpacing(8);
    autoStatus_ = new QCheckBox;
    bindText(autoStatus_, "连接后自动发送 status", "Send status after connect");
    autoStatus_->setChecked(true);
    row3->addWidget(autoStatus_);
    row3->addStretch(1);
    helpButton_ = pushButton("帮助 help", "Help", "tinyButton");
    row3->addWidget(helpButton_);
    statusButton_ = pushButton("状态 status", "Status", "tinyButton");
    row3->addWidget(statusButton_);
    card.body->addLayout(row3);

    auto *hint = fieldLabel("插上 USB 后点「刷新」，下拉里会显示每个 COM 口对应的设备描述，选中后点「打开」。"
                            "USB Serial/JTAG 对波特率不敏感，115200 即可。",
                            "Plug in the USB cable and click Refresh; the list shows each COM port with its "
                            "device description. Pick one and click Open. USB Serial/JTAG ignores the baud "
                            "rate, so 115200 is fine.");
    hint->setObjectName(QStringLiteral("hintLabel"));
    hint->setWordWrap(true);
    card.body->addWidget(hint);
    card.body->addStretch(1);

    connect(refreshButton_, &QPushButton::clicked, this, [this] { refreshPorts(); });
    connect(openButton_, &QPushButton::clicked, this, [this] {
        if (port_.isOpen())
            closePort();
        else
            openPort();
    });
    connect(helpButton_, &QPushButton::clicked, this, [this] { sendCommand(QStringLiteral("help")); });
    connect(statusButton_, &QPushButton::clicked, this, [this] {
        sendCommand(QStringLiteral("status"));
    });

    return card.frame;
}

QWidget *LoRaForm::buildStatusBar()
{
    auto *bar = new QWidget;
    bar->setObjectName(QStringLiteral("statusBar"));

    auto *row = new QHBoxLayout(bar);
    row->setContentsMargins(16, 10, 16, 10);
    row->setSpacing(14);

    linkLabel_ = new QLabel;
    linkLabel_->setObjectName(QStringLiteral("linkLabel"));
    linkLabel_->setMinimumWidth(132);
    row->addWidget(linkLabel_);

    activityLabel_ = new QLabel;
    activityLabel_->setObjectName(QStringLiteral("hintLabel"));
    row->addWidget(activityLabel_, 1);

    stopAllButton_ = pushButton("停止发射 / 接收", "Stop TX / RX", "stopButton");
    stopAllButton_->setMinimumWidth(170);
    stopAllButton_->setToolTip(QStringLiteral("stop_tx / stop_rx"));
    row->addWidget(stopAllButton_);

    connect(stopAllButton_, &QPushButton::clicked, this, [this] { stopAll(); });

    return bar;
}

QFrame *LoRaForm::buildParameterCard()
{
    Card card = makeCard("射频参数（立刻保存；发射中会按新值重启）",
                         "RF parameters (saved at once; TX restarts on change)");

    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(6);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setColumnStretch(1, 1);
    grid->setColumnStretch(2, 1);

    auto *subgHead = new QLabel;
    subgHead->setObjectName(QStringLiteral("fieldStrong"));
    bindText(subgHead, "Sub-G · 863–928 MHz", "Sub-G · 863–928 MHz");
    auto *g2Head = new QLabel;
    g2Head->setObjectName(QStringLiteral("fieldStrong"));
    bindText(g2Head, "2.4G · 2400–2483.5 MHz", "2.4G · 2400–2483.5 MHz");
    grid->addWidget(subgHead, 0, 1);
    grid->addWidget(g2Head, 0, 2);

    grid->addWidget(fieldLabel("频率 MHz", "Frequency MHz"), 1, 0);
    subgFreq_ = new QDoubleSpinBox;
    subgFreq_->setDecimals(3);
    subgFreq_->setRange(863.0, 928.0);
    subgFreq_->setSingleStep(0.1);
    subgFreq_->setValue(915.23);
    subgFreq_->setSuffix(QStringLiteral(" MHz"));
    grid->addWidget(subgFreq_, 1, 1);
    g2Freq_ = new QDoubleSpinBox;
    g2Freq_->setDecimals(3);
    g2Freq_->setRange(2400.0, 2483.5);
    g2Freq_->setSingleStep(0.1);
    g2Freq_->setValue(2475.81);
    g2Freq_->setSuffix(QStringLiteral(" MHz"));
    grid->addWidget(g2Freq_, 1, 2);

    grid->addWidget(fieldLabel("功率 dBm", "Power dBm"), 2, 0);
    subgPower_ = new QSpinBox;
    subgPower_->setRange(-10, 22);
    subgPower_->setValue(22);
    subgPower_->setSuffix(QStringLiteral(" dBm"));
    grid->addWidget(subgPower_, 2, 1);
    g2Power_ = new QSpinBox;
    g2Power_->setRange(-18, 12);
    g2Power_->setValue(12);
    g2Power_->setSuffix(QStringLiteral(" dBm"));
    grid->addWidget(g2Power_, 2, 2);

    grid->addWidget(fieldLabel("带宽 / SF", "BW / SF"), 3, 0);
    auto *bwRow = new QWidget;
    auto *bwLayout = new QHBoxLayout(bwRow);
    bwLayout->setContentsMargins(0, 0, 0, 0);
    bwLayout->setSpacing(6);
    bwCombo_ = new QComboBox;
    bwCombo_->addItems(bandwidths());
    bwCombo_->setCurrentIndex(bandwidths().indexOf(QStringLiteral("125")));
    bwCombo_->setFixedWidth(132);
    bwLayout->addWidget(bwCombo_);
    bwLayout->addWidget(fieldLabel("kHz", "kHz"));
    bwLayout->addSpacing(10);
    bwLayout->addWidget(fieldLabel("SF", "SF"));
    sfCombo_ = new QComboBox;
    for (int sf = 5; sf <= 12; ++sf)
        sfCombo_->addItem(QString::number(sf), sf);
    sfCombo_->setCurrentIndex(sfCombo_->findData(7));
    sfCombo_->setFixedWidth(72);
    bwLayout->addWidget(sfCombo_);
    bwLayout->addStretch(1);
    grid->addWidget(bwRow, 3, 1, 1, 2);

    auto *applyRow = new QHBoxLayout;
    applyRow->setSpacing(8);
    applySubg_ = pushButton("应用 Sub-G", "Apply Sub-G", "txButton");
    applyG2_ = pushButton("应用 2.4G", "Apply 2.4G", "txButton");
    applyBwSf_ = pushButton("应用 BW/SF", "Apply BW/SF", "txButton");
    applyRow->addWidget(applySubg_);
    applyRow->addWidget(applyG2_);
    applyRow->addWidget(applyBwSf_);
    applyRow->addStretch(1);
    grid->addLayout(applyRow, 4, 0, 1, 3);

    card.body->addLayout(grid);

    deviceState_ = new QLabel;
    deviceState_->setObjectName(QStringLiteral("hintLabel"));
    deviceState_->setWordWrap(true);
    card.body->addWidget(deviceState_);

    connect(applySubg_, &QPushButton::clicked, this, [this] { applySubg(); });
    connect(applyG2_, &QPushButton::clicked, this, [this] { applyG2(); });
    connect(applyBwSf_, &QPushButton::clicked, this, [this] { applyBwSf(); });

    return card.frame;
}

QFrame *LoRaForm::buildContinuousCard()
{
    Card card = makeCard("连续发射（认证 / 频谱）",
                         "Continuous TX (certification / spectrum)");

    auto *row = new QHBoxLayout;
    row->setSpacing(8);
    subgCw_ = pushButton("Sub-G CW", "Sub-G CW", "txButton");
    subgCw_->setToolTip(QStringLiteral("start_subg_cw"));
    subgMod_ = pushButton("Sub-G MOD", "Sub-G MOD", "txButton");
    subgMod_->setToolTip(QStringLiteral("start_subg_mod"));
    g2Cw_ = pushButton("2.4G CW", "2.4G CW", "txButton");
    g2Cw_->setToolTip(QStringLiteral("start_2g4_cw"));
    g2Mod_ = pushButton("2.4G MOD", "2.4G MOD", "txButton");
    g2Mod_->setToolTip(QStringLiteral("start_2g4_mod"));
    row->addWidget(subgCw_);
    row->addWidget(subgMod_);
    row->addWidget(g2Cw_);
    row->addWidget(g2Mod_);
    row->addStretch(1);
    stopTxButton_ = pushButton("停止发射", "Stop TX", "stopButton");
    stopTxButton_->setToolTip(QStringLiteral("stop_tx"));
    row->addWidget(stopTxButton_);
    card.body->addLayout(row);

    auto *hint = fieldLabel("CW = 单载波，用于测功率和看频谱；MOD = 无限前导调制。"
                            "停止发送 stop_tx，切到别的模式前也会自动停。",
                            "CW = unmodulated carrier for power and spectrum checks; MOD = infinite preamble. "
                            "Stop sends stop_tx; switching modes stops the current one first.");
    hint->setObjectName(QStringLiteral("hintLabel"));
    hint->setWordWrap(true);
    card.body->addWidget(hint);
    card.body->addStretch(1);

    connect(subgCw_, &QPushButton::clicked, this, [this] { startContinuous(true, true); });
    connect(subgMod_, &QPushButton::clicked, this, [this] { startContinuous(true, false); });
    connect(g2Cw_, &QPushButton::clicked, this, [this] { startContinuous(false, true); });
    connect(g2Mod_, &QPushButton::clicked, this, [this] { startContinuous(false, false); });
    connect(stopTxButton_, &QPushButton::clicked, this, [this] { stopTx(); });

    return card.frame;
}

QFrame *LoRaForm::buildDutyCard()
{
    Card card = makeCard("占空比发射（Duty cycle）", "Duty-cycle TX");

    auto *row = new QHBoxLayout;
    row->setSpacing(8);
    row->addWidget(fieldLabel("Ton", "Ton"));
    tonSpin_ = new QSpinBox;
    tonSpin_->setRange(100, 999900);
    tonSpin_->setSingleStep(10);
    tonSpin_->setValue(480);
    tonSpin_->setSuffix(QStringLiteral(" us"));
    tonSpin_->setMinimumWidth(132);
    row->addWidget(tonSpin_);
    row->addWidget(fieldLabel("Toff", "Toff"));
    toffSpin_ = new QSpinBox;
    toffSpin_->setRange(100, 999900);
    toffSpin_->setSingleStep(10);
    toffSpin_->setValue(800);
    toffSpin_->setSuffix(QStringLiteral(" us"));
    toffSpin_->setMinimumWidth(132);
    row->addWidget(toffSpin_);
    auto *percent = new QLabel;
    percent->setObjectName(QStringLiteral("fieldStrong"));
    row->addWidget(percent);
    row->addStretch(1);
    card.body->addLayout(row);

    const auto refreshPercent = [percent, this] {
        const double ton = tonSpin_->value();
        const double toff = toffSpin_->value();
        const double duty = (ton + toff) > 0.0 ? ton * 100.0 / (ton + toff) : 0.0;
        percent->setText(QStringLiteral("D = %1 %").arg(duty, 0, 'f', 1));
    };
    connect(tonSpin_, static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged), this,
            [refreshPercent](int) { refreshPercent(); });
    connect(toffSpin_, static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged), this,
            [refreshPercent](int) { refreshPercent(); });
    refreshPercent();

    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(8);
    subgCwDuty_ = pushButton("Sub-G CW", "Sub-G CW", "txButton");
    subgCwDuty_->setToolTip(QStringLiteral("start_subg_cw_duty [ton toff]"));
    subgModDuty_ = pushButton("Sub-G MOD", "Sub-G MOD", "txButton");
    subgModDuty_->setToolTip(QStringLiteral("start_subg_mod_duty [ton toff]"));
    g2CwDuty_ = pushButton("2.4G CW", "2.4G CW", "txButton");
    g2CwDuty_->setToolTip(QStringLiteral("start_2g4_cw_duty [ton toff]"));
    g2ModDuty_ = pushButton("2.4G MOD", "2.4G MOD", "txButton");
    g2ModDuty_->setToolTip(QStringLiteral("start_2g4_mod_duty [ton toff]"));
    buttons->addWidget(subgCwDuty_);
    buttons->addWidget(subgModDuty_);
    buttons->addWidget(g2CwDuty_);
    buttons->addWidget(g2ModDuty_);
    buttons->addStretch(1);
    stopDutyButton_ = pushButton("停止发射", "Stop TX", "stopButton");
    stopDutyButton_->setToolTip(QStringLiteral("stop_tx"));
    buttons->addWidget(stopDutyButton_);
    card.body->addLayout(buttons);

    auto *hint = fieldLabel("Ton / Toff 单位 us，各 ≥100 且 Ton+Toff ≤ 1000000。"
                            "停止发送 stop_tx。",
                            "Ton and Toff are microseconds, each >=100 and Ton+Toff <= 1000000. "
                            "Stop sends stop_tx.");
    hint->setObjectName(QStringLiteral("hintLabel"));
    hint->setWordWrap(true);
    card.body->addWidget(hint);
    card.body->addStretch(1);

    connect(subgCwDuty_, &QPushButton::clicked, this, [this] { startDuty(true, true); });
    connect(subgModDuty_, &QPushButton::clicked, this, [this] { startDuty(true, false); });
    connect(g2CwDuty_, &QPushButton::clicked, this, [this] { startDuty(false, true); });
    connect(g2ModDuty_, &QPushButton::clicked, this, [this] { startDuty(false, false); });
    connect(stopDutyButton_, &QPushButton::clicked, this, [this] { stopTx(); });

    return card.frame;
}

QFrame *LoRaForm::buildPacketCard()
{
    Card card = makeCard("单包发射", "Single packet TX");

    auto *row = new QHBoxLayout;
    row->setSpacing(8);
    row->addWidget(fieldLabel("载荷", "Payload"));
    payloadEdit_ = new QLineEdit;
    payloadEdit_->setPlaceholderText(text("留空则固件发送 \"FCC\"", "Empty sends \"FCC\""));
    payloadEdit_->setMaxLength(kMaxPayloadLength);
    payloadEdit_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    payloadEdit_->setMinimumWidth(360);
    row->addWidget(payloadEdit_, 1);
    subgPacket_ = pushButton("Sub-G 发包", "Sub-G TX", "txButton");
    subgPacket_->setToolTip(QStringLiteral("tx_subg_pkt [text]"));
    g2Packet_ = pushButton("2.4G 发包", "2.4G TX", "txButton");
    g2Packet_->setToolTip(QStringLiteral("tx_2g4_pkt [text]"));
    row->addWidget(subgPacket_);
    row->addWidget(g2Packet_);
    card.body->addLayout(row);

    auto *hint = fieldLabel("载荷只支持可打印 ASCII，最长 200 字符；留空时固件发送默认的 \"FCC\"。",
                            "Payload is printable ASCII up to 200 characters; leave it empty and the "
                            "firmware sends the default \"FCC\".");
    hint->setObjectName(QStringLiteral("hintLabel"));
    hint->setWordWrap(true);
    card.body->addWidget(hint);
    card.body->addStretch(1);

    connect(subgPacket_, &QPushButton::clicked, this, [this] { sendPacket(true); });
    connect(g2Packet_, &QPushButton::clicked, this, [this] { sendPacket(false); });

    return card.frame;
}

QFrame *LoRaForm::buildReceiveCard()
{
    Card card = makeCard("接收 / 互通", "Receive / link test");

    auto *row = new QHBoxLayout;
    row->setSpacing(8);
    startSubgRx_ = pushButton("开始 Sub-G 接收", "Start Sub-G RX", "txButton");
    startSubgRx_->setToolTip(QStringLiteral("start_subg_rx"));
    startG2Rx_ = pushButton("开始 2.4G 接收", "Start 2.4G RX", "txButton");
    startG2Rx_->setToolTip(QStringLiteral("start_2g4_rx"));
    stopRxButton_ = pushButton("停止接收", "Stop RX", "stopButton");
    stopRxButton_->setToolTip(QStringLiteral("stop_rx"));
    row->addWidget(startSubgRx_);
    row->addWidget(startG2Rx_);
    row->addWidget(stopRxButton_);
    row->addStretch(1);
    rxCountLabel_ = new QLabel;
    rxCountLabel_->setObjectName(QStringLiteral("fieldLabel"));
    row->addWidget(rxCountLabel_);
    card.body->addLayout(row);

    rxTable_ = new QTableWidget(0, 5);
    rxTable_->setObjectName(QStringLiteral("rxTable"));
    rxTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    rxTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    rxTable_->setAlternatingRowColors(false);
    rxTable_->verticalHeader()->setVisible(false);
    rxTable_->verticalHeader()->setDefaultSectionSize(22);
    rxTable_->horizontalHeader()->setStretchLastSection(true);
    rxTable_->horizontalHeader()->setHighlightSections(false);
    rxTable_->setShowGrid(true);
    card.body->addWidget(rxTable_, 1);

    connect(startSubgRx_, &QPushButton::clicked, this,
            [this] { beginActivity(Activity::RxSubg, QStringLiteral("start_subg_rx")); });
    connect(startG2Rx_, &QPushButton::clicked, this,
            [this] { beginActivity(Activity::RxG2, QStringLiteral("start_2g4_rx")); });
    connect(stopRxButton_, &QPushButton::clicked, this, [this] { stopRx(); });

    return card.frame;
}

QFrame *LoRaForm::buildLogCard()
{
    Card card = makeCard("原始串口日志", "Raw serial log");

    auto *row = new QHBoxLayout;
    row->setSpacing(8);
    auto *hint = fieldLabel("发送以 \\n 结尾，固件以 esp32> 表示完成",
                            "Sent lines end with \\n; esp32> marks completion");
    row->addWidget(hint);
    row->addStretch(1);
    autoScroll_ = new QCheckBox;
    bindText(autoScroll_, "自动滚动", "Auto scroll");
    autoScroll_->setChecked(true);
    row->addWidget(autoScroll_);
    clearLogButton_ = pushButton("清空", "Clear", "tinyButton");
    saveLogButton_ = pushButton("保存日志", "Save log", "tinyButton");
    row->addWidget(clearLogButton_);
    row->addWidget(saveLogButton_);
    card.body->addLayout(row);

    logView_ = new QPlainTextEdit;
    logView_->setObjectName(QStringLiteral("logView"));
    logView_->setReadOnly(true);
    logView_->setMaximumBlockCount(4000);
    logView_->setLineWrapMode(QPlainTextEdit::NoWrap);
    logView_->setFont(QFont(QStringLiteral("Consolas"), 12));
    card.body->addWidget(logView_, 1);

    connect(clearLogButton_, &QPushButton::clicked, this, [this] {
        logView_->clear();
        rxTable_->setRowCount(0);
        rxCount_ = 0;
        updateRxCountLabel();
    });
    connect(saveLogButton_, &QPushButton::clicked, this, [this] { saveLogToFile(); });

    return card.frame;
}

QFrame *LoRaForm::buildHelpCard()
{
    Card card = makeCard("使用说明（指令与操作方式）", "Help (commands and how to use)");

    helpView_ = new QTextBrowser;
    helpView_->setObjectName(QStringLiteral("helpView"));
    helpView_->setOpenExternalLinks(false);
    helpView_->setFrameShape(QFrame::NoFrame);
    helpView_->document()->setDocumentMargin(2);
    helpView_->setHtml(helpHtml());
    card.body->addWidget(helpView_, 1);

    return card.frame;
}

QString LoRaForm::helpHtml() const
{
    struct Row {
        const char *cmd;
        const char *param;
        const char *zh;
        const char *en;
    };
    static const Row rows[] = {
        {"help", "—", "打印固件帮助信息", "Print firmware help"},
        {"status", "—", "打印当前频点、功率、BW、SF 与 TX/RX 状态",
         "Print frequency, power, BW, SF and TX/RX state"},
        {"stop_tx", "—", "停止发射，回到 standby", "Stop TX, back to standby"},
        {"stop_rx", "—", "停止接收，回到 standby", "Stop RX, back to standby"},
        {"start_subg_cw", "—", "Sub-G 单载波连续发射（测功率 / 看频谱）",
         "Sub-G CW continuous TX (power / spectrum)"},
        {"start_subg_mod", "—", "Sub-G 无限前导调制连续发射",
         "Sub-G modulated infinite-preamble TX"},
        {"start_2g4_cw", "—", "2.4G 单载波连续发射", "2.4G CW continuous TX"},
        {"start_2g4_mod", "—", "2.4G 无限前导调制连续发射",
         "2.4G modulated infinite-preamble TX"},
        {"start_subg_cw_duty", "[ton toff]", "Sub-G CW 占空比发射，us，各 ≥100、和 ≤1000000",
         "Sub-G CW duty TX, us, each >=100, sum <=1000000"},
        {"start_subg_mod_duty", "[ton toff]", "Sub-G MOD 占空比发射", "Sub-G MOD duty TX"},
        {"start_2g4_cw_duty", "[ton toff]", "2.4G CW 占空比发射", "2.4G CW duty TX"},
        {"start_2g4_mod_duty", "[ton toff]", "2.4G MOD 占空比发射", "2.4G MOD duty TX"},
        {"tx_subg_pkt", "[text]", "发一包；不带参数时发送 \"FCC\"",
         "Send one packet; without an argument it sends \"FCC\""},
        {"tx_2g4_pkt", "[text]", "同上，2.4G 频段", "Same, on 2.4G"},
        {"start_subg_rx", "—", "连续接收，串口刷 RX #n RSSI/SNR/payload",
         "Continuous RX, prints RX #n RSSI/SNR/payload"},
        {"start_2g4_rx", "—", "连续接收，2.4G 频段", "Continuous RX on 2.4G"},
        {"set_subg_freq", "<MHz>", "Sub-G 频点，863.0 – 928.0", "Sub-G frequency, 863.0 - 928.0"},
        {"set_2g4_freq", "<MHz>", "2.4G 频点，2400.0 – 2483.5", "2.4G frequency, 2400.0 - 2483.5"},
        {"set_subg_power", "<dBm>", "Sub-G 功率，−10 – 22", "Sub-G power, -10 - 22"},
        {"set_2g4_power", "<dBm>", "2.4G 功率，−18 – 12", "2.4G power, -18 - 12"},
        {"set_bw", "<kHz>", "带宽 7.8 – 500，就近映射到芯片档位",
         "Bandwidth 7.8 - 500, snapped to the chip step"},
        {"set_sf", "<5..12>", "扩频因子 5 – 12", "Spreading factor 5 - 12"},
    };

    QString cmdTable;
    cmdTable += QStringLiteral(
        "<tr bgcolor=\"#f6f7f1\">"
        "<td width=\"38%\" style=\"padding:4px 6px;border-bottom:1px solid #e6e9df;\">"
        "<b>%1</b></td>"
        "<td width=\"62%\" style=\"padding:4px 6px;border-bottom:1px solid #e6e9df;\">"
        "<b>%2</b></td></tr>")
        .arg(text("指令", "Command"), text("说明", "Description"));
    const int rowCount = static_cast<int>(sizeof(rows) / sizeof(rows[0]));
    for (int i = 0; i < rowCount; ++i) {
        const Row &row = rows[i];
        const QString param = QString::fromUtf8(row.param);
        QString signature = QStringLiteral(
                                "<span style=\"font-family:Consolas,monospace;color:#3d4a2c;\">%1</span>")
                                .arg(QString::fromLatin1(row.cmd));
        if (param != QStringLiteral("—"))
            signature += QStringLiteral(
                             " <span style=\"font-family:Consolas,monospace;color:#8a9184;\">%1</span>")
                             .arg(param);
        cmdTable += QStringLiteral(
                        "<tr bgcolor=\"%3\">"
                        "<td style=\"padding:4px 6px;border-bottom:1px solid #eef0e7;\">%1</td>"
                        "<td style=\"padding:4px 6px;border-bottom:1px solid #eef0e7;\">%2</td></tr>")
                        .arg(signature,
                             QString::fromUtf8(english_ ? row.en : row.zh),
                             (i % 2) ? QStringLiteral("#fafbf6") : QStringLiteral("#ffffff"));
    }

    struct PageRow {
        const char *zhPage;
        const char *enPage;
        const char *zhUse;
        const char *enUse;
    };
    static const PageRow pages[] = {
        {"串口连接", "Serial", "选口、开关串口、help / status", "Pick port, open/close, help / status"},
        {"射频参数", "RF params", "频率、功率、BW、SF，点「应用」下发 set_*",
         "Frequency, power, BW, SF; Apply sends set_*"},
        {"连续发射", "CW / MOD", "CW 与 MOD 连续发射，测功率与频谱",
         "CW and MOD continuous TX for power and spectrum"},
        {"占空比", "Duty", "Ton / Toff 循环发射，测占空比", "Ton / Toff gated TX for duty cycle"},
        {"单包", "Packet", "发一包数据，验证互通", "Send one packet to check the link"},
        {"接收", "Receive", "连续收包，解析 RSSI / SNR 到表格",
         "Continuous RX, RSSI / SNR parsed into the table"},
        {"日志", "Log", "原始收发记录，可清空 / 保存", "Raw traffic, clear / save"},
        {"使用说明", "Help", "本页", "This page"},
    };

    QString pageTable;
    pageTable += QStringLiteral(
        "<tr bgcolor=\"#f6f7f1\">"
        "<td width=\"26%\" style=\"padding:4px 6px;border-bottom:1px solid #e6e9df;\">"
        "<b>%1</b></td>"
        "<td width=\"74%\" style=\"padding:4px 6px;border-bottom:1px solid #e6e9df;\">"
        "<b>%2</b></td></tr>")
        .arg(text("页面", "Page"), text("用途", "What it does"));
    const int pageCount = static_cast<int>(sizeof(pages) / sizeof(pages[0]));
    for (int i = 0; i < pageCount; ++i) {
        const PageRow &row = pages[i];
        pageTable += QStringLiteral(
                         "<tr bgcolor=\"%3\">"
                         "<td width=\"26%\" style=\"padding:4px 6px;border-bottom:1px solid #eef0e7;\">"
                         "%1</td>"
                         "<td width=\"74%\" style=\"padding:4px 6px;border-bottom:1px solid #eef0e7;"
                         "color:#6c7466;\">%2</td></tr>")
                         .arg(QString::fromUtf8(english_ ? row.enPage : row.zhPage),
                              QString::fromUtf8(english_ ? row.enUse : row.zhUse),
                              (i % 2) ? QStringLiteral("#fafbf6") : QStringLiteral("#ffffff"));
    }

    const QString section = QStringLiteral(
        "<p style=\"font-size:17px;font-weight:bold;color:#4f7a12;\">%1</p>");
    const QString body = QStringLiteral("<p>%1</p>");
    const QString bullet = QStringLiteral("<li>%1</li>");

    QString html;
    html += QStringLiteral("<div style=\"font-size:16px;color:#2c3327;\">");
    html += QStringLiteral("<p style=\"font-size:19px;font-weight:bold;color:#20261a;\">%1</p>")
                .arg(text("使用说明 · Meshnology LoRa FCC 上位机",
                          "How to use · Meshnology LoRa FCC tool"));
    html += QStringLiteral("<p style=\"color:#8a9184;\">%1</p>")
                .arg(text("ESP32-S3（固件 m19_lora_fcc / w15_lora_fcc / w16_lora_fcc）通过 "
                          "USB Serial/JTAG 以纯文本行通信。上位机只下发文本指令，不使用二进制帧。",
                          "The ESP32-S3 (firmware m19_lora_fcc / w15_lora_fcc / w16_lora_fcc) talks "
                          "over USB Serial/JTAG with plain text lines. The tool only sends text "
                          "commands, no binary framing."));

    // 1 · connection
    html += section.arg(text("1 · 连接", "1 · Connect"));
    html += QStringLiteral("<ol>");
    html += bullet.arg(text("用 USB 线连接 ESP32-S3 的 <b>USB Serial/JTAG</b> 口，系统会多出一个 COM 口。",
                            "Connect the USB cable to the ESP32-S3 <b>USB Serial/JTAG</b> port; a new "
                            "COM port shows up."));
    html += bullet.arg(text("在「串口连接」页点「刷新」，下拉里选带 Espressif / JTAG 字样的那个口"
                            "（识别到的会自动排在最前）。",
                            "On the Serial page click Refresh and pick the port whose description "
                            "mentions Espressif / JTAG (it is listed first when detected)."));
    html += bullet.arg(text("波特率保持 115200（USB-JTAG 对波特率不敏感），点「打开」。"
                            "状态条变成绿色「● 就绪 esp32&gt;」即链路正常。",
                            "Keep the baud rate at 115200 (USB-JTAG ignores it) and click Open. When "
                            "the status bar turns green with \u201c\u25cf Ready esp32&gt;\u201d the link is up."));
    html += bullet.arg(text("需要读当前参数时点「状态 status」；勾选「连接后自动发送 status」"
                            "可在打开串口时自动读一次。",
                            "Click Status to read the current settings, or tick \u201csend status after "
                            "connect\u201d to read them right after opening."));
    html += QStringLiteral("</ol>");

    // 2 · pages
    html += section.arg(text("2 · 页面分工", "2 · What each page does"));
    html += QStringLiteral("<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\">%1</table>")
                .arg(pageTable);

    // 3 · commands
    html += section.arg(text("3 · 指令一览（按钮只发这些）", "3 · Command reference"));
    html += QStringLiteral("<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\">%1</table>")
                .arg(cmdTable);

    // 4 · defaults
    html += section.arg(text("4 · 上电默认参数", "4 · Power-on defaults"));
    html += body.arg(text("Sub-G 915.230 MHz / 22 dBm，2.4G 2475.81 MHz / 12 dBm，BW 125 kHz，SF 7，"
                          "Duty Ton 480 us / Toff 800 us。包模式 CR 4/5、前导 8、Sync 0x12、CRC on "
                          "由固件固定，上位机不可改。",
                          "Sub-G 915.230 MHz / 22 dBm, 2.4G 2475.81 MHz / 12 dBm, BW 125 kHz, SF 7, "
                          "duty Ton 480 us / Toff 800 us. Packet mode (CR 4/5, preamble 8, Sync 0x12, "
                          "CRC on) is fixed in the firmware."));
    html += body.arg(text("<b>与厂测互通前</b>先在「射频参数」把 SF 改成 12 再点「应用 BW/SF」，"
                          "两端 BW / SF 必须一致，否则收不到包。",
                          "<b>Before interoperating with the factory test</b>, set SF to 12 on the RF "
                          "params page and click Apply BW/SF. Both ends must use the same BW / SF, "
                          "otherwise nothing is received."));

    // 5 · rules
    html += section.arg(text("5 · 操作要点", "5 · Rules of thumb"));
    html += QStringLiteral("<ul>");
    html += bullet.arg(text("同一时刻只允许一种射频活动；切换模式会先自动补一条 stop_tx / stop_rx。",
                            "Only one radio activity at a time; switching modes sends stop_tx / stop_rx "
                            "first."));
    html += bullet.arg(text("关闭串口或退出程序时若仍在发射 / 接收，会先补一条停止指令，"
                            "避免 CW 一直留在空中。",
                            "If TX or RX is still running when the port closes or the tool exits, a stop "
                            "command is sent first so no carrier is left on air."));
    html += bullet.arg(text("set_* 立即生效，但只改运行参数，掉电恢复默认；要掉电保存需固件写 NVS。",
                            "set_* takes effect at once but only changes the running values; they revert "
                            "after power-off unless the firmware stores them in NVS."));
    html += bullet.arg(text("收包行 RX #n RSSI=-85 SNR=8.5 len=3 payload=\"FCC\" 会自动解析进「接收」"
                            "表格，原始行同时留在「日志」。",
                            "Lines like RX #n RSSI=-85 SNR=8.5 len=3 payload=\"FCC\" are parsed into the "
                            "Receive table; the raw line stays in the Log."));
    html += bullet.arg(text("每次打开串口都会在 Data/lora_&lt;COM&gt;_&lt;时间&gt;.log 里实时写一份记录。",
                            "Every session is written live to Data/lora_&lt;COM&gt;_&lt;time&gt;.log."));
    html += QStringLiteral("</ul>");

    // 6 · troubleshooting
    html += section.arg(text("6 · 常见问题", "6 · Troubleshooting"));
    html += QStringLiteral("<ul>");
    html += bullet.arg(text("打不开串口：COM 口被别的程序占用，或驱动没装（CH343 / CP210x）。",
                            "Cannot open the port: another program holds it, or the driver is missing "
                            "(CH343 / CP210x)."));
    html += bullet.arg(text("一直停在「已打开 · 等提示符」：多半选到了 UART 口，换 USB Serial/JTAG 口再试。",
                            "Stuck at \u201cOpen \u00b7 waiting\u201d: you probably picked the UART port; "
                            "use the USB Serial/JTAG port instead."));
    html += bullet.arg(text("收不到包：两端 BW / SF / 频点不一致，或功率与距离不足。",
                            "Nothing received: BW / SF / frequency differ between the two ends, or power "
                            "and distance are not enough."));
    html += bullet.arg(text("实测功率与设置不符：先点 status 确认当前值，再排查线损与仪表。",
                            "Measured power differs from the setting: confirm the value with status, then "
                            "check cable loss and the instrument."));
    html += QStringLiteral("</ul>");

    html += QStringLiteral("</div>");
    return html;
}

// ------------------------------------------------------------- serial layer
void LoRaForm::refreshPorts()
{
    const QString previous = portCombo_->currentData().toString();
    portCombo_->clear();

    const QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();

    // The ESP32-S3 exposes a USB Serial/JTAG interface; show it first so the
    // obvious device is selected by default.
    const auto isEspPort = [](const QSerialPortInfo &info) {
        const QString identity = info.description() + QLatin1Char(' ') + info.manufacturer();
        return info.vendorIdentifier() == 0x303A
               || identity.contains(QStringLiteral("JTAG"), Qt::CaseInsensitive)
               || identity.contains(QStringLiteral("Espressif"), Qt::CaseInsensitive);
    };
    QList<QSerialPortInfo> ordered;
    for (int i = 0; i < ports.size(); ++i) {
        if (isEspPort(ports.at(i)))
            ordered << ports.at(i);
    }
    for (int i = 0; i < ports.size(); ++i) {
        if (!isEspPort(ports.at(i)))
            ordered << ports.at(i);
    }

    for (int i = 0; i < ordered.size(); ++i) {
        const QSerialPortInfo &info = ordered.at(i);
        QString label = info.portName();
        if (!info.description().isEmpty())
            label += QStringLiteral("   ·   ") + info.description();
        if (!info.manufacturer().isEmpty() && info.manufacturer() != info.description())
            label += QStringLiteral("  (") + info.manufacturer() + QLatin1Char(')');
        portCombo_->addItem(label, info.portName());
        portCombo_->setItemData(i, label, Qt::ToolTipRole);
    }
    if (ordered.isEmpty())
        portCombo_->addItem(text("（未发现串口：插好 USB 后点「刷新」）",
                                 "(no port found: plug in the USB cable, then Refresh)"),
                            QString());

    const QString wanted = previous.isEmpty() ? preferredPort_ : previous;
    if (!wanted.isEmpty()) {
        const int index = portCombo_->findData(wanted);
        if (index >= 0)
            portCombo_->setCurrentIndex(index);
    }
    setCommandEnabled(port_.isOpen());
}

void LoRaForm::openPort()
{
    if (port_.isOpen())
        return;

    const QString name = portCombo_->currentData().toString();
    if (name.isEmpty()) {
        note("未选择串口。请确认 ESP32-S3 已连接并点击「刷新」。",
             "No serial port selected. Check the ESP32-S3 connection and click Refresh.");
        return;
    }

    bool ok = false;
    int baud = baudCombo_->currentText().toInt(&ok);
    if (!ok || baud <= 0) {
        baud = 115200;
        baudCombo_->setEditText(QStringLiteral("115200"));
    }

    port_.setPortName(name);
    port_.setBaudRate(baud);
    port_.setDataBits(QSerialPort::Data8);
    port_.setParity(QSerialPort::NoParity);
    port_.setStopBits(QSerialPort::OneStop);
    port_.setFlowControl(QSerialPort::NoFlowControl);

    if (!port_.open(QIODevice::ReadWrite)) {
        appendLog(QStringLiteral("[x] ")
                      + text("打开失败：", "Open failed: ") + port_.errorString(),
                  QString::fromLatin1(kColorFail));
        return;
    }

    // USB Serial/JTAG ignores modem lines; keep them deasserted so the
    // ESP32-S3 is not pushed into the USB-JTAG reset/boot sequence.
    port_.setDataTerminalReady(false);
    port_.setRequestToSend(false);

    queue_.clear();
    pendingLine_.clear();
    recentSent_.clear();
    sentAt_.invalidate();
    status_.clear();
    activity_ = Activity::Idle;
    linkReady_ = false;
    promptWarned_ = false;
    rxTotal_ = 0;

    openSessionLog(name);
    openButton_->setText(text("关闭", "Close"));
    portCombo_->setEnabled(false);
    refreshButton_->setEnabled(false);
    baudCombo_->setEnabled(false);
    setCommandEnabled(true);
    updateLinkLabel();
    updateActivityLabel();
    updateDeviceStateLabel();
    updateRxCountLabel();

    appendLog(QStringLiteral("[i] ")
                  + text("已打开 ", "Opened ") + name + QStringLiteral(" @ ")
                  + QString::number(baud)
                  + text("，等待 Ready / esp32> 提示符。",
                         " - waiting for the Ready banner or esp32> prompt."),
              QString::fromLatin1(kColorNote));

    if (autoStatus_->isChecked()) {
        QTimer::singleShot(900, this, [this] {
            if (port_.isOpen())
                sendCommand(QStringLiteral("status"));
        });
    }
}

void LoRaForm::closePort()
{
    if (!port_.isOpen())
        return;

    // Never leave the radio transmitting after the tool lets go of the port.
    if (transmitting())
        writeRaw(QStringLiteral("stop_tx"));
    else if (receiving())
        writeRaw(QStringLiteral("stop_rx"));
    port_.waitForBytesWritten(250);
    port_.close();

    queue_.clear();
    pendingLine_.clear();
    awaitingPrompt_ = false;
    if (promptTimer_)
        promptTimer_->stop();
    collectingStatus_ = false;
    activity_ = Activity::Idle;
    linkReady_ = false;

    if (sessionLog_) {
        sessionLog_->close();
        delete sessionLog_;
        sessionLog_ = nullptr;
    }

    openButton_->setText(text("打开", "Open"));
    portCombo_->setEnabled(true);
    refreshButton_->setEnabled(true);
    baudCombo_->setEnabled(true);
    setCommandEnabled(false);
    updateLinkLabel();
    updateActivityLabel();
    appendLog(QStringLiteral("[i] ") + text("串口已关闭。", "Serial port closed."),
              QString::fromLatin1(kColorNote));
}

void LoRaForm::handleSerialError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError)
        return;

    appendLog(QStringLiteral("[x] ")
                  + text("串口错误：", "Serial error: ") + port_.errorString(),
              QString::fromLatin1(kColorFail));

    if (error == QSerialPort::ResourceError || error == QSerialPort::PermissionError) {
        if (port_.isOpen())
            closePort();
        note("设备已断开，请检查 USB 线缆后重新打开串口。",
             "The device disappeared. Check the USB cable and open the port again.");
    }
}

void LoRaForm::readSerial()
{
    const QByteArray data = port_.readAll();
    if (data.isEmpty())
        return;

    pendingLine_.append(data);
    if (pendingLine_.size() > 65536)
        pendingLine_ = pendingLine_.right(4096);

    for (;;) {
        const int newline = pendingLine_.indexOf('\n');
        const int prompt = pendingLine_.indexOf("esp32>");
        if (newline < 0 && prompt < 0)
            break;

        if (prompt >= 0 && (newline < 0 || prompt < newline)) {
            const QByteArray line = pendingLine_.left(prompt);
            pendingLine_.remove(0, prompt + 6);
            if (!line.trimmed().isEmpty())
                ingestLine(line);
            handlePrompt();
        } else {
            const QByteArray line = pendingLine_.left(newline);
            pendingLine_.remove(0, newline + 1);
            if (!line.trimmed().isEmpty())
                ingestLine(line);
        }
    }
}

void LoRaForm::ingestLine(const QByteArray &line)
{
    QString lineText = QString::fromUtf8(line).trimmed();
    if (lineText.isEmpty())
        return;

    // The firmware echoes typed characters; drop the command echo. When the
    // echo arrived without a line break the result may be glued to it, so only
    // strip the prefix when what follows is clearly a result token.
    if (sentAt_.isValid() && sentAt_.elapsed() < 5000) {
        if (recentSent_.contains(lineText))
            return;
        for (int i = 0; i < recentSent_.size(); ++i) {
            const QString &command = recentSent_.at(i);
            if (!lineText.startsWith(command))
                continue;
            const QString rest = lineText.mid(command.size()).trimmed();
            if (rest.isEmpty())
                return;
            if (rest.startsWith(QStringLiteral("->")) || rest.startsWith(QStringLiteral("failed"))
                || rest.startsWith(QStringLiteral("ESP_"))) {
                lineText = rest;
                break;
            }
        }
    }

    writeSessionLog(QStringLiteral("<-"), lineText);

    static QRegularExpression rxLine(QStringLiteral(
        "RX\\s*#?\\s*(\\d+)\\s+RSSI=\\s*(-?[0-9]+)\\s+SNR=\\s*(-?[0-9]+(?:\\.[0-9]+)?)"
        "\\s+len=\\s*(\\d+)\\s+payload=\"?([^\"]*)\"?"));
    static QRegularExpression rxFallback(QStringLiteral(
        "RX\\s*#?\\s*(\\d+).*?RSSI=\\s*(-?[0-9]+).*?SNR=\\s*(-?[0-9]+(?:\\.[0-9]+)?)"));

    QRegularExpressionMatch match = rxLine.match(lineText);
    if (!match.hasMatch())
        match = rxFallback.match(lineText);

    if (match.hasMatch()) {
        while (rxTable_->rowCount() >= kMaxTableRows)
            rxTable_->removeRow(0);

        const int target = rxTable_->rowCount();
        rxTable_->insertRow(target);
        const QString payload = match.lastCapturedIndex() >= 5 ? match.captured(5) : QString();
        const QStringList cells = QStringList() << match.captured(1) << match.captured(2)
                                                << match.captured(3) << match.captured(4) << payload;
        for (int c = 0; c < cells.size() && c < 5; ++c) {
            auto *item = new QTableWidgetItem(cells.at(c));
            item->setForeground(QColor(QStringLiteral("#2c3327")));
            item->setTextAlignment((c == 4 ? Qt::AlignLeft : Qt::AlignRight) | Qt::AlignVCenter);
            rxTable_->setItem(target, c, item);
        }
        ++rxCount_;
        ++rxTotal_;
        updateRxCountLabel();
        if (autoScroll_->isChecked())
            rxTable_->scrollToBottom();

        appendLog(lineText, QString::fromLatin1(kColorRx));
        return;
    }

    if (lineText.contains(QStringLiteral("failed:")) || lineText.contains(QStringLiteral("ESP_ERR"))) {
        appendLog(lineText, QString::fromLatin1(kColorFail));
        if (collectingStatus_)
            parseStatusLine(lineText);
        return;
    }

    const bool success = lineText.contains(QStringLiteral("ESP_OK"))
                         || lineText.contains(QStringLiteral("set to"))
                         || lineText.contains(QStringLiteral("duty TX OK"));
    if (success) {
        appendLog(lineText, QString::fromLatin1(kColorOk));
        parseStatusLine(lineText);
        return;
    }

    if (collectingStatus_)
        parseStatusLine(lineText);
    appendLog(lineText, QString::fromLatin1(kColorPlain));
}

void LoRaForm::handlePrompt()
{
    awaitingPrompt_ = false;
    if (promptTimer_)
        promptTimer_->stop();

    if (collectingStatus_) {
        collectingStatus_ = false;
        updateDeviceStateLabel();
    }
    if (!linkReady_) {
        linkReady_ = true;
        updateLinkLabel();
    }
    QTimer::singleShot(0, this, [this] { pump(); });
}

void LoRaForm::sendCommand(const QString &command)
{
    if (!port_.isOpen()) {
        note("串口未打开，指令未发送。", "The port is closed; the command was not sent.");
        return;
    }
    queue_.enqueue(command);
    pump();
}

void LoRaForm::pump()
{
    if (!port_.isOpen() || awaitingPrompt_ || queue_.isEmpty())
        return;
    writeLine(queue_.dequeue());
}

void LoRaForm::writeRaw(const QString &command)
{
    QByteArray bytes = command.toUtf8();
    bytes.append('\n');
    port_.write(bytes);
    appendSend(command);
    writeSessionLog(QStringLiteral("->"), command);
}

void LoRaForm::writeLine(const QString &command)
{
    const bool wasEcho = recentSent_.contains(command);
    if (!wasEcho) {
        recentSent_.append(command);
        while (recentSent_.size() > 4)
            recentSent_.removeFirst();
    }

    QByteArray bytes = command.toUtf8();
    bytes.append('\n');
    port_.write(bytes);

    appendSend(command);
    writeSessionLog(QStringLiteral("->"), command);
    sentAt_.start();

    if (command == QStringLiteral("status")) {
        collectingStatus_ = true;
        status_.clear();
    }

    awaitingPrompt_ = true;
    if (promptTimer_)
        promptTimer_->start(kPromptTimeoutMs);
}

// ------------------------------------------------------------------ actions

void LoRaForm::applySubg()
{
    if (!port_.isOpen()) {
        note("请先打开串口。", "Open the serial port first.");
        return;
    }
    sendCommand(QStringLiteral("set_subg_freq %1").arg(QString::number(subgFreq_->value(), 'f', 3)));
    sendCommand(QStringLiteral("set_subg_power %1").arg(subgPower_->value()));
}

void LoRaForm::applyG2()
{
    if (!port_.isOpen()) {
        note("请先打开串口。", "Open the serial port first.");
        return;
    }
    sendCommand(QStringLiteral("set_2g4_freq %1").arg(QString::number(g2Freq_->value(), 'f', 3)));
    sendCommand(QStringLiteral("set_2g4_power %1").arg(g2Power_->value()));
}

void LoRaForm::applyBwSf()
{
    if (!port_.isOpen()) {
        note("请先打开串口。", "Open the serial port first.");
        return;
    }
    sendCommand(QStringLiteral("set_bw %1").arg(bwCombo_->currentText()));
    sendCommand(QStringLiteral("set_sf %1").arg(sfCombo_->currentData().toInt()));
}

void LoRaForm::startContinuous(bool subg, bool cw)
{
    Activity target = Activity::Idle;
    QString command;
    if (subg && cw) {
        target = Activity::SubgCw;
        command = QStringLiteral("start_subg_cw");
    } else if (subg) {
        target = Activity::SubgMod;
        command = QStringLiteral("start_subg_mod");
    } else if (cw) {
        target = Activity::G2Cw;
        command = QStringLiteral("start_2g4_cw");
    } else {
        target = Activity::G2Mod;
        command = QStringLiteral("start_2g4_mod");
    }
    beginActivity(target, command);
}

void LoRaForm::startDuty(bool subg, bool cw)
{
    if (!validDutyCycle())
        return;

    const QString arguments = QStringLiteral("%1 %2").arg(tonSpin_->value()).arg(toffSpin_->value());
    Activity target = Activity::Idle;
    QString command;
    if (subg && cw) {
        target = Activity::SubgCwDuty;
        command = QStringLiteral("start_subg_cw_duty ") + arguments;
    } else if (subg) {
        target = Activity::SubgModDuty;
        command = QStringLiteral("start_subg_mod_duty ") + arguments;
    } else if (cw) {
        target = Activity::G2CwDuty;
        command = QStringLiteral("start_2g4_cw_duty ") + arguments;
    } else {
        target = Activity::G2ModDuty;
        command = QStringLiteral("start_2g4_mod_duty ") + arguments;
    }
    beginActivity(target, command);
}

void LoRaForm::sendPacket(bool subg)
{
    if (!port_.isOpen()) {
        note("请先打开串口。", "Open the serial port first.");
        return;
    }

    QString argument;
    if (!payloadArgument(&argument))
        return;

    QString command = subg ? QStringLiteral("tx_subg_pkt") : QStringLiteral("tx_2g4_pkt");
    if (!argument.isEmpty())
        command += QStringLiteral(" ") + argument;

    if (receiving()) {
        queue_.enqueue(QStringLiteral("stop_rx"));
        note("单包发送前先停止接收。", "Stopping RX before the single packet.");
    }
    queue_.enqueue(command);
    activity_ = Activity::Idle;
    updateActivityLabel();
    pump();
}

void LoRaForm::beginActivity(Activity target, const QString &command)
{
    if (!port_.isOpen()) {
        note("请先打开串口。", "Open the serial port first.");
        return;
    }
    if (activity_ == target && receiving()) {
        note("已经在接收，若要换频段请先停止接收。",
             "Already receiving; stop RX before switching band.");
        return;
    }
    if (activity_ != Activity::Idle && activity_ != target) {
        const QString stop = receiving() ? QStringLiteral("stop_rx") : QStringLiteral("stop_tx");
        queue_.enqueue(stop);
        appendLog(QStringLiteral("[i] ") + text("切换模式，先发送 ", "Switching mode, sending ")
                      + stop,
                  QString::fromLatin1(kColorNote));
    }
    queue_.enqueue(command);
    activity_ = target;
    updateActivityLabel();
    pump();
}

void LoRaForm::stopTx()
{
    if (!port_.isOpen()) {
        note("请先打开串口。", "Open the serial port first.");
        return;
    }
    if (!transmitting()) {
        note("当前没有正在进行的发射。", "No transmission is running.");
        return;
    }
    queue_.enqueue(QStringLiteral("stop_tx"));
    activity_ = Activity::Idle;
    updateActivityLabel();
    pump();
}

void LoRaForm::stopRx()
{
    if (!port_.isOpen()) {
        note("请先打开串口。", "Open the serial port first.");
        return;
    }
    if (!receiving()) {
        note("当前没有正在进行的接收。", "No reception is running.");
        return;
    }
    queue_.enqueue(QStringLiteral("stop_rx"));
    activity_ = Activity::Idle;
    updateActivityLabel();
    pump();
}

void LoRaForm::stopAll()
{
    if (!port_.isOpen()) {
        note("请先打开串口。", "Open the serial port first.");
        return;
    }
    if (transmitting()) {
        stopTx();
        return;
    }
    if (receiving()) {
        stopRx();
        return;
    }
    note("当前没有正在进行的发射或接收。", "No transmission or reception is running.");
}

// --------------------------------------------------------------- view state

void LoRaForm::setCommandEnabled(bool enabled)
{
    QList<QWidget *> widgets;
    widgets << subgFreq_ << subgPower_ << g2Freq_ << g2Power_ << bwCombo_ << sfCombo_
            << applySubg_ << applyG2_ << applyBwSf_
            << subgCw_ << subgMod_ << g2Cw_ << g2Mod_
            << subgCwDuty_ << subgModDuty_ << g2CwDuty_ << g2ModDuty_
            << tonSpin_ << toffSpin_ << payloadEdit_ << subgPacket_ << g2Packet_
            << stopTxButton_ << stopDutyButton_ << stopAllButton_
            << startSubgRx_ << startG2Rx_ << stopRxButton_
            << helpButton_ << statusButton_;
    for (int i = 0; i < widgets.size(); ++i)
        widgets.at(i)->setEnabled(enabled);
    openButton_->setEnabled(portCombo_->count() > 0 && !portCombo_->currentData().toString().isEmpty());
}

void LoRaForm::updateLinkLabel()
{
    if (!port_.isOpen()) {
        linkLabel_->setText(text("● 未连接", "● Disconnected"));
        linkLabel_->setStyleSheet(QStringLiteral("color:#8a9184;font-weight:bold;"));
        return;
    }
    if (!linkReady_) {
        linkLabel_->setText(text("● 已打开 · 等提示符", "● Open · waiting"));
        linkLabel_->setStyleSheet(QStringLiteral("color:#b07c1e;font-weight:bold;"));
        return;
    }
    linkLabel_->setText(text("● 就绪 esp32>", "● Ready esp32>"));
    linkLabel_->setStyleSheet(QStringLiteral("color:#4a8a25;font-weight:bold;"));
}

void LoRaForm::updateActivityLabel()
{
    QString state;
    switch (activity_) {
    case Activity::Idle:
        state = text("当前射频状态：空闲", "Radio state: idle");
        break;
    case Activity::SubgCw:
        state = text("当前射频状态：Sub-G 连续波发射", "Radio state: Sub-G CW transmitting");
        break;
    case Activity::SubgMod:
        state = text("当前射频状态：Sub-G 调制（无限前导）发射",
                     "Radio state: Sub-G modulated (infinite preamble) TX");
        break;
    case Activity::G2Cw:
        state = text("当前射频状态：2.4G 连续波发射", "Radio state: 2.4G CW transmitting");
        break;
    case Activity::G2Mod:
        state = text("当前射频状态：2.4G 调制（无限前导）发射",
                     "Radio state: 2.4G modulated (infinite preamble) TX");
        break;
    case Activity::SubgCwDuty:
        state = text("当前射频状态：Sub-G CW 占空比发射", "Radio state: Sub-G CW duty cycle");
        break;
    case Activity::SubgModDuty:
        state = text("当前射频状态：Sub-G MOD 占空比发射", "Radio state: Sub-G MOD duty cycle");
        break;
    case Activity::G2CwDuty:
        state = text("当前射频状态：2.4G CW 占空比发射", "Radio state: 2.4G CW duty cycle");
        break;
    case Activity::G2ModDuty:
        state = text("当前射频状态：2.4G MOD 占空比发射", "Radio state: 2.4G MOD duty cycle");
        break;
    case Activity::RxSubg:
        state = text("当前射频状态：Sub-G 连续接收", "Radio state: Sub-G RX");
        break;
    case Activity::RxG2:
        state = text("当前射频状态：2.4G 连续接收", "Radio state: 2.4G RX");
        break;
    }

    if (activity_ == Activity::SubgCwDuty || activity_ == Activity::SubgModDuty
        || activity_ == Activity::G2CwDuty || activity_ == Activity::G2ModDuty) {
        state += QStringLiteral("  (Ton=%1 us / Toff=%2 us)").arg(tonSpin_->value()).arg(toffSpin_->value());
    }
    activityLabel_->setText(state);
}

void LoRaForm::updateDeviceStateLabel()
{
    if (!status_.any()) {
        deviceState_->setText(text("设备状态：—  （点击「状态 status」读取）",
                                   "Device: —  (click Status to read)"));
        return;
    }

    QStringList parts;
    if (status_.hasSubgFreq || status_.hasSubgPower) {
        QString part = QStringLiteral("Sub-G ");
        if (status_.hasSubgFreq)
            part += QString::number(status_.subgMhz, 'f', 3) + QStringLiteral(" MHz");
        if (status_.hasSubgPower)
            part += (status_.hasSubgFreq ? QStringLiteral(" / ") : QString())
                    + QString::number(status_.subgDbm) + QStringLiteral(" dBm");
        parts << part;
    }
    if (status_.hasG2Freq || status_.hasG2Power) {
        QString part = QStringLiteral("2.4G ");
        if (status_.hasG2Freq)
            part += QString::number(status_.g2Mhz, 'f', 3) + QStringLiteral(" MHz");
        if (status_.hasG2Power)
            part += (status_.hasG2Freq ? QStringLiteral(" / ") : QString())
                    + QString::number(status_.g2Dbm) + QStringLiteral(" dBm");
        parts << part;
    }
    if (status_.hasBw)
        parts << QStringLiteral("BW ") + QString::number(status_.bwKhz, 'f', 1)
                     + QStringLiteral(" kHz");
    if (status_.hasSf)
        parts << QStringLiteral("SF ") + QString::number(status_.sf);

    deviceState_->setText(text("设备状态：", "Device: ") + parts.join(QStringLiteral("   ·   ")));
}

void LoRaForm::updateRxCountLabel()
{
    rxCountLabel_->setText(text("已收包：", "Packets: ") + QString::number(rxTotal_));
}

void LoRaForm::setHeaders()
{
    if (english_)
        rxTable_->setHorizontalHeaderLabels(QStringList() << QStringLiteral("#")
                                                          << QStringLiteral("RSSI (dBm)")
                                                          << QStringLiteral("SNR (dB)")
                                                          << QStringLiteral("len")
                                                          << QStringLiteral("payload"));
    else
        rxTable_->setHorizontalHeaderLabels(QStringList() << QStringLiteral("序号")
                                                          << QStringLiteral("RSSI (dBm)")
                                                          << QStringLiteral("SNR (dB)")
                                                          << QStringLiteral("长度")
                                                          << QStringLiteral("载荷"));
    rxTable_->setColumnWidth(0, 60);
    rxTable_->setColumnWidth(1, 112);
    rxTable_->setColumnWidth(2, 96);
    rxTable_->setColumnWidth(3, 68);
}

void LoRaForm::appendLog(const QString &message, const QString &color)
{
    logView_->appendHtml(QStringLiteral("<span style=\"color:%1\">%2</span>")
                             .arg(color, message.toHtmlEscaped()));
    if (autoScroll_->isChecked()) {
        QScrollBar *bar = logView_->verticalScrollBar();
        bar->setValue(bar->maximum());
    }
}

void LoRaForm::note(const char *zh, const char *en)
{
    const QString message = QStringLiteral("[i] ") + text(zh, en);
    appendLog(message, QString::fromLatin1(kColorNote));
    writeSessionLog(QStringLiteral("--"), message);
}

void LoRaForm::appendSend(const QString &command)
{
    appendLog(QStringLiteral("→ ") + command, QString::fromLatin1(kColorSent));
}

void LoRaForm::writeSessionLog(const QString &direction, const QString &message)
{
    if (!sessionLog_ || !sessionLog_->isOpen())
        return;
    const QString line = QStringLiteral("[%1] %2 %3\n")
                             .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz")),
                                  direction, message);
    sessionLog_->write(line.toUtf8());
    sessionLog_->flush();
}

void LoRaForm::openSessionLog(const QString &portName)
{
    if (sessionLog_) {
        sessionLog_->close();
        delete sessionLog_;
        sessionLog_ = nullptr;
    }
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));
    sessionLogPath_ = appDataDirectory() + QStringLiteral("/lora_") + portName
                      + QStringLiteral("_") + stamp + QStringLiteral(".log");
    sessionLog_ = new QFile(sessionLogPath_);
    if (!sessionLog_->open(QIODevice::WriteOnly | QIODevice::Append)) {
        delete sessionLog_;
        sessionLog_ = nullptr;
        appendLog(QStringLiteral("[x] ") + text("无法创建日志文件。", "Could not create the log file."),
                  QString::fromLatin1(kColorFail));
        return;
    }
    sessionLog_->write(QStringLiteral("== LoRa FCC session %1 on %2 ==\n")
                           .arg(QDateTime::currentDateTime().toString(Qt::ISODate), portName)
                           .toUtf8());
    sessionLog_->flush();
}

void LoRaForm::saveLogToFile()
{
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));
    const QString path = appDataDirectory() + QStringLiteral("/lora_log_") + stamp + QStringLiteral(".log");
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        note("日志保存失败。", "Could not save the log.");
        return;
    }
    file.write(logView_->toPlainText().toUtf8());
    file.close();
    appendLog(QStringLiteral("[i] ") + text("日志已保存：", "Log saved: ") + path,
              QString::fromLatin1(kColorNote));
}

bool LoRaForm::payloadArgument(QString *argument)
{
    const QString raw = payloadEdit_->text();
    if (raw.isEmpty()) {
        *argument = QString();
        return true;
    }

    for (int i = 0; i < raw.size(); ++i) {
        const ushort code = raw.at(i).unicode();
        if (code < 0x20 || code > 0x7e) {
            appendLog(QStringLiteral("[x] ")
                          + text("载荷必须是可打印 ASCII 字符（不支持中文/控制字符）。",
                                 "Payload must be printable ASCII (no CJK or control characters)."),
                      QString::fromLatin1(kColorFail));
            return false;
        }
    }
    *argument = raw;
    return true;
}

bool LoRaForm::validDutyCycle()
{
    const int ton = tonSpin_->value();
    const int toff = toffSpin_->value();
    if (ton < 100 || toff < 100) {
        appendLog(QStringLiteral("[x] ")
                      + text("Ton/Toff 各不得小于 100 us。", "Ton and Toff must each be >= 100 us."),
                  QString::fromLatin1(kColorFail));
        return false;
    }
    if (ton + toff > 1000000) {
        appendLog(QStringLiteral("[x] ")
                      + text("Ton+Toff 不得超过 1000000 us。", "Ton + Toff must not exceed 1000000 us."),
                  QString::fromLatin1(kColorFail));
        return false;
    }
    return true;
}

void LoRaForm::parseStatusLine(const QString &line)
{
    const QString lower = line.toLower();
    const bool mentionsSubg = lower.contains(QStringLiteral("sub-g"))
                              || lower.contains(QStringLiteral("subg"))
                              || lower.contains(QStringLiteral("sub_g"));
    const bool mentionsG2 = lower.contains(QStringLiteral("2.4g"))
                            || lower.contains(QStringLiteral("2g4"))
                            || lower.contains(QStringLiteral("2.4 g"));

    static QRegularExpression mhz(QStringLiteral("([0-9]+(?:\\.[0-9]+)?)\\s*mhz"),
                                  QRegularExpression::CaseInsensitiveOption);
    static QRegularExpression dbm(QStringLiteral("(-?[0-9]+)\\s*dbm"),
                                  QRegularExpression::CaseInsensitiveOption);
    static QRegularExpression khz(QStringLiteral("([0-9]+(?:\\.[0-9]+)?)\\s*khz"),
                                  QRegularExpression::CaseInsensitiveOption);
    static QRegularExpression sfExpr(QStringLiteral("\\bsf\\s*[:=]?\\s*([0-9]+)"),
                                     QRegularExpression::CaseInsensitiveOption);

    const QRegularExpressionMatch mhzMatch = mhz.match(line);
    if (mhzMatch.hasMatch()) {
        const double value = mhzMatch.captured(1).toDouble();
        if (mentionsSubg) {
            status_.subgMhz = value;
            status_.hasSubgFreq = true;
        } else if (mentionsG2) {
            status_.g2Mhz = value;
            status_.hasG2Freq = true;
        }
    }

    const QRegularExpressionMatch dbmMatch = dbm.match(line);
    if (dbmMatch.hasMatch()) {
        const int value = dbmMatch.captured(1).toInt();
        if (mentionsSubg) {
            status_.subgDbm = value;
            status_.hasSubgPower = true;
        } else if (mentionsG2) {
            status_.g2Dbm = value;
            status_.hasG2Power = true;
        }
    }

    const QRegularExpressionMatch khzMatch = khz.match(line);
    if (khzMatch.hasMatch()) {
        status_.bwKhz = khzMatch.captured(1).toDouble();
        status_.hasBw = true;
    }

    const QRegularExpressionMatch sfMatch = sfExpr.match(line);
    if (sfMatch.hasMatch()) {
        const int value = sfMatch.captured(1).toInt();
        if (value >= 5 && value <= 12) {
            status_.sf = value;
            status_.hasSf = true;
        }
    }

    updateDeviceStateLabel();
}

void LoRaForm::setActiveTab(int index)
{
    if (tabs_ && index >= 0 && index < tabs_->count())
        tabs_->setCurrentIndex(index);
}

void LoRaForm::setEnglish(bool english)
{
    english_ = english;
    for (int i = 0; i < texts_.size(); ++i) {
        const TextItem &item = texts_.at(i);
        const QString value = english_ ? item.en : item.zh;
        if (auto *label = qobject_cast<QLabel *>(item.target))
            label->setText(value);
        else if (auto *button = qobject_cast<QAbstractButton *>(item.target))
            button->setText(value);
    }

    openButton_->setText(port_.isOpen() ? text("关闭", "Close") : text("打开", "Open"));
    payloadEdit_->setPlaceholderText(text("留空则固件发送 \"FCC\"", "Empty sends \"FCC\""));
    tonSpin_->setToolTip(text("单位 us，≥100，且 Ton+Toff ≤ 1e6",
                              "Microseconds, >=100, Ton+Toff <= 1e6"));
    toffSpin_->setToolTip(text("单位 us，≥100，且 Ton+Toff ≤ 1e6",
                               "Microseconds, >=100, Ton+Toff <= 1e6"));
    setHeaders();
    if (tabs_) {
        tabs_->setTabText(0, text("串口连接", "Serial"));
        tabs_->setTabText(1, text("射频参数", "RF params"));
        tabs_->setTabText(2, text("连续发射", "CW / MOD"));
        tabs_->setTabText(3, text("占空比", "Duty"));
        tabs_->setTabText(4, text("单包", "Packet"));
        tabs_->setTabText(5, text("接收", "Receive"));
        tabs_->setTabText(6, text("日志", "Log"));
        tabs_->setTabText(7, text("使用说明", "Help"));
    }
    if (helpView_)
        helpView_->setHtml(helpHtml());

    // The startup hint is a log line, so it is rewritten in the active language
    // as long as nothing else has been logged yet.
    if (logView_ && logView_->document()->blockCount() <= 1) {
        logView_->clear();
        appendLog(QStringLiteral("[i] ")
                      + text("选择 ESP32-S3 的 USB Serial/JTAG 串口后点击「打开」。"
                             "上电默认不发射，所有操作都由按钮下发文本指令。",
                             "Pick the ESP32-S3 USB Serial/JTAG port and click Open. "
                             "The firmware stays idle after power-up; every action is a text command."),
                  QString::fromLatin1(kColorNote));
    }
    updateLinkLabel();
    updateActivityLabel();
    updateDeviceStateLabel();
    updateRxCountLabel();

    // The "no port found" entry is built inside refreshPorts(), so the list has
    // to be rebuilt whenever the language changes.
    refreshPorts();
}
