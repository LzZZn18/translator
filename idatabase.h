#ifndef IDATABASE_H
#define IDATABASE_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>
#include <QDebug>


// 简化的历史记录数据结构
struct HistoryRecord {
    int id;
    QString word;           // 查询的单词
    QString translation;    // 翻译结果
    QString phonetic;       // 音标
    QString partOfSpeech;   // 词性
    QString sourceLang;     // 源语言
    QString targetLang;     // 目标语言
    QDateTime queryTime;    // 查询时间

    HistoryRecord() : id(-1) {}

    QString toString() const {
        return QString("HistoryRecord{id:%1, word:%2, time:%3}")
        .arg(id).arg(word).arg(queryTime.toString("yyyy-MM-dd hh:mm:ss"));
    }
};

class IDatabase : public QObject
{
    Q_OBJECT

public:
    explicit IDatabase(QObject *parent = nullptr);
    ~IDatabase();

    // 数据库初始化 - 只做最简单的创建和连接
    bool initialize(const QString &dbPath = "translation.db");
    bool isInitialized() const { return m_isInitialized; }

    // 基础功能 - 只实现创建表
    bool createTables();

    // 简单的测试函数
    bool testConnection();
    int getRecordCount();

    QSqlDatabase getDatabase() const { return m_db; }

signals:
    void databaseError(const QString &error);
    void databaseInitialized(bool success);

    void historyRecordAdded(const HistoryRecord &record);

private:
    QSqlDatabase m_db;
    bool m_isInitialized;

private:
    bool createHistoryTable();
};

#endif // IDATABASE_H
