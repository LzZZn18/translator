#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "apimanager.h"
#include "translator.h"
#include "dictionary.h"
#include "idatabase.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QUrlQuery>
#include <QDebug>
#include <QMessageBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QCryptographicHash>
#include <QRandomGenerator>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , networkManager(new QNetworkAccessManager(this))
    ,m_database(new IDatabase(this))

{
    ui->setupUi(this);

    // 创建各个模块
    apiManager = new APIManager(networkManager, this);
    translator = new Translator(this);
    dictionary = new Dictionary(this);

    // 连接翻译模块信号
    connect(translator, &Translator::translationResult,
            this, &MainWindow::onTranslationResult);
    connect(translator, &Translator::translationError,
            this, &MainWindow::onTranslationError);

    // 连接字典模块信号 - 更新为新的信号签名
    connect(dictionary, &Dictionary::dictionaryResult,
            this, &MainWindow::onDictionaryResult);
    connect(dictionary, &Dictionary::dictionaryError,
            this, [](const QString &error) {
                qDebug() << "字典查询错误:" << error;
            });

    // 初始化UI
    initUI();

    // 连接网络响应信号
    connect(networkManager, &QNetworkAccessManager::finished,
            this, &MainWindow::onNetworkReply);

    qDebug() << "主窗口构造函数开始";

    // 连接数据库初始化信号
    connect(m_database, &IDatabase::databaseInitialized,
            this, [](bool success) {
                qDebug() << "数据库初始化结果:" << (success ? "成功" : "失败");
            });

    // 初始化数据库
    bool dbSuccess = m_database->initialize();
    qDebug() << "数据库初始化调用结果:" << dbSuccess;

    if (dbSuccess) {
        // 测试数据库连接
        bool testResult = m_database->testConnection();
        qDebug() << "数据库连接测试:" << (testResult ? "成功" : "失败");

        // 获取记录数
        int count = m_database->getRecordCount();
        qDebug() << "当前历史记录数:" << count;
    } else {
        qDebug() << "数据库初始化失败";
    }

    qDebug() << "主窗口初始化完成";
}

// 初始化UI函数 - 修复编译错误的实现
void MainWindow::initUI()
{
    // 设置窗口标题
    this->setWindowTitle("英中翻译工具");

    // 设置输入框占位符
    ui->shurulineEdit->setPlaceholderText("输入中文或英文，点击翻译");

    // 初始化语言选择框
    ui->yuyancomboBox->clear();
    ui->yuyancomboBox->addItem("英语 → 中文", "en|zh");
    ui->yuyancomboBox->addItem("中文 → 英语", "zh|en");
    ui->yuyancomboBox->setCurrentIndex(0);

    // 设置文本框为只读
    ui->shiyitextEdit->setReadOnly(true);
    ui->lijutextEdit->setReadOnly(true);

    // 设置按钮文本
    ui->btnfanyi->setText("翻译");
    ui->btnqingchu->setText("清除");

    // 设置标签文本
    ui->yinbiaoLabel->setText("");  // 初始为空
    ui->danciLabel->setText("");    // 初始为空

    // 修改：词性Label初始为空
    ui->cixingLabel->setText("");   // 初始为空文本
    ui->cixingLabel->setStyleSheet("");  // 无特殊样式

    qDebug() << "UI初始化完成";
}

MainWindow::~MainWindow()
{
    delete ui;
}

// 清除按钮功能
void MainWindow::on_btnqingchu_clicked()
{
    ui->shurulineEdit->clear();
    ui->danciLabel->clear();
    ui->yinbiaoLabel->clear();
    ui->cixingLabel->clear();  // 清空词性Label
    ui->shiyitextEdit->clear();
    ui->lijutextEdit->clear();

    ui->shurulineEdit->setFocus();
    qDebug() << "已清除所有内容";
}

