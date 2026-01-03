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

    // 初始化UI - 关键调用
    initUI();

    // 连接网络响应信号
    connect(networkManager, &QNetworkAccessManager::finished,
            this, &MainWindow::onNetworkReply);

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
    ui->btnscbook->setText("生词本");

    // 设置标签文本
    ui->yinbiaoLabel->setText("音标将显示在此");
    ui->danciLabel->setText("翻译结果");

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
    ui->yinbiaoLabel->clear();  // 清空音标标签
    ui->shiyitextEdit->clear();
    ui->lijutextEdit->clear();  // 清空例句文本框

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
    ui->yinbiaoLabel->clear();  // 清空音标
    ui->shiyitextEdit->clear(); // 清空释义
    ui->lijutextEdit->clear();  // 清空例句（重要！避免内容冲突）

    // 显示翻译中状态
    ui->danciLabel->setText("翻译中...");
    ui->shiyitextEdit->setPlainText("正在连接翻译服务，请稍候...");

    // 获取语言设置
    QString langData = ui->yuyancomboBox->currentData().toString();
    QStringList langs = langData.split("|");
    QString fromLang = langs[0];
    QString toLang = langs[1];

    qDebug() << "开始翻译:" << text << "从" << fromLang << "到" << toLang;

    // 调用百度翻译API
    translateWithBaiduAPI(text, fromLang, toLang);

    // 如果是英文单词，同时查询Free Dictionary API获取音标和例句
    bool isEnglishWord = (fromLang == "en" && !text.contains(" ") && text.length() < 20);
    if (isEnglishWord) {
        ui->yinbiaoLabel->setText("查询音标中...");
        queryDictionary(text);
    }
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

// 查询Free Dictionary API获取音标和例句
void MainWindow::queryDictionary(const QString &word)
{
    // Free Dictionary API 无需API密钥
    QString apiUrl = QString("https://api.dictionaryapi.dev/api/v2/entries/en/%1").arg(word);
    QUrl url(apiUrl);
    QNetworkRequest request(url);

    // 标记为字典查询
    QNetworkReply *reply = networkManager->get(request);
    reply->setProperty("queryType", "dictionary");
    reply->setProperty("queryWord", word);

    qDebug() << "查询字典API:" << word;
}

// 解析字典数据
void MainWindow::parseDictionaryData(const QByteArray &data)
{
    QJsonParseError jsonError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &jsonError);

    if (jsonError.error != QJsonParseError::NoError) {
        qDebug() << "字典数据解析错误:" << jsonError.errorString();
        return;
    }

    QJsonArray entries = doc.array();
    if (entries.isEmpty()) {
        qDebug() << "未找到单词的字典信息";
        return;
    }

    // 取第一个词条
    QJsonObject firstEntry = entries[0].toObject();
    QString word = firstEntry["word"].toString();

    // 1. 提取音标 - 显示在音标标签
    QString phonetic = "";
    if (firstEntry.contains("phonetic")) {
        phonetic = firstEntry["phonetic"].toString();
    } else if (firstEntry.contains("phonetics")) {
        QJsonArray phonetics = firstEntry["phonetics"].toArray();
        for (const QJsonValue &phoneticVal : phonetics) {
            QJsonObject phoneticObj = phoneticVal.toObject();
            if (phoneticObj.contains("text")) {
                phonetic = phoneticObj["text"].toString();
                break;
            }
        }
    }

    // 显示音标
    if (!phonetic.isEmpty() && phonetic != "/?") {
        ui->yinbiaoLabel->setText(phonetic);
    } else {
        ui->yinbiaoLabel->setText("(无音标)");
    }

    // 2. 提取释义和例句 - 显示在例句文本框
    QString exampleText = ui->lijutextEdit->toPlainText();

    // 确保不重复添加标题
    if (!exampleText.contains("【词典释义】")) {
        exampleText += "\n─────────────────\n";
        exampleText += "【词典释义】\n";
    }

    bool hasExamples = false;  // 标记是否有例句

    if (firstEntry.contains("meanings")) {
        QJsonArray meanings = firstEntry["meanings"].toArray();

        for (int i = 0; i < meanings.size() && i < 3; i++) { // 最多3个词性
            QJsonObject meaning = meanings[i].toObject();
            QString partOfSpeech = meaning["partOfSpeech"].toString();

            // 避免重复添加词性标题
            QString currentSection = QString("[%1]\n").arg(partOfSpeech);
            if (!exampleText.contains(currentSection)) {
                exampleText += currentSection;
            }

            if (meaning.contains("definitions")) {
                QJsonArray definitions = meaning["definitions"].toArray();

                for (int j = 0; j < definitions.size() && j < 3; j++) { // 每个词性最多3个释义
                    QJsonObject definition = definitions[j].toObject();
                    QString def = definition["definition"].toString();

                    // 修复这里的字符串格式化 - 使用arg的正确方式
                    exampleText += QString("  %1. %2\n").arg(j + 1).arg(def);

                    // 提取例句
                    if (definition.contains("example")) {
                        QString example = definition["example"].toString();
                        if (!example.isEmpty()) {
                            exampleText += QString("📌例句: %1\n").arg(example);
                            hasExamples = true;
                        }
                    }

                    // 提取同义词
                    if (definition.contains("synonyms")) {
                        QJsonArray synonyms = definition["synonyms"].toArray();
                        if (!synonyms.isEmpty()) {
                            QStringList synonymList;
                            for (const QJsonValue &synonym : synonyms) {
                                synonymList.append(synonym.toString());
                            }
                            if (synonymList.length() > 5) {
                                synonymList = synonymList.mid(0, 5);
                            }
                            exampleText += QString("     🔤 同义词: %1\n").arg(synonymList.join(", "));
                        }
                    }

                    // 提取反义词
                    if (definition.contains("antonyms")) {
                        QJsonArray antonyms = definition["antonyms"].toArray();
                        if (!antonyms.isEmpty()) {
                            QStringList antonymList;
                            for (const QJsonValue &antonym : antonyms) {
                                antonymList.append(antonym.toString());
                            }
                            if (antonymList.length() > 3) {
                                antonymList = antonymList.mid(0, 3);
                            }
                            exampleText += QString("     🔀 反义词: %1\n").arg(antonymList.join(", "));
                        }
                    }
                }
            }
        }
    }

    // 如果没有找到例句，添加一个提示
    if (!hasExamples) {
        exampleText += "\n(该单词暂无例句)\n";
    }

    ui->lijutextEdit->setPlainText(exampleText);
    qDebug() << "字典查询完成，音标:" << phonetic << "，是否有例句:" << hasExamples;
}

