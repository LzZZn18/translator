#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QDebug>
#include <QMessageBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , networkManager(new QNetworkAccessManager(this))
{
    ui->setupUi(this);

    // 设置窗口标题
    this->setWindowTitle("字典翻译工具");

    // 连接网络响应信号
    connect(networkManager, &QNetworkAccessManager::finished,
            this, &MainWindow::onNetworkReply);

    // 初始化界面
    initUI();

    qDebug() << "主窗口初始化完成";
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::initUI()
{
    // 设置输入框占位符
    ui->shurulineEdit->setPlaceholderText("请输入要翻译的单词或句子");

    // 初始化语言选择框
    ui->yuyancomboBox->clear();
    ui->yuyancomboBox->addItem("英语 → 中文", "en|zh");
    ui->yuyancomboBox->addItem("中文 → 英语", "zh|en");
    ui->yuyancomboBox->addItem("日语 → 中文", "jp|zh");
    ui->yuyancomboBox->setCurrentIndex(0);

    // 设置文本框为只读
    ui->shiyitextEdit->setReadOnly(true);
    ui->lijutextEdit->setReadOnly(true);

}

// 清除按钮功能
void MainWindow::on_btnqingchu_clicked()
{
    ui->shurulineEdit->clear();
    ui->danciLabel->clear();
    ui->yinbiaoLabel->clear();
    ui->shiyitextEdit->clear();
    ui->lijutextEdit->clear();

    ui->shurulineEdit->setFocus();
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

    if (text.length() > 100) {
        QMessageBox::warning(this, "提示", "文本过长，请限制在100个字符以内");
        return;
    }

    // 显示翻译中状态
    ui->danciLabel->setText("翻译中...");
    ui->yinbiaoLabel->setText("");
    ui->shiyitextEdit->setPlainText("正在翻译，请稍候...");
    ui->lijutextEdit->setPlainText("");


    // 获取语言设置
    QString langData = ui->yuyancomboBox->currentData().toString();
    QString fromLang = langData.split("|")[0];
    QString toLang = langData.split("|")[1];

    qDebug() << "开始翻译:" << text << "从" << fromLang << "到" << toLang;

    // 方法1：使用模拟翻译（避免API密钥问题）
    simulateTranslation(text);

    // 方法2：如果要使用真实API，取消注释下面的代码，并配置API密钥
    /*
    // 使用免费翻译API（需要注册获取免费额度）
    QString apiUrl = "https://api.mymemory.translated.net/get";
    QUrl url(apiUrl);
    QUrlQuery query;
    query.addQueryItem("q", text);
    query.addQueryItem("langpair", fromLang + "|" + toLang);
    url.setQuery(query);

    QNetworkRequest request(url);
    networkManager->get(request);
    */
}

// 模拟翻译功能（避免API密钥问题）
void MainWindow::simulateTranslation(const QString &text)
{
    // 模拟网络延迟
    QTimer::singleShot(800, [=]() {
        QString translatedText;
        QString fromLang = "en";
        QString toLang = "zh";

        // 简单模拟翻译逻辑
        if (text.toLower() == "hello") {
            translatedText = "你好";
        }
        else if (text.toLower() == "world") {
            translatedText = "世界";
        }
        else if (text.toLower() == "thank you") {
            translatedText = "谢谢你";
        }
        else if (text.toLower().contains("how are you")) {
            translatedText = "你好吗";
        }
        else if (text.toLower().contains("good morning")) {
            translatedText = "早上好";
        }
        else {
            // 通用模拟翻译
            translatedText = "【" + text + "】的翻译结果";
        }

        // 显示结果
        displayTranslationResult(text, translatedText, fromLang, toLang);
    });
}

// 网络响应处理
void MainWindow::onNetworkReply(QNetworkReply *reply)
{
    if (reply->error() != QNetworkReply::NoError) {
        showError("网络错误: " + reply->errorString());
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    reply->deleteLater();

    qDebug() << "API响应:" << QString(data);

    // 解析JSON响应
    QJsonParseError jsonError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &jsonError);

    if (jsonError.error != QJsonParseError::NoError) {
        showError("JSON解析错误");
        return;
    }

    QJsonObject jsonObj = doc.object();

    // 解析MyMemory API响应格式
    if (jsonObj.contains("responseData")) {
        QJsonObject responseData = jsonObj["responseData"].toObject();
        QString translatedText = responseData["translatedText"].toString();
        QString originalText = ui->shurulineEdit->text();

        QString langData = ui->yuyancomboBox->currentData().toString();
        QString fromLang = langData.split("|")[0];
        QString toLang = langData.split("|")[1];

        displayTranslationResult(originalText, translatedText, fromLang, toLang);
    } else {
        showError("API响应格式错误");
    }
}

// 显示翻译结果
void MainWindow::displayTranslationResult(const QString &original,
                                          const QString &translated,
                                          const QString &fromLang,
                                          const QString &toLang)
{
    // 显示在单词标签
    ui->danciLabel->setText(original);

    // 显示语言方向
    QString langDir = QString("%1 → %2").arg(fromLang.toUpper()).arg(toLang.toUpper());
    ui->yinbiaoLabel->setText(langDir);

    // 显示在释义文本框
    ui->shiyitextEdit->setPlainText(translated);

    // 在例句文本框显示更多信息
    QString exampleText = QString("翻译结果：\n"
                                  "原文：%1\n"
                                  "翻译：%2\n\n"
                                  "语言方向：%3\n\n"
                                  "示例：\n"
                                  "1. This is a test.\n"
                                  "    这是一个测试。\n"
                                  "2. The translation is completed.\n"
                                  "    翻译已完成。")
                              .arg(original)
                              .arg(translated)
                              .arg(langDir);

    ui->lijutextEdit->setPlainText(exampleText);

    qDebug() << "翻译完成:" << original << "->" << translated;
}

// 显示错误
void MainWindow::showError(const QString &message)
{
    qDebug() << "错误:" << message;

    ui->danciLabel->setText("翻译失败");
    ui->yinbiaoLabel->setText("");
    ui->shiyitextEdit->setPlainText("错误: " + message);
    ui->lijutextEdit->setPlainText("请检查网络连接或输入内容");

    QMessageBox::critical(this, "错误", message);
}