// 翻译按钮功能
void MainWindow::on_btnfanyi_clicked()
{
    QString text = ui->shurulineEdit->text().trimmed();

    if (text.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入要翻译的内容！");
        ui->shurulineEdit->setFocus();
        return;
    }

    if (text.length() > 200) {
        QMessageBox::warning(this, "提示", "文本过长，请限制在200个字符以内");
        return;
    }

    // 先清空显示区域
    ui->danciLabel->clear();
    ui->yinbiaoLabel->clear();
    ui->cixingLabel->clear();
    ui->shiyitextEdit->clear();
    ui->lijutextEdit->clear();

    // 获取语言设置
    QString langData = ui->yuyancomboBox->currentData().toString();
    QStringList langs = langData.split("|");
    QString fromLang = langs[0];
    QString toLang = langs[1];

    // 显示翻译中状态
    ui->danciLabel->setText("翻译中...");
    ui->shiyitextEdit->setPlainText("正在连接翻译服务，请稍候...");

    qDebug() << "开始翻译:" << text << "从" << fromLang << "到" << toLang;

    // 调用翻译模块
    translator->translateWithBaiduAPI(text, fromLang, toLang);

    // 如果是英文单词，同时查询字典
    if (fromLang == "en" && !text.contains(" ") && text.length() < 20) {
        ui->yinbiaoLabel->setText("查询音标中...");
        ui->cixingLabel->setText("查询词性中...");
        dictionary->queryDictionary(text);
    } else {
        // 中译英时，音标显示语言方向
        QString langDir = QString("%1 → %2").arg(fromLang.toUpper()).arg(toLang.toUpper());
        ui->yinbiaoLabel->setText(langDir);
    }
}