// 网络响应处理
void MainWindow::onNetworkReply(QNetworkReply *reply)
{
    QString queryType = reply->property("queryType").toString();
    QString queryWord = reply->property("queryWord").toString();

    if (reply->error() != QNetworkReply::NoError) {
        if (queryType != "dictionary") { // 只有翻译错误才全局显示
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
        parseDictionaryData(data);
    } else {
        // 处理翻译结果
        QJsonParseError jsonError;
        QJsonDocument doc = QJsonDocument::fromJson(data, &jsonError);

        if (jsonError.error != QJsonParseError::NoError) {
            displayError("数据解析错误");
            return;
        }

        QJsonObject jsonObj = doc.object();

        if (jsonObj.contains("error_code")) {
            int errorCode = jsonObj["error_code"].toInt();
            QString errorMsg = jsonObj["error_msg"].toString();
            displayError(QString("API错误 %1: %2").arg(errorCode).arg(errorMsg));
            return;
        }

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
}

// 显示翻译结果
void MainWindow::displayResult(const QString &original, const QString &translated,
                               const QString &fromLang, const QString &toLang)
{
    // 显示原始文本
    ui->danciLabel->setText(original);

    // 只在音标标签为空时才显示语言方向
    if (ui->yinbiaoLabel->text().isEmpty() ||
        ui->yinbiaoLabel->text() == "正在查询..." ||
        ui->yinbiaoLabel->text() == "(无音标)") {
        QString langDir = QString("%1 → %2").arg(fromLang.toUpper()).arg(toLang.toUpper());
        ui->yinbiaoLabel->setText(langDir);
    }

    // 显示翻译结果
    ui->shiyitextEdit->setPlainText(translated);

    // 检查例句文本框是否已有内容（可能是字典查询结果）
    QString currentExampleText = ui->lijutextEdit->toPlainText();
    QString newTranslationInfo = QString("【翻译结果】\n"
                                         "─────────────────\n"
                                         "原文: %1\n"
                                         "翻译: %2\n"
                                         "语言: %3 → %4\n")
                                     .arg(original)
                                     .arg(translated)
                                     .arg(fromLang.toUpper())
                                     .arg(toLang.toUpper());

    // 如果例句文本框是空的或只包含加载提示，则用新内容替换
    if (currentExampleText.isEmpty() ||
        currentExampleText.contains("正在获取") ||
        currentExampleText.contains("翻译详情")) {
        ui->lijutextEdit->setPlainText(newTranslationInfo);
    } else if (!currentExampleText.contains("【翻译结果】")) {
        // 如果已有内容但不是翻译结果，在顶部添加翻译信息
        ui->lijutextEdit->setPlainText(newTranslationInfo +
                                       "─────────────────\n" +
                                       currentExampleText);
    }
    // 如果已经包含翻译结果，则保持原样

    qDebug() << "翻译完成:" << original << "->" << translated;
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
