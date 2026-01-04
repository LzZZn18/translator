#ifndef DICTIONARY_H
#define DICTIONARY_H

#include <QObject>
#include <QString>
#include <QJsonArray>

class Dictionary : public QObject
{
    Q_OBJECT

public:
    explicit Dictionary(QObject *parent = nullptr);
    ~Dictionary();

    void queryDictionary(const QString &word);
    void parseDictionaryData(const QByteArray &data);

signals:
    void dictionaryResult(const QString &word,
                          const QString &phonetic,
                          const QString &partOfSpeech,
                          const QString &definition,    // 新增
                          const QString &example,       // 新增
                          const QString &synonyms,      // 新增
                          const QString &antonyms);

    void dictionaryError(const QString &message);

private:
    QString extractPartOfSpeech(const QJsonArray &entries);
};
#endif // DICTIONARY_H