// 网络响应处理
void MainWindow::onNetworkReply(QNetworkReply *reply)
{
    QString queryType = reply->property("queryType").toString();
    QString queryWord = reply->property("queryWord").toString();

    if (reply->error() != QNetworkReply::NoError) {
        if (queryType != "dictionary") {
            displayError("网络错误: " + reply->errorString());
        } else {
            qDebug() << "字典查询失败:" << reply->errorString();
        }
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    reply->deleteLater();

    if (queryType == "dictionary") {
        // 处理字典查询结果
        dictionary->parseDictionaryData(data);
    } else {
        // 处理翻译结果
        translator->handleTranslationResponse(data);
    }
}

void MainWindow::onTranslationResult(const QString &original, const QString &translated,
                                     const QString &fromLang, const QString &toLang)
{
    displayResult(original, translated, fromLang, toLang);

    // 检查当前是否在例句标签页
    bool isExampleTab = (ui->tabWidget->currentIndex() == 1); // 假设例句是第2个标签页

    // 如果是英译中，只更新例句文本框
    if (fromLang == "en") {
        // 获取当前例句框内容
        QString exampleText = ui->lijutextEdit->toPlainText();

        // 检查是否已经有字典查询结果
        bool hasDictionaryExamples = exampleText.contains("【例句】") &&
                                     !exampleText.contains("例句加载中");

        if (!hasDictionaryExamples) {
            // 如果没有字典例句，保持简洁的翻译结果显示
            if (isExampleTab) {
                // 如果在例句标签页，只显示翻译结果
                QString newExampleText = QString("原文: %1\n"
                                                 "翻译: %2\n"
                                                 "─────────────────\n"
                                                 "语言: %3 → %4")
                                             .arg(original)
                                             .arg(translated)
                                             .arg(fromLang.toUpper())
                                             .arg(toLang.toUpper());
                ui->lijutextEdit->setPlainText(newExampleText);
            } else {
                // 如果在基本释义标签页，保持原有显示
                ui->lijutextEdit->setPlainText(QString("翻译结果: %1 → %2").arg(original).arg(translated));
            }
        }
        // 如果有字典例句，保持字典查询的结果不变
    } else {
        // 中译英时的处理
        QString exampleText = QString("【翻译结果】\n"
                                      "─────────────────\n"
                                      "原文: %1\n"
                                      "翻译: %2\n"
                                      "─────────────────\n"
                                      "语言: %3 → %4")
                                  .arg(original)
                                  .arg(translated)
                                  .arg(fromLang.toUpper())
                                  .arg(toLang.toUpper());
        ui->lijutextEdit->setPlainText(exampleText);
    }
}

void MainWindow::onTranslationError(const QString &message)
{
    displayError(message);
}

// 显示翻译结果
void MainWindow::displayResult(const QString &original, const QString &translated,
                               const QString &fromLang, const QString &toLang,
                               const QString &partOfSpeech)
{
    // 显示原始文本
    ui->danciLabel->setText(original);

    // 如果传入了词性参数，更新词性Label
    if (!partOfSpeech.isEmpty()) {
        ui->cixingLabel->setText(partOfSpeech);
    }

    // 显示翻译结果
    ui->shiyitextEdit->setPlainText(translated);

    // 生成显示内容
    QString exampleText = QString("【翻译结果】\n"
                                  "─────────────────\n"
                                  "原文: %1\n"
                                  "翻译: %2\n"
                                  "语言: %3 → %4\n")
                              .arg(original)
                              .arg(translated)
                              .arg(fromLang.toUpper())
                              .arg(toLang.toUpper());

    // 如果有词性，添加到显示
    if (!partOfSpeech.isEmpty()) {
        exampleText += QString("词性: %1\n").arg(partOfSpeech);
    }

    ui->lijutextEdit->setPlainText(exampleText);

    qDebug() << "翻译完成:" << original << "->" << translated
             << "词性:" << partOfSpeech;
}

// 显示错误
void MainWindow::displayError(const QString &message)
{
    qDebug() << "错误:" << message;

    // 显示错误信息
    ui->danciLabel->setText("翻译失败");
    ui->yinbiaoLabel->setText("错误");
    ui->shiyitextEdit->setPlainText("错误: " + message);

    QString errorExample = QString("错误信息：%1\n"
                                   "─────────────────\n"
                                   "可能原因：\n"
                                   "1. 网络连接问题\n"
                                   "2. API密钥无效\n"
                                   "3. 输入内容过长")
                               .arg(message);
    ui->lijutextEdit->setPlainText(errorExample);

    QMessageBox::warning(this, "翻译错误", message);
}

// 处理字典基本结果（音标、词性）
void MainWindow::onDictionaryResult(const QString &word,
                                    const QString &phonetic,
                                    const QString &partOfSpeech,
                                    const QString &definition,
                                    const QString &example,
                                    const QString &synonyms,
                                    const QString &antonyms)
{
    qDebug() << "收到字典完整结果: 单词 =" << word
             << "音标 =" << phonetic
             << "词性 =" << partOfSpeech
             << "例句数 =" << example.count('\n');

    // 更新音标显示
    if (!phonetic.isEmpty() && phonetic != "/?" && phonetic != "//" && phonetic != "\\") {
        ui->yinbiaoLabel->setText(phonetic);
    } else {
        ui->yinbiaoLabel->setText("(无音标)");
    }

    // 更新词性显示
    if (!partOfSpeech.isEmpty()) {
        ui->cixingLabel->setText(partOfSpeech);
    }

    // 更新释义框（基本释义页）
    QString currentTranslation = ui->shiyitextEdit->toPlainText();
    QString definitionText = "";

    if (!definition.isEmpty()) {
        definitionText += "【基本释义】\n" + definition;
    }

    if (!synonyms.isEmpty()) {
        definitionText += "\n【同义词】\n" + synonyms;
    }

    if (!antonyms.isEmpty()) {
        definitionText += "\n【反义词】\n" + antonyms;
    }

    if (!definitionText.isEmpty() && !currentTranslation.contains("基本释义")) {
        QString finalText = currentTranslation + "\n─────────────────\n" + definitionText;
        ui->shiyitextEdit->setPlainText(finalText);
    }

    // 更新例句框（例句页） - 关键修复
    QString exampleText = ui->lijutextEdit->toPlainText();
    QString newExampleText = "";

    if (!example.isEmpty()) {
        // 如果例句框只有翻译结果，替换为翻译结果+例句
        if (exampleText.contains("【翻译结果】") && exampleText.contains("─────────────────")) {
            newExampleText = exampleText + "\n─────────────────\n【例句】\n" + example;
        } else if (exampleText.contains("【翻译结果】")) {
            newExampleText = exampleText + "\n─────────────────\n【例句】\n" + example;
        } else if (exampleText.isEmpty()) {
            newExampleText = "【翻译结果】\n─────────────────\n原文: " + word +
                             "\n翻译: 等待翻译结果...\n─────────────────\n【例句】\n" + example;
        } else {
            newExampleText = "【例句】\n" + example;
        }

        // 如果没有找到例句，显示提示
        if (example.trimmed().isEmpty()) {
            newExampleText += "暂无例句";
        }

        ui->lijutextEdit->setPlainText(newExampleText);
    } else {
        // 没有例句，保持当前显示
        if (exampleText.isEmpty() || exampleText.contains("等待翻译结果")) {
            ui->lijutextEdit->setPlainText("【例句】\n暂无例句");
        }
    }

    qDebug() << "字典结果处理完成";
}
