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
    qDebug() << "开始初始化数据库，路径:" << dbPath;

    QDir dir;
    qDebug() << "当前目录:" << dir.absolutePath();
    qDebug() << "数据库文件路径:" << dir.absoluteFilePath(dbPath);

    m_db = QSqlDatabase::addDatabase("QSQLITE");

    // 如果传入的是相对路径，转换为绝对路径
    QString absoluteDbPath = dbPath;
    if (QDir::isRelativePath(dbPath)) {
        absoluteDbPath = dir.absoluteFilePath(dbPath);
    }

    m_db.setDatabaseName(absoluteDbPath);
    qDebug() << "使用的绝对路径:" << m_db.databaseName();

    // 1. 设置SQLite数据库驱动
    m_db = QSqlDatabase::addDatabase("QSQLITE", "translation_connection");
    qDebug() << "数据库驱动设置完成，是否有效:" << m_db.isValid();

    // 2. 设置数据库文件路径
    m_db.setDatabaseName(dbPath);
    qDebug() << "数据库文件路径设置:" << m_db.databaseName();

    // 3. 尝试打开数据库
    if (!m_db.open()) {
        QString error = QString("无法打开数据库: %1").arg(m_db.lastError().text());
        qDebug() << error;
        emit databaseError(error);
        emit databaseInitialized(false);
        return false;
    }

    qDebug() << "数据库打开成功";

    // 4. 创建表
    if (!createTables()) {
        QString error = "创建数据库表失败";
        qDebug() << error;
        emit databaseError(error);
        emit databaseInitialized(false);
        return false;
    }

    qDebug() << "数据库表创建完成";

    m_isInitialized = true;
    emit databaseInitialized(true);
    qDebug() << "数据库初始化完成，状态:" << m_isInitialized;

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

    qDebug() << "数据库表创建成功";
    return true;
}

bool IDatabase::createHistoryTable()
{
    QSqlQuery query(m_db);

    QString sql =
        "CREATE TABLE IF NOT EXISTS translation_history ("
        "    id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    word TEXT NOT NULL,"
        "    translation TEXT,"
        "    phonetic TEXT,"
        "    part_of_speech TEXT,"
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
