#include "mainwindow.h"
#include "ui_mainwindow.h"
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
{
    ui->setupUi(this);

    // 初始化UI
    initUI();

    // 连接网络响应信号
    connect(networkManager, &QNetworkAccessManager::finished,
            this, &MainWindow::onNetworkReply);

    qDebug() << "主窗口初始化完成";
}

// 初始化UI函数
void MainWindow::initUI()
{
    // 设置窗口标题
    this->setWindowTitle("英中翻译工具");

    // 设置输入框占位符
    ui->shurulineEdit->setPlaceholderText("输入中文或英文，点击翻译");

    // 初始化语言选择框 - 只保留英译中和中译英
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
    ui->btnscbook->setText("生词本");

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
    ui->danciLabel->clear();        // 只保留单词标签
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

    // 显示翻译中状态
    ui->danciLabel->setText("翻译中...");  // 在单词标签显示状态
    ui->shiyitextEdit->setPlainText("正在连接翻译服务，请稍候...");
    ui->lijutextEdit->setPlainText("");

    // 获取语言设置
    QString langData = ui->yuyancomboBox->currentData().toString();
    QStringList langs = langData.split("|");
    QString fromLang = langs[0];
    QString toLang = langs[1];

    qDebug() << "开始翻译:" << text << "从" << fromLang << "到" << toLang;

    // 调用百度翻译API
    translateWithBaiduAPI(text, fromLang, toLang);
}

// 调用百度翻译API
void MainWindow::translateWithBaiduAPI(const QString &text, const QString &from, const QString &to)
{
    // 百度翻译API URL
    QString urlStr = "https://fanyi-api.baidu.com/api/trans/vip/translate";
    QUrl url(urlStr);
    QUrlQuery query;

    // 生成随机数
    qint64 salt = QRandomGenerator::global()->generate64();

    // 生成签名
    QString signStr = apiKey.appId + text + QString::number(salt) + apiKey.secretKey;
    QByteArray signData = QCryptographicHash::hash(signStr.toUtf8(), QCryptographicHash::Md5);
    QString sign = QString(signData.toHex());

    // 设置请求参数
    query.addQueryItem("q", text);
    query.addQueryItem("from", from);
    query.addQueryItem("to", to);
    query.addQueryItem("appid", apiKey.appId);
    query.addQueryItem("salt", QString::number(salt));
    query.addQueryItem("sign", sign);

    url.setQuery(query);

    // 创建网络请求
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");

    qDebug() << "发送翻译请求";

    // 发送GET请求
    networkManager->get(request);
}

// 网络响应处理
void MainWindow::onNetworkReply(QNetworkReply *reply)
{
    if (reply->error() != QNetworkReply::NoError) {
        displayError("网络错误: " + reply->errorString());
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    reply->deleteLater();

    qDebug() << "收到API响应";

    // 解析JSON响应
    QJsonParseError jsonError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &jsonError);

    if (jsonError.error != QJsonParseError::NoError) {
        displayError("数据解析错误");
        return;
    }

    QJsonObject jsonObj = doc.object();

    // 检查API错误
    if (jsonObj.contains("error_code")) {
        int errorCode = jsonObj["error_code"].toInt();
        QString errorMsg = jsonObj["error_msg"].toString();
        displayError(QString("API错误 %1: %2").arg(errorCode).arg(errorMsg));
        return;
    }

    // 解析翻译结果
    if (jsonObj.contains("trans_result")) {
        QJsonArray transArray = jsonObj["trans_result"].toArray();
        QString fromLang = jsonObj["from"].toString();
        QString toLang = jsonObj["to"].toString();

        if (!transArray.isEmpty()) {
            QJsonObject firstTrans = transArray[0].toObject();
            QString srcText = firstTrans["src"].toString();
            QString dstText = firstTrans["dst"].toString();

            displayResult(srcText, dstText, fromLang, toLang);
        } else {
            displayError("翻译结果为空");
        }
    } else {
        displayError("API响应格式错误");
    }
}

// 显示翻译结果
void MainWindow::displayResult(const QString &original, const QString &translated,
                               const QString &fromLang, const QString &toLang)
{
    // 显示原始文本
    ui->danciLabel->setText(original);

    // 显示翻译结果
    ui->shiyitextEdit->setPlainText(translated);

    // 生成例句显示
    QString exampleText = QString("翻译详情：\n"
                                  "─────────────────\n"
                                  "原文：%1\n"
                                  "翻译：%2\n"
                                  "─────────────────\n"
                                  "语言方向：%3 → %4")
                              .arg(original)
                              .arg(translated)
                              .arg(fromLang.toUpper())
                              .arg(toLang.toUpper());

    ui->lijutextEdit->setPlainText(exampleText);

    qDebug() << "翻译完成:" << original << "->" << translated;
}

// 显示错误
void MainWindow::displayError(const QString &message)
{
    qDebug() << "错误:" << message;

    // 显示错误信息
    ui->danciLabel->setText("翻译失败");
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
