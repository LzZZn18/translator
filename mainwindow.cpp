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
    ui->shiyitextEdit->clear();
    ui->lijutextEdit->clear();

    // 获取语言设置
    QString langData = ui->yuyancomboBox->currentData().toString();
    QStringList langs = langData.split("|");
    QString fromLang = langs[0];
    QString toLang = langs[1];

    // 关键修改：根据翻译方向设置词性Label
    if (fromLang == "en") {
        // 英译中：显示查询中
        ui->cixingLabel->setText("查询中...");
    } else {
        // 中译英：不显示词性（隐藏或显示空值）
        ui->cixingLabel->clear();
        ui->cixingLabel->setText("");  // 清空文本
    }

    // 显示翻译中状态
    ui->danciLabel->setText("翻译中...");
    ui->shiyitextEdit->setPlainText("正在连接翻译服务，请稍候...");

    qDebug() << "开始翻译:" << text << "从" << fromLang << "到" << toLang;

    // 调用百度翻译API
    translateWithBaiduAPI(text, fromLang, toLang);

    // 只有英译中时才查询字典获取音标、词性和例句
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

    // 提取词性
    QString partOfSpeech = extractPartOfSpeech(entries);
    // 显示词性在词性Label
    if (!partOfSpeech.isEmpty()) {
        ui->cixingLabel->setText(partOfSpeech);
        ui->cixingLabel->setStyleSheet("color: #2C3E50; font-weight: bold;");
    } else {
        ui->cixingLabel->setText("(未指定)");
        ui->cixingLabel->setStyleSheet("color: #7F8C8D; font-style: italic;");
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
    if (!phonetic.isEmpty() && phonetic != "/?" && phonetic != "//" && phonetic != "\\") {
        ui->yinbiaoLabel->setText(phonetic);
    } else {
        ui->yinbiaoLabel->setText("(无音标)");
    }

    // 2. 为基本释义文本框（shiyitextEdit）准备内容
    QString basicDefinitionText = "";  // 用于存储基本释义

    // 提取基本释义（每个词性的第一个释义）
    QStringList allSynonyms;   // 同义词列表
    QStringList allAntonyms;   // 反义词列表

    qDebug() << "=== 开始解析字典数据 ===";
    qDebug() << "单词:" << word;

    if (firstEntry.contains("meanings")) {
        QJsonArray meanings = firstEntry["meanings"].toArray();
        qDebug() << "找到" << meanings.size() << "个词性";

        // 基本释义：每个词性的第一个定义
        basicDefinitionText += "【基本释义】\n";

        for (int i = 0; i < meanings.size() && i < 3; i++) { // 最多3个词性
            QJsonObject meaning = meanings[i].toObject();
            QString pos = meaning["partOfSpeech"].toString();
            qDebug() << "词性" << i+1 << ":" << pos;

            // 转换词性缩写
            QString posAbbr = pos;
            if (pos == "noun") posAbbr = "n.";
            else if (pos == "verb") posAbbr = "v.";
            else if (pos == "adjective") posAbbr = "adj.";
            else if (pos == "adverb") posAbbr = "adv.";
            else if (pos == "preposition") posAbbr = "prep.";
            else if (pos == "conjunction") posAbbr = "conj.";
            else if (pos == "interjection") posAbbr = "interj.";
            else posAbbr = pos + ".";

            if (meaning.contains("definitions")) {
                QJsonArray definitions = meaning["definitions"].toArray();
                qDebug() << "词性" << pos << "有" << definitions.size() << "个定义";

                if (!definitions.isEmpty()) {
                    // 只取第一个定义作为基本释义
                    QJsonObject firstDefinition = definitions[0].toObject();
                    QString def = firstDefinition["definition"].toString();
                    basicDefinitionText += QString("%1 %2\n").arg(posAbbr).arg(def);
                    qDebug() << "基本释义:" << def;

                    // 收集同义词和反义词 - 从definition层级
                    if (firstDefinition.contains("synonyms")) {
                        QJsonArray synonyms = firstDefinition["synonyms"].toArray();
                        qDebug() << "definition层级同义词数量:" << synonyms.size();
                        for (const QJsonValue &synonym : synonyms) {
                            QString syn = synonym.toString();
                            if (!syn.isEmpty() && !allSynonyms.contains(syn)) {
                                allSynonyms.append(syn);
                                qDebug() << "添加definition层级同义词:" << syn;
                            }
                        }
                    }

                    if (firstDefinition.contains("antonyms")) {
                        QJsonArray antonyms = firstDefinition["antonyms"].toArray();
                        qDebug() << "definition层级反义词数量:" << antonyms.size();
                        for (const QJsonValue &antonym : antonyms) {
                            QString ant = antonym.toString();
                            if (!ant.isEmpty() && !allAntonyms.contains(ant)) {
                                allAntonyms.append(ant);
                                qDebug() << "添加definition层级反义词:" << ant;
                            }
                        }
                    }
                }
            }

            // 关键修改：同时从meaning层级提取同义词和反义词
            if (meaning.contains("synonyms")) {
                QJsonArray synonyms = meaning["synonyms"].toArray();
                qDebug() << "meaning层级同义词数量:" << synonyms.size();
                for (const QJsonValue &synonym : synonyms) {
                    QString syn = synonym.toString();
                    if (!syn.isEmpty() && !allSynonyms.contains(syn)) {
                        allSynonyms.append(syn);
                        qDebug() << "添加meaning层级同义词:" << syn;
                    }
                }
            }

            if (meaning.contains("antonyms")) {
                QJsonArray antonyms = meaning["antonyms"].toArray();
                qDebug() << "meaning层级反义词数量:" << antonyms.size();
                for (const QJsonValue &antonym : antonyms) {
                    QString ant = antonym.toString();
                    if (!ant.isEmpty() && !allAntonyms.contains(ant)) {
                        allAntonyms.append(ant);
                        qDebug() << "添加meaning层级反义词:" << ant;
                    }
                }
            }
        }

        // 添加同义词
        if (!allSynonyms.isEmpty()) {
            qDebug() << "总共找到同义词:" << allSynonyms.size() << "个";
            // 限制同义词数量
            if (allSynonyms.size() > 6) {
                allSynonyms = allSynonyms.mid(0, 6);
            }
            basicDefinitionText += "\n【同义词】\n";
            basicDefinitionText += "  ";
            for (int i = 0; i < allSynonyms.size(); i++) {
                basicDefinitionText += allSynonyms[i];
                if (i < allSynonyms.size() - 1) {
                    basicDefinitionText += ", ";
                }
            }
            basicDefinitionText += "\n";
        } else {
            qDebug() << "未找到同义词";
        }

        // 添加反义词
        if (!allAntonyms.isEmpty()) {
            qDebug() << "总共找到反义词:" << allAntonyms.size() << "个";
            // 限制反义词数量
            if (allAntonyms.size() > 4) {
                allAntonyms = allAntonyms.mid(0, 4);
            }
            basicDefinitionText += "\n【反义词】\n";
            basicDefinitionText += "  ";
            for (int i = 0; i < allAntonyms.size(); i++) {
                basicDefinitionText += allAntonyms[i];
                if (i < allAntonyms.size() - 1) {
                    basicDefinitionText += ", ";
                }
            }
            basicDefinitionText += "\n";
        } else {
            qDebug() << "未找到反义词";
        }
    } else {
        qDebug() << "未找到meanings字段";
        basicDefinitionText = "未找到详细释义";
    }

    // 如果基本释义为空，显示提示
    if (basicDefinitionText.isEmpty()) {
        basicDefinitionText = "未找到详细释义";
    }

    // 3. 为例句文本框（lijutextEdit）准备内容
    QString exampleText = "【例句】\n";
    bool hasExamples = false;

    if (firstEntry.contains("meanings")) {
        QJsonArray meanings = firstEntry["meanings"].toArray();
        int exampleCount = 1;

        for (int i = 0; i < meanings.size() && i < 3; i++) { // 最多3个词性
            QJsonObject meaning = meanings[i].toObject();

            if (meaning.contains("definitions")) {
                QJsonArray definitions = meaning["definitions"].toArray();

                for (int j = 0; j < definitions.size() && exampleCount <= 8; j++) { // 最多8个例句
                    QJsonObject definition = definitions[j].toObject();

                    // 提取例句
                    if (definition.contains("example")) {
                        QString example = definition["example"].toString();
                        if (!example.isEmpty()) {
                            hasExamples = true;
                            // 简化例句格式，移除序号前面的换行
                            if (exampleCount > 1) {
                                exampleText += "\n";
                            }
                            exampleText += QString("%1. %2").arg(exampleCount).arg(example);
                            exampleCount++;
                            qDebug() << "找到例句:" << example;
                        }
                    }
                }
            }
        }
    }

    // 如果没有找到例句，添加提示
    if (!hasExamples) {
        exampleText += "暂无例句";
        qDebug() << "未找到例句";
    }

    // 4. 更新UI显示
    // 获取当前的翻译结果（来自百度翻译）
    QString currentTranslation = ui->shiyitextEdit->toPlainText();

    // 如果当前只有翻译结果，合并字典释义
    if (!currentTranslation.isEmpty() && !currentTranslation.contains("【基本释义】")) {
        // 先显示翻译结果，再显示详细释义
        QString finalText = currentTranslation + "\n─────────────────\n" + basicDefinitionText;
        ui->shiyitextEdit->setPlainText(finalText);
    } else if (currentTranslation.isEmpty()) {
        // 如果没有翻译结果，只显示字典释义
        ui->shiyitextEdit->setPlainText(basicDefinitionText);
    }
    // 否则保持原样（可能是用户之前查询的内容）

    // 更新例句文本框
    ui->lijutextEdit->setPlainText(exampleText);

    qDebug() << "=== 字典查询完成 ===";
    qDebug() << "单词:" << word;
    qDebug() << "音标:" << phonetic;
    qDebug() << "同义词数量:" << allSynonyms.size();
    qDebug() << "反义词数量:" << allAntonyms.size();
    qDebug() << "是否有例句:" << hasExamples;

    // 输出调试信息
    if (!allSynonyms.isEmpty()) {
        qDebug() << "同义词列表:" << allSynonyms;
    }
    if (!allAntonyms.isEmpty()) {
        qDebug() << "反义词列表:" << allAntonyms;
    }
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

                // 检查是否已经有字典查询返回的词性
                QString partOfSpeech = "";
                if (ui->cixingLabel->text() != "查询中..." &&
                    ui->cixingLabel->text() != "(等待查询)" &&
                    !ui->cixingLabel->text().isEmpty()) {
                    partOfSpeech = ui->cixingLabel->text();
                }

                displayResult(srcText, dstText, fromLang, toLang, partOfSpeech);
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

// 从字典数据中提取词性
QString MainWindow::extractPartOfSpeech(const QJsonArray &entries)
{
    if (entries.isEmpty()) {
        return "";
    }

    // 取第一个词条
    QJsonObject firstEntry = entries[0].toObject();

    if (!firstEntry.contains("meanings")) {
        return "";
    }

    QJsonArray meanings = firstEntry["meanings"].toArray();

    // 提取所有词性并去重
    QStringList partsOfSpeech;

    for (const QJsonValue &meaningVal : meanings) {
        QJsonObject meaning = meaningVal.toObject();

        if (meaning.contains("partOfSpeech")) {
            QString part = meaning["partOfSpeech"].toString();
            if (!part.isEmpty() && !partsOfSpeech.contains(part)) {
                partsOfSpeech.append(part);
            }
        }
    }

    // 将词性列表转换为字符串
    if (partsOfSpeech.isEmpty()) {
        return "";
    }

    // 格式化显示，如 "n. v. adj."
    QString result;
    for (const QString &part : partsOfSpeech) {
        // 转换常见词性缩写
        if (part == "noun") result += "n. ";
        else if (part == "verb") result += "v. ";
        else if (part == "adjective") result += "adj. ";
        else if (part == "adverb") result += "adv. ";
        else if (part == "preposition") result += "prep. ";
        else if (part == "conjunction") result += "conj. ";
        else if (part == "interjection") result += "interj. ";
        else result += part + " ";
    }

    return result.trimmed();
}

// 在mainwindow.cpp中实现：
QString MainWindow::formatDictionaryResult(const QJsonArray &entries)
{
    if (entries.isEmpty()) {
        return "";
    }

    QJsonObject firstEntry = entries[0].toObject();
    QString result = "";

    if (firstEntry.contains("meanings")) {
        QJsonArray meanings = firstEntry["meanings"].toArray();

        for (int i = 0; i < qMin(3, meanings.size()); i++) {
            QJsonObject meaning = meanings[i].toObject();
            QString pos = meaning["partOfSpeech"].toString();

            // 转换词性缩写
            if (pos == "noun") pos = "n.";
            else if (pos == "verb") pos = "v.";
            else if (pos == "adjective") pos = "adj.";
            else if (pos == "adverb") pos = "adv.";

            result += QString("\n【%1】\n").arg(pos);

            if (meaning.contains("definitions")) {
                QJsonArray definitions = meaning["definitions"].toArray();
                for (int j = 0; j < qMin(2, definitions.size()); j++) {
                    QJsonObject definition = definitions[j].toObject();
                    QString def = definition["definition"].toString();
                    result += QString("  %1. %2\n").arg(j + 1).arg(def);
                }
            }
        }
    }

    return result;
}
