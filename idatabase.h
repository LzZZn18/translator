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
    QString word;           // 查询的单词
    QString translation;    // 翻译结果
    QString sourceLang;     // 源语言
    QString targetLang;     // 目标语言
    QDateTime queryTime;    // 查询时间

    HistoryRecord() {}

    QString toString() const {
        return QString("HistoryRecord{word:%1, time:%2}")
        .arg(word).arg(queryTime.toString("yyyy-MM-dd hh:mm:ss"));
    }
};

// 新增：生词本记录数据结构
struct VocabularyRecord {
    QString word;           // 单词
    QString translation;    // 翻译结果
    QString sourceLang;     // 源语言
    QString targetLang;     // 目标语言
    QDateTime addTime;      // 添加时间

    VocabularyRecord() {}

    QString toString() const {
        return QString("VocabularyRecord{word:%1, time:%2}")
        .arg(word).arg(addTime.toString("yyyy-MM-dd hh:mm:ss"));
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

    // 历史记录操作
    bool addHistoryRecord(const HistoryRecord &record);
    QList<HistoryRecord> getAllHistory(int limit = 100);
    int getHistoryCount();

    // 新增：生词本操作
    bool addVocabularyRecord(const VocabularyRecord &record);
    bool removeVocabularyRecord(const QString &word);
    QList<VocabularyRecord> getAllVocabulary(int limit = 100);
    int getVocabularyCount();
    bool isWordInVocabulary(const QString &word);

signals:
    void databaseError(const QString &error);
    void databaseInitialized(bool success);

    void historyRecordAdded(const HistoryRecord &record);

    void vocabularyRecordAdded(const VocabularyRecord &record);
    void vocabularyRecordRemoved(const QString &word);

private:
    QSqlDatabase m_db;
    bool m_isInitialized;

private:
    bool createHistoryTable();
    bool createVocabularyTable();
};

#endif // IDATABASE_H
