#include "idatabase.h"
#include <QDebug>
#include <QDir>

IDatabase::IDatabase(QObject *parent)
    : QObject(parent)
    , m_isInitialized(false)
{
    qDebug() << "IDatabase对象创建";
}

IDatabase::~IDatabase()
{
    if (m_db.isOpen()) {
        m_db.close();
        qDebug() << "数据库已关闭";
    }
    qDebug() << "IDatabase对象销毁";
}

bool IDatabase::initialize(const QString &dbPath)
{
    qDebug() << "开始初始化数据库...";

    // 1. 检查SQLite驱动是否可用
    QStringList drivers = QSqlDatabase::drivers();
    qDebug() << "可用的数据库驱动:" << drivers;

    if (!drivers.contains("QSQLITE")) {
        qDebug() << "错误：SQLite驱动不可用";
        qDebug() << "请确保.pro文件中包含: QT += sql";
        emit databaseError("SQLite驱动不可用");
        return false;
    }

    // 2. 创建数据库连接
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    if (!m_db.isValid()) {
        qDebug() << "错误：数据库连接无效";
        emit databaseError("数据库连接无效");
        return false;
    }

    // 3. 设置数据库路径
    QDir dir;
    QString absolutePath;

    if (QDir::isRelativePath(dbPath)) {
        absolutePath = dir.absoluteFilePath(dbPath);
    } else {
        absolutePath = dbPath;
    }

    qDebug() << "数据库文件路径:" << absolutePath;
    m_db.setDatabaseName(absolutePath);

    // 4. 尝试打开数据库
    if (!m_db.open()) {
        QString error = QString("无法打开数据库: %1").arg(m_db.lastError().text());
        qDebug() << error;
        qDebug() << "数据库文件是否存在:" << QFile::exists(absolutePath);
        emit databaseError(error);
        return false;
    }

    qDebug() << "数据库打开成功";
    qDebug() << "数据库连接名称:" << m_db.connectionName();
    qDebug() << "数据库文件名:" << m_db.databaseName();
    qDebug() << "数据库是否开启:" << m_db.isOpen();

    // 5. 创建表
    if (!createTables()) {
        qDebug() << "创建表失败";
        m_db.close();
        return false;
    }

    m_isInitialized = true;
    qDebug() << "数据库初始化完成";
    emit databaseInitialized(true);

    return true;
}

bool IDatabase::createTables()
{
    qDebug() << "开始创建数据库表...";

    // 创建历史记录表
    if (!createHistoryTable()) {
        qDebug() << "创建历史记录表失败";
        return false;
    }

    // 创建生词本表
    if (!createVocabularyTable()) {
        qDebug() << "创建生词本表失败";
        return false;
    }

    qDebug() << "数据库表创建成功";
    return true;
}

bool IDatabase::createHistoryTable()
{
    QSqlQuery query(m_db);

    QString sql =
        "CREATE TABLE IF NOT EXISTS translation_history ("
        "    word TEXT NOT NULL,"
        "    translation TEXT,"
        "    source_lang TEXT DEFAULT 'en',"
        "    target_lang TEXT DEFAULT 'zh',"
        "    query_time DATETIME DEFAULT CURRENT_TIMESTAMP"
        ")";

    if (!query.exec(sql)) {
        QString error = QString("创建历史记录表失败: %1").arg(query.lastError().text());
        qDebug() << error;
        emit databaseError(error);
        return false;
    }

    qDebug() << "历史记录表创建成功";

    // 创建索引
    query.exec("CREATE INDEX IF NOT EXISTS idx_history_word ON translation_history(word)");
    query.exec("CREATE INDEX IF NOT EXISTS idx_history_time ON translation_history(query_time DESC)");

    qDebug() << "历史记录表索引创建完成";
    return true;
}

bool IDatabase::testConnection()
{
    if (!m_isInitialized) {
        qDebug() << "数据库未初始化，无法测试连接";
        return false;
    }

    QSqlQuery query(m_db);
    if (query.exec("SELECT 1")) {
        qDebug() << "数据库连接测试成功";
        return true;
    } else {
        qDebug() << "数据库连接测试失败:" << query.lastError().text();
        return false;
    }
}

int IDatabase::getRecordCount()
{
    if (!m_isInitialized) {
        return 0;
    }

    QSqlQuery query(m_db);
    if (query.exec("SELECT COUNT(*) FROM translation_history") && query.next()) {
        int count = query.value(0).toInt();
        qDebug() << "历史记录表记录数:" << count;
        return count;
    }

    return 0;
}

