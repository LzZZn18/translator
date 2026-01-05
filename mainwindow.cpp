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
#include <QHeaderView>
#include <QDateTime>
#include <QTableWidget>
#include <QStandardItem>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , networkManager(new QNetworkAccessManager(this))
    , m_database(new IDatabase(this))

{
    ui->setupUi(this);
    ui->btnscbook->setEnabled(false);
    ui->btnscbook->setText("加入生词本");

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

    // 连接生词本搜索按钮
    connect(ui->btnSearchscbook, &QPushButton::clicked,
            this, &MainWindow::on_btnSearchscbook_clicked);

    // 新增：连接清除按钮
    connect(ui->btnClearlishi, &QPushButton::clicked,
            this, &MainWindow::on_btnClearlishi_clicked);
    connect(ui->btnClearscbook, &QPushButton::clicked,
            this, &MainWindow::on_btnClearscbook_clicked);

    // 初始化UI
    initUI();

    // 连接网络响应信号
    connect(networkManager, &QNetworkAccessManager::finished,
            this, &MainWindow::onNetworkReply);

    qDebug() << "主窗口构造函数开始";

    // 连接数据库初始化信号
    connect(m_database, &IDatabase::databaseInitialized,
            [this](bool success) {  // 关键：捕获this
                qDebug() << "数据库初始化:" << (success ? "成功" : "失败");
                if (success) {
                    this->initHistoryTable();
                    this->initVocabularyTable();  //初始化生词本表格
                    this->refreshHistoryTable();
                    this->refreshVocabularyTable();  //刷新生词本显示
                }
            });

    // 初始化数据库
    bool dbSuccess = m_database->initialize();
    qDebug() << "数据库初始化调用结果:" << dbSuccess;

    if (dbSuccess) {
        // 测试数据库连接
        bool testResult = m_database->testConnection();
        qDebug() << "数据库连接测试:" << (testResult ? "成功" : "失败");

        // 获取记录数
        int historyCount = m_database->getHistoryCount();
        int vocabCount = m_database->getVocabularyCount();  // 新增：获取生词本记录数
        qDebug() << "当前历史记录数:" << historyCount;
        qDebug() << "当前生词本记录数:" << vocabCount;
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

    //设置搜索框占位符
    ui->lishilineEdit->setPlaceholderText("输入关键词搜索历史记录");

    // 新增：设置生词本搜索框占位符
    ui->scbooklineEdit->setPlaceholderText("输入关键词搜索生词本");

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

// 初始化历史记录表格
void MainWindow::initHistoryTable()
{
    // 使用QTableView而不是QTableWidget
    QTableView *tableView = ui->lishitableView;  // 注意：使用QTableView*

    // 设置表格属性
    tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableView->setAlternatingRowColors(true);
    tableView->setSortingEnabled(true);

    // 设置模型
    QStandardItemModel *model = new QStandardItemModel(this);

    // 设置表头 - 只保留需要的字段
    QStringList headers = {"单词", "翻译", "语言方向", "查询时间"};
    model->setHorizontalHeaderLabels(headers);

    tableView->setModel(model);

    // 设置列宽
    tableView->horizontalHeader()->setStretchLastSection(true);
    tableView->setColumnWidth(0, 150);  // 单词
    tableView->setColumnWidth(1, 250);  // 翻译
    tableView->setColumnWidth(2, 100);  // 语言方向
    tableView->setColumnWidth(3, 150);  // 查询时间

    qDebug() << "历史记录表格(QTableView)初始化完成";
}

// 刷新历史记录表格
void MainWindow::refreshHistoryTable()
{
    if (!m_database->isInitialized()) {
        qDebug() << "数据库未初始化，无法刷新历史记录";
        return;
    }

    QTableView *tableView = ui->lishitableView;
    QStandardItemModel *model = qobject_cast<QStandardItemModel*>(tableView->model());

    if (!model) {
        model = new QStandardItemModel(this);
        tableView->setModel(model);

        // 设置表头
        QStringList headers = {"单词", "翻译", "语言方向", "查询时间"};
        model->setHorizontalHeaderLabels(headers);
    }

    // 清空表格
    model->removeRows(0, model->rowCount());

    // 使用 m_database 获取数据库连接
    QSqlDatabase db = m_database->getDatabase();
    QSqlQuery query(db);

    bool success = query.exec(
        "SELECT word, translation, source_lang, target_lang, query_time "
        "FROM translation_history "
        "ORDER BY query_time DESC"
        );

    if (!success) {
        qDebug() << "查询历史记录失败:" << query.lastError().text();
        return;
    }

    int row = 0;
    while (query.next()) {
        // 添加行
        QList<QStandardItem*> rowItems;

        // 单词
        QString word = query.value("word").toString();
        rowItems.append(new QStandardItem(word));

        // 翻译
        QString translation = query.value("translation").toString();
        rowItems.append(new QStandardItem(translation));

        // 语言方向
        QString langDir = QString("%1→%2")
                              .arg(query.value("source_lang").toString())
                              .arg(query.value("target_lang").toString());
        rowItems.append(new QStandardItem(langDir));

        // 查询时间
        QDateTime queryTime = query.value("query_time").toDateTime();
        QString timeStr = queryTime.toString("yyyy-MM-dd hh:mm:ss");
        rowItems.append(new QStandardItem(timeStr));

        model->appendRow(rowItems);
        row++;
    }

    qDebug() << "历史记录表格刷新完成，共" << row << "条记录";
}

// 保存到历史记录
void MainWindow::saveToHistory(const QString &word, const QString &translation,
                               const QString &sourceLang, const QString &targetLang)
{
    if (!m_database->isInitialized()) {
        qDebug() << "数据库未初始化，无法保存历史记录";
        return;
    }

    QSqlDatabase db = m_database->getDatabase();
    if (!db.isOpen()) {
        qDebug() << "数据库未打开，无法保存历史记录";
        return;
    }

    qDebug() << "=== 保存历史记录参数 ===";
    qDebug() << "单词:" << word;
    qDebug() << "翻译:" << translation;
    qDebug() << "源语言:" << sourceLang;
    qDebug() << "目标语言:" << targetLang;

    QSqlQuery query(db);
    query.prepare(
        "INSERT INTO translation_history "
        "(word, translation, source_lang, target_lang, query_time) "
        "VALUES (:word, :translation, :source_lang, :target_lang, :query_time)"
        );

    // 绑定参数
    query.bindValue(":word", word);
    query.bindValue(":translation", translation);
    query.bindValue(":source_lang", sourceLang);
    query.bindValue(":target_lang", targetLang);
    query.bindValue(":query_time", QDateTime::currentDateTime());

    if (!query.exec()) {
        qDebug() << "保存历史记录失败:" << query.lastError().text();
        return;
    }

    qDebug() << "历史记录保存成功，单词:" << word;

    // 刷新表格显示
    refreshHistoryTable();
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

    // 显示语言方向
    QString langDir = QString("%1 → %2").arg(fromLang.toUpper()).arg(toLang.toUpper());

    // 检查是否需要更新音标Label
    QString currentPhonetic = ui->yinbiaoLabel->text();
    if (currentPhonetic.isEmpty() ||
        currentPhonetic == "查询音标中..." ||
        currentPhonetic.contains("→")) {
        // 中译英时显示语言方向
        ui->yinbiaoLabel->setText(langDir);
    }

    // 更新词性Label
    if (!partOfSpeech.isEmpty()) {
        ui->cixingLabel->setText(partOfSpeech);
    } else if (fromLang != "zh") {
        ui->cixingLabel->setText("(未获取)");
    } else {
        ui->cixingLabel->clear();
    }

    // 显示翻译结果
    ui->shiyitextEdit->setPlainText(translated);

    // 生成例句显示
    QString exampleText = QString("【翻译结果】\n"
                                  "─────────────────\n"
                                  "原文：%1\n"
                                  "翻译：%2\n"
                                  "─────────────────\n"
                                  "语言方向：%3")
                              .arg(original)
                              .arg(translated)
                              .arg(langDir);

    ui->lijutextEdit->setPlainText(exampleText);

    // 保存到历史记录 - 关键修改
    QString phonetic = ui->yinbiaoLabel->text();
    QString partOfSpeechText = ui->cixingLabel->text();

    // 调试输出
    qDebug() << "=== 准备保存到历史记录 ===";
    qDebug() << "音标Label值:" << phonetic;
    qDebug() << "词性Label值:" << partOfSpeechText;

    // 如果音标是语言方向，保存为空
    if (phonetic == langDir) {
        phonetic = "";
    }

    // 如果词性包含"(未获取)"，保存为空
    if (partOfSpeechText.contains("未获取") || partOfSpeechText.isEmpty()) {
        partOfSpeechText = "";
    }

    // 获取当前语言设置
    QString langData = ui->yuyancomboBox->currentData().toString();
    QStringList langs = langData.split("|");
    QString sourceLang = langs[0];
    QString targetLang = langs[1];

    // 调用保存函数
    saveToHistory(original, translated, sourceLang, targetLang);
    updateVocabularyButtonState(original);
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
             << "词性 =" << partOfSpeech;

    // 更新音标和词性显示
    if (!phonetic.isEmpty() && phonetic != "/?" && phonetic != "//" && phonetic != "\\") {
        ui->yinbiaoLabel->setText(phonetic);
    } else {
        ui->yinbiaoLabel->setText("(无音标)");
    }

    if (!partOfSpeech.isEmpty()) {
        ui->cixingLabel->setText(partOfSpeech);
    } else {
        ui->cixingLabel->setText("(未指定)");
    }

    // 简单处理：直接构建完整的字典结果显示
    QString dictionaryContent = "";

    if (!definition.isEmpty()) {
        dictionaryContent += "【基本释义】\n" + definition + "\n";
    }

    if (!synonyms.isEmpty()) {
        dictionaryContent += "【同义词】\n" + synonyms + "\n\n";
    }

    if (!antonyms.isEmpty()) {
        dictionaryContent += "【反义词】\n" + antonyms + "\n\n";
    }

    // 获取当前的翻译结果（去掉可能已有的字典内容）
    QString currentText = ui->shiyitextEdit->toPlainText();
    QString pureTranslation = currentText;

    // 如果包含字典内容，只保留翻译部分
    if (currentText.contains("─────────────────")) {
        QStringList parts = currentText.split("─────────────────");
        if (parts.size() > 0) {
            pureTranslation = parts[0].trimmed();
        }
    }

    // 合并翻译结果和字典内容
    if (!dictionaryContent.isEmpty()) {
        QString finalText = pureTranslation + "\n─────────────────\n" + dictionaryContent.trimmed();
        ui->shiyitextEdit->setPlainText(finalText);
    }

    // 处理例句显示
    if (!example.isEmpty()) {
        QString currentExample = ui->lijutextEdit->toPlainText();
        QString pureExample = currentExample;

        // 如果包含例句内容，只保留翻译部分
        if (currentExample.contains("─────────────────")) {
            QStringList parts = currentExample.split("─────────────────");
            if (parts.size() > 0) {
                pureExample = parts[0].trimmed();
            }
        }

        QString finalExample = pureExample + "\n─────────────────\n【例句】\n" + example;
        ui->lijutextEdit->setPlainText(finalExample);
    }

    qDebug() << "字典结果处理完成";
}

void MainWindow::on_btnSearchlishi_clicked()
{
    QString keyword = ui->lishilineEdit->text().trimmed();

    if (keyword.isEmpty()) {
        // 如果搜索关键词为空，刷新显示所有记录
        refreshHistoryTable();
    } else {
        // 执行搜索
        searchHistory(keyword);
    }
}

// 搜索历史记录函数
void MainWindow::searchHistory(const QString &keyword)
{
    if (!m_database->isInitialized()) {
        qDebug() << "数据库未初始化，无法搜索历史记录";
        QMessageBox::warning(this, "错误", "数据库未初始化，无法搜索历史记录");
        return;
    }

    QTableView *tableView = ui->lishitableView;
    QStandardItemModel *model = qobject_cast<QStandardItemModel*>(tableView->model());

    if (!model) {
        model = new QStandardItemModel(this);
        tableView->setModel(model);

        // 设置表头
        QStringList headers = {"单词", "翻译", "语言方向", "查询时间"};
        model->setHorizontalHeaderLabels(headers);
    }

    // 清空表格
    model->removeRows(0, model->rowCount());

    // 使用 m_database 获取数据库连接
    QSqlDatabase db = m_database->getDatabase();
    QSqlQuery query(db);

    // 构建模糊搜索的SQL语句
    QString sql =
        "SELECT word, translation, source_lang, target_lang, query_time "
        "FROM translation_history "
        "WHERE word LIKE :keyword OR translation LIKE :keyword "
        "ORDER BY query_time DESC";

    query.prepare(sql);
    query.bindValue(":keyword", QString("%%1%").arg(keyword));

    bool success = query.exec();

    if (!success) {
        qDebug() << "搜索历史记录失败:" << query.lastError().text();
        QMessageBox::warning(this, "搜索错误", "搜索历史记录失败: " + query.lastError().text());
        return;
    }

    int row = 0;
    while (query.next()) {
        // 添加行
        QList<QStandardItem*> rowItems;

        // 单词
        QString word = query.value("word").toString();
        rowItems.append(new QStandardItem(word));

        // 翻译
        QString translation = query.value("translation").toString();
        rowItems.append(new QStandardItem(translation));

        // 语言方向
        QString langDir = QString("%1→%2")
                              .arg(query.value("source_lang").toString())
                              .arg(query.value("target_lang").toString());
        rowItems.append(new QStandardItem(langDir));

        // 查询时间
        QDateTime queryTime = query.value("query_time").toDateTime();
        QString timeStr = queryTime.toString("yyyy-MM-dd hh:mm:ss");
        rowItems.append(new QStandardItem(timeStr));

        model->appendRow(rowItems);
        row++;
    }

    qDebug() << "历史记录搜索完成，共找到" << row << "条匹配记录";
}

// 新增：初始化生词本表格
void MainWindow::initVocabularyTable()
{
    QTableView *tableView = ui->scbooktableView;  // 使用生词本表格

    // 设置表格属性
    tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableView->setAlternatingRowColors(true);
    tableView->setSortingEnabled(true);

    // 设置模型
    QStandardItemModel *model = new QStandardItemModel(this);

    // 设置表头
    QStringList headers = {"单词", "翻译", "语言方向", "添加时间"};
    model->setHorizontalHeaderLabels(headers);

    tableView->setModel(model);

    // 设置列宽
    tableView->horizontalHeader()->setStretchLastSection(true);
    tableView->setColumnWidth(0, 150);  // 单词
    tableView->setColumnWidth(1, 250);  // 翻译
    tableView->setColumnWidth(2, 100);  // 语言方向
    tableView->setColumnWidth(3, 150);  // 添加时间

    qDebug() << "生词本表格初始化完成";
}

// 新增：刷新生词本表格
void MainWindow::refreshVocabularyTable()
{
    if (!m_database->isInitialized()) {
        qDebug() << "数据库未初始化，无法刷新生词本";
        return;
    }

    QTableView *tableView = ui->scbooktableView;
    QStandardItemModel *model = qobject_cast<QStandardItemModel*>(tableView->model());

    if (!model) {
        model = new QStandardItemModel(this);
        tableView->setModel(model);

        // 设置表头
        QStringList headers = {"单词", "翻译", "语言方向", "添加时间"};
        model->setHorizontalHeaderLabels(headers);
    }

    // 清空表格
    model->removeRows(0, model->rowCount());

    // 获取生词本记录
    QList<VocabularyRecord> records = m_database->getAllVocabulary(100);

    int row = 0;
    for (const VocabularyRecord &record : records) {
        // 添加行
        QList<QStandardItem*> rowItems;

        // 单词
        rowItems.append(new QStandardItem(record.word));

        // 翻译
        rowItems.append(new QStandardItem(record.translation));

        // 语言方向
        QString langDir = QString("%1→%2")
                              .arg(record.sourceLang)
                              .arg(record.targetLang);
        rowItems.append(new QStandardItem(langDir));

        // 添加时间
        QString timeStr = record.addTime.toString("yyyy-MM-dd hh:mm:ss");
        rowItems.append(new QStandardItem(timeStr));

        model->appendRow(rowItems);
        row++;
    }

    qDebug() << "生词本表格刷新完成，共" << row << "条记录";
}

// 新增：添加到生词本
// 在 MainWindow::addToVocabulary 函数中
bool MainWindow::addToVocabulary(const QString &word, const QString &translation,
                                 const QString &sourceLang, const QString &targetLang)
{
    if (!m_database->isInitialized()) {
        qDebug() << "数据库未初始化，无法添加到生词本";
        return false;
    }

    VocabularyRecord record;
    record.word = word;
    record.translation = translation;
    record.sourceLang = sourceLang;
    record.targetLang = targetLang;
    record.addTime = QDateTime::currentDateTime();

    qDebug() << "=== 添加到生词本 ===";
    qDebug() << "单词:" << word;
    qDebug() << "翻译:" << translation;
    qDebug() << "源语言:" << sourceLang;
    qDebug() << "目标语言:" << targetLang;

    if (m_database->addVocabularyRecord(record)) {
        qDebug() << "成功添加到生词本:" << word;
        refreshVocabularyTable();
        updateVocabularyButtonState(word);
        return true;
    } else {
        qDebug() << "添加到生词本失败:" << word;
        return false;
    }
}

// 新增：从生词本移除
void MainWindow::removeFromVocabulary(const QString &word)
{
    if (!m_database->isInitialized()) {
        qDebug() << "数据库未初始化，无法从生词本移除";
        return;
    }

    if (m_database->removeVocabularyRecord(word)) {
        qDebug() << "成功从生词本移除:" << word;
        refreshVocabularyTable();

        // 更新按钮状态
        updateVocabularyButtonState(word);
    } else {
        qDebug() << "从生词本移除失败:" << word;
    }
}


void MainWindow::on_btnscbook_clicked()
{
    QString word = ui->danciLabel->text();
    QString translation = ui->shiyitextEdit->toPlainText();

    if (word.isEmpty() || word == "翻译中..." || word == "翻译失败") {
        qDebug() << "当前没有可添加到生词本的单词";
        return;
    }

    // 检查单词是否已在生词本中
    bool isInVocabulary = m_database->isWordInVocabulary(word);

    if (isInVocabulary) {
        // 单词已在生词本中，询问是否移除
        qDebug() << "单词" << word << "已在生词本中，准备移除";

        int result = QMessageBox::question(this, "生词本",
                                           QString("单词 \"%1\" 已在生词本中，是否移除？").arg(word),
                                           QMessageBox::Yes | QMessageBox::No);

        if (result == QMessageBox::Yes) {
            if (m_database->removeVocabularyRecord(word)) {
                qDebug() << "成功从生词本移除:" << word;
                refreshVocabularyTable();
                updateVocabularyButtonState(word);

            } else {
                qDebug() << "从生词本移除失败:" << word;
                QMessageBox::warning(this, "错误", "移除单词失败");
            }
        }
    } else {
        // 单词不在生词本中，添加
        qDebug() << "单词" << word << "不在生词本中，准备添加";

        // 获取当前语言设置
        QString langData = ui->yuyancomboBox->currentData().toString();
        QStringList langs = langData.split("|");
        QString sourceLang = langs[0];
        QString targetLang = langs[1];

        // 只提取第一行翻译
        QString basicTranslation = translation.split('\n').first();

        // 添加到生词本
        if (addToVocabulary(word, basicTranslation, sourceLang, targetLang)) {

        } else {
            QMessageBox::warning(this, "错误", "添加到生词本失败");
        }
    }
}

// 新增：更新生词本按钮状态
void MainWindow::updateVocabularyButtonState(const QString &word)
{
    if (word.isEmpty() || word == "翻译中..." || word == "翻译失败") {
        // 如果没有有效的单词，禁用按钮
        ui->btnscbook->setText("加入生词本");
        ui->btnscbook->setEnabled(false);
        ui->btnscbook->setStyleSheet("");
        return;
    }

    // 只有数据库已初始化时才检查单词是否在生词本中
    if (m_database && m_database->isInitialized()) {
        bool isInVocabulary = m_database->isWordInVocabulary(word);

        if (isInVocabulary) {
            ui->btnscbook->setText("已在生词本");
            ui->btnscbook->setStyleSheet("background-color: #4CAF50; color: white;");
        } else {
            ui->btnscbook->setText("加入生词本");
            ui->btnscbook->setStyleSheet("");
        }
        ui->btnscbook->setEnabled(true);
    } else {
        // 数据库未初始化，禁用按钮
        ui->btnscbook->setText("加入生词本");
        ui->btnscbook->setEnabled(false);
        ui->btnscbook->setStyleSheet("");
    }

    qDebug() << "更新生词本按钮状态，单词:" << word << "状态:" << ui->btnscbook->text();
}

// 生词本搜索按钮点击事件
void MainWindow::on_btnSearchscbook_clicked()
{
    QString keyword = ui->scbooklineEdit->text().trimmed();

    if (keyword.isEmpty()) {
        // 如果搜索关键词为空，刷新显示所有生词本记录
        refreshVocabularyTable();
        qDebug() << "搜索关键词为空，显示所有生词本记录";
    } else {
        // 执行搜索
        searchVocabulary(keyword);
    }
}

// 生词本搜索函数
void MainWindow::searchVocabulary(const QString &keyword)
{
    if (!m_database->isInitialized()) {
        qDebug() << "数据库未初始化，无法搜索生词本";
        return;
    }

    QTableView *tableView = ui->scbooktableView;
    QStandardItemModel *model = qobject_cast<QStandardItemModel*>(tableView->model());

    if (!model) {
        model = new QStandardItemModel(this);
        tableView->setModel(model);

        // 设置表头
        QStringList headers = {"单词", "翻译", "语言方向", "添加时间"};
        model->setHorizontalHeaderLabels(headers);
    }

    // 清空表格
    model->removeRows(0, model->rowCount());

    // 使用 m_database 获取数据库连接
    QSqlDatabase db = m_database->getDatabase();
    QSqlQuery query(db);

    // 构建模糊搜索的SQL语句
    QString sql =
        "SELECT word, translation, source_lang, target_lang, add_time "
        "FROM vocabulary_book "
        "WHERE word LIKE :keyword OR translation LIKE :keyword "
        "ORDER BY add_time DESC";

    query.prepare(sql);
    query.bindValue(":keyword", QString("%%1%").arg(keyword));

    bool success = query.exec();

    if (!success) {
        qDebug() << "搜索生词本失败:" << query.lastError().text();
        return;
    }

    int row = 0;
    while (query.next()) {
        // 添加行
        QList<QStandardItem*> rowItems;

        // 单词
        QString word = query.value("word").toString();
        rowItems.append(new QStandardItem(word));

        // 翻译
        QString translation = query.value("translation").toString();
        rowItems.append(new QStandardItem(translation));

        // 语言方向
        QString langDir = QString("%1→%2")
                              .arg(query.value("source_lang").toString())
                              .arg(query.value("target_lang").toString());
        rowItems.append(new QStandardItem(langDir));

        // 添加时间
        QDateTime addTime = query.value("add_time").toDateTime();
        QString timeStr = addTime.toString("yyyy-MM-dd hh:mm:ss");
        rowItems.append(new QStandardItem(timeStr));

        model->appendRow(rowItems);
        row++;
    }

    qDebug() << "生词本搜索完成，共找到" << row << "条匹配记录";
}


void MainWindow::on_btnClearlishi_clicked()
{
    qDebug() << "清除历史记录搜索";
    ui->lishilineEdit->clear();
    refreshHistoryTable();
    ui->lishilineEdit->clearFocus();
    qDebug() << "历史记录搜索已清除，显示所有记录";
}


void MainWindow::on_btnClearscbook_clicked()
{
    qDebug() << "清除生词本搜索";
    ui->scbooklineEdit->clear();
    refreshVocabularyTable();
    ui->scbooklineEdit->clearFocus();
    qDebug() << "生词本搜索已清除，显示所有记录";
}

