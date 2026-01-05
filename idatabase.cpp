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