// 新增：创建生词本表
bool IDatabase::createVocabularyTable()
{
    QSqlQuery query(m_db);

    QString sql =
        "CREATE TABLE IF NOT EXISTS vocabulary_book ("
        "    word TEXT NOT NULL UNIQUE,"          // 单词，设置唯一约束
        "    translation TEXT,"
        "    source_lang TEXT DEFAULT 'en',"
        "    target_lang TEXT DEFAULT 'zh',"
        "    add_time DATETIME DEFAULT CURRENT_TIMESTAMP"
        ")";

    if (!query.exec(sql)) {
        QString error = QString("创建生词本表失败: %1").arg(query.lastError().text());
        qDebug() << error;
        emit databaseError(error);
        return false;
    }

    qDebug() << "生词本表创建成功";

    // 创建索引
    query.exec("CREATE INDEX IF NOT EXISTS idx_vocabulary_word ON vocabulary_book(word)");
    query.exec("CREATE INDEX IF NOT EXISTS idx_vocabulary_time ON vocabulary_book(add_time DESC)");

    qDebug() << "生词本表索引创建完成";
    return true;
}

// 新增：生词本操作方法
bool IDatabase::addVocabularyRecord(const VocabularyRecord &record)
{
    if (!m_isInitialized) {
        qDebug() << "数据库未初始化";
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(
        "INSERT OR REPLACE INTO vocabulary_book "
        "(word, translation, source_lang, target_lang, add_time) "
        "VALUES (?, ?, ?, ?, ?)"
        );

    query.addBindValue(record.word);
    query.addBindValue(record.translation);
    query.addBindValue(record.sourceLang);
    query.addBindValue(record.targetLang);
    query.addBindValue(record.addTime);

    if (!query.exec()) {
        qDebug() << "添加生词本记录失败:" << query.lastError().text();
        return false;
    }

    emit vocabularyRecordAdded(record);
    qDebug() << "生词本记录添加成功:" << record.toString();
    return true;
}

bool IDatabase::removeVocabularyRecord(const QString &word)
{
    if (!m_isInitialized) {
        qDebug() << "数据库未初始化";
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare("DELETE FROM vocabulary_book WHERE word = ?");
    query.addBindValue(word);

    if (!query.exec()) {
        qDebug() << "删除生词本记录失败:" << query.lastError().text();
        return false;
    }

    bool success = query.numRowsAffected() > 0;
    if (success) {
        emit vocabularyRecordRemoved(word);
    }
    return success;
}

QList<VocabularyRecord> IDatabase::getAllVocabulary(int limit)
{
    QList<VocabularyRecord> records;

    if (!m_isInitialized) {
        return records;
    }

    QSqlQuery query(m_db);
    QString sql = QString(
                      "SELECT word, translation, source_lang, target_lang, add_time "
                      "FROM vocabulary_book "
                      "ORDER BY add_time DESC "
                      "LIMIT %1"
                      ).arg(limit);

    if (!query.exec(sql)) {
        qDebug() << "获取生词本记录失败:" << query.lastError().text();
        return records;
    }

    while (query.next()) {
        VocabularyRecord record;
        record.word = query.value(0).toString();
        record.translation = query.value(1).toString();
        record.sourceLang = query.value(2).toString();
        record.targetLang = query.value(3).toString();
        record.addTime = query.value(4).toDateTime();

        records.append(record);
    }

    qDebug() << "获取到" << records.size() << "条生词本记录";
    return records;
}

int IDatabase::getVocabularyCount()
{
    if (!m_isInitialized) {
        return 0;
    }

    QSqlQuery query(m_db);
    if (query.exec("SELECT COUNT(*) FROM vocabulary_book") && query.next()) {
        int count = query.value(0).toInt();
        qDebug() << "生词本记录数:" << count;
        return count;
    }

    return 0;
}

bool IDatabase::isWordInVocabulary(const QString &word)
{
    if (!m_isInitialized) {
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare("SELECT COUNT(*) FROM vocabulary_book WHERE word = ?");
    query.addBindValue(word);

    if (query.exec() && query.next()) {
        return query.value(0).toInt() > 0;
    }

    return false;
}

int IDatabase::getHistoryCount()
{
    if (!m_isInitialized) {
        qDebug() << "数据库未初始化";
        return 0;
    }

    QSqlQuery query(m_db);
    if (query.exec("SELECT COUNT(*) FROM translation_history") && query.next()) {
        int count = query.value(0).toInt();
        qDebug() << "历史记录表记录数:" << count;
        return count;
    }

    qDebug() << "获取历史记录数失败:" << query.lastError().text();
    return 0;
}
