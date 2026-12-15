#include "appdata.h"
#include "loraform.h"

#include <QApplication>
#include <QComboBox>
#include <QFile>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QScreen>
#include <QSettings>
#include <QTimer>
#include <QVBoxLayout>

namespace {

const char *AppTitle = "Meshnology LoRa FCC Test";
const char *IniFileName = "Meshnology-LoRaFcc.ini";
// Settings files written by earlier versions (M19 build and the original
// RV1126 tool); read once so the language choice survives the rename.
const char *LegacyIniFileNames[] = {"M19-LoRaFcc.ini", "RV1126-Test.ini"};

QString iniPath()
{
    return appDataDirectory() + QStringLiteral("/") + QString::fromLatin1(IniFileName);
}

// Keep the language choice of an existing installation after the rename.
void migrateLegacySettings()
{
    const QString target = iniPath();
    if (QFile::exists(target))
        return;
    for (const char *legacyName : LegacyIniFileNames) {
        const QString sources[] = {
            appDataDirectory() + QStringLiteral("/") + QString::fromLatin1(legacyName),
            QApplication::applicationDirPath() + QStringLiteral("/")
                + QString::fromLatin1(legacyName),
        };
        for (const QString &source : sources) {
            if (QFile::exists(source) && QFile::copy(source, target))
                return;
        }
    }
}

class MainWindow : public QWidget {
public:
    explicit MainWindow(bool english) : english_(english)
    {
        setObjectName(QStringLiteral("root"));
        setWindowTitle(QString::fromLatin1(AppTitle));

        auto *root = new QVBoxLayout(this);
        root->setContentsMargins(18, 14, 18, 14);
        root->setSpacing(10);

        auto *heading = new QVBoxLayout;
        heading->setSpacing(2);
        title_ = new QLabel;
        title_->setObjectName(QStringLiteral("title"));
        subtitle_ = new QLabel;
        subtitle_->setObjectName(QStringLiteral("subtitle"));
        heading->addWidget(title_);
        heading->addWidget(subtitle_);

        auto *header = new QHBoxLayout;
        header->setSpacing(8);
        header->addLayout(heading);
        header->addStretch(1);
        languageLabel_ = new QLabel;
        languageLabel_->setObjectName(QStringLiteral("languageLabel"));
        language_ = new QComboBox;
        language_->addItem(QStringLiteral("简体中文"));
        language_->addItem(QStringLiteral("English"));
        language_->setCurrentIndex(english_ ? 1 : 0);
        header->addWidget(languageLabel_, 0, Qt::AlignBottom);
        header->addWidget(language_, 0, Qt::AlignBottom);
        root->addLayout(header);

        auto *divider = new QFrame;
        divider->setObjectName(QStringLiteral("headerLine"));
        divider->setFixedHeight(1);
        root->addWidget(divider);

        lora_ = new LoRaForm;
        root->addWidget(lora_, 1);

        connect(language_, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
                this, [this](int index) {
                    const bool english = index == 1;
                    if (english == english_)
                        return;
                    english_ = english;
                    retranslate();
                    QSettings settings(iniPath(), QSettings::IniFormat);
                    settings.setValue(QStringLiteral("language"), english ? QStringLiteral("en")
                                                                        : QStringLiteral("zh"));
                });

        retranslate();
        fitToScreen();
    }

    void selectTab(int index) { lora_->setActiveTab(index); }

private:
    // Qt 6 always scales for the desktop DPI, so a fixed 1320x920 would run off
    // the screen on a 150% laptop. Keep the preferred size when it fits and
    // shrink to the available area otherwise.
    void fitToScreen()
    {
        const QSize preferred(1320, 920);
        QSize target = preferred;
        if (const QScreen *screen = QGuiApplication::primaryScreen()) {
            const QRect avail = screen->availableGeometry();
            target.setWidth(qMin(preferred.width(), avail.width() - 48));
            target.setHeight(qMin(preferred.height(), avail.height() - 72));
            setMinimumSize(qMin(980, target.width()), qMin(620, target.height()));
            resize(target);
            move(avail.center() - QPoint(target.width() / 2, target.height() / 2));
            return;
        }
        setMinimumSize(980, 620);
        resize(target);
    }


    void retranslate()
    {
        title_->setText(QString::fromLatin1(AppTitle));
        subtitle_->setText(english_ ? QStringLiteral("USB Serial   /   LoRa FCC testing")
                                    : QStringLiteral("USB 串口   /   LoRa FCC 测试"));
        languageLabel_->setText(english_ ? QStringLiteral("Language") : QStringLiteral("语言"));
        lora_->setEnglish(english_);
    }

    bool english_ = false;
    QLabel *title_ = nullptr;
    QLabel *subtitle_ = nullptr;
    QLabel *languageLabel_ = nullptr;
    QComboBox *language_ = nullptr;
    LoRaForm *lora_ = nullptr;
};

} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("Faust"));
    app.setApplicationName(QString::fromLatin1(AppTitle));
    app.setFont(QFont(QStringLiteral("Microsoft YaHei UI"), 11));
    if (!QDir().mkpath(appDataDirectory()))
        qWarning("Could not create the Meshnology-LoRaFcc data directory");
    migrateLegacySettings();

    const QSettings settings(iniPath(), QSettings::IniFormat);
    const bool english = settings.value(QStringLiteral("language"), QStringLiteral("zh")).toString()
                         == QStringLiteral("en");

    MainWindow window(english);
    window.setStyleSheet(QStringLiteral(
        "QWidget#root{background:#f6f7f4;}"
        "QLabel#title{font-size:20px;font-weight:bold;color:#1b2116;}"
        "QLabel#subtitle{font-size:15px;color:#7a8273;}"
        "QLabel#languageLabel{font-size:15px;color:#7a8273;}"
        "QFrame#headerLine{background:#e4e7de;border:0px;}"
        "QComboBox{background:#ffffff;color:#242b1c;font-size:15px;border:1px solid #dcdfd4;"
        "border-radius:6px;min-height:32px;padding:2px 8px;}"
        "QComboBox QAbstractItemView{background:#ffffff;color:#242b1c;font-size:15px;"
        "border:1px solid #dcdfd4;selection-background-color:#eef7d4;selection-color:#242b1c;}"));
    window.show();

    // Dev helper: `Meshnology-LoRaFcc.exe --screenshot out.png` renders the window once
    // and exits, so the layout can be checked without an external capture tool.
    const QStringList arguments = app.arguments();
    const int tabIndex = arguments.indexOf(QStringLiteral("--tab"));
    if (tabIndex >= 0 && tabIndex + 1 < arguments.size())
        window.selectTab(arguments.at(tabIndex + 1).toInt());

    const int shotIndex = arguments.indexOf(QStringLiteral("--screenshot"));
    if (shotIndex >= 0 && shotIndex + 1 < arguments.size()) {
        const QString path = arguments.at(shotIndex + 1);
        QTimer *shot = new QTimer(&window);
        shot->setSingleShot(true);
        QObject::connect(shot, &QTimer::timeout, [&window, path]() {
            window.grab().save(path);
            qApp->quit();
        });
        shot->start(900);
    }

    return app.exec();
}
