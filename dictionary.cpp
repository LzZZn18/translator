#include "dictionary.h"
#include "apimanager.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>

Dictionary::Dictionary(QObject *parent)
    : QObject(parent)
{
}

Dictionary::~Dictionary()
{
}

void Dictionary::queryDictionary(const QString &word)
{
    // Free Dictionary API
    QString apiUrl = QString("https://api.dictionaryapi.dev/api/v2/entries/en/%1").arg(word);

    // 通过父对象获取APIManager
    QObject *parentObj = parent();
    if (parentObj) {
        APIManager *apiManager = parentObj->findChild<APIManager*>();
        if (apiManager) {
            QNetworkReply *reply = apiManager->sendDictionaryRequest(apiUrl);
            if (reply) {
                reply->setProperty("queryWord", word);
                qDebug() << "字典查询请求已发送:" << word;
            }
        } else {
            qDebug() << "未找到APIManager";
            emit dictionaryError("内部错误: 网络管理器未初始化");
        }
    }
}

void Dictionary::parseDictionaryData(const QByteArray &data)
{
    QJsonParseError jsonError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &jsonError);

    if (jsonError.error != QJsonParseError::NoError) {
        qDebug() << "字典数据解析错误:" << jsonError.errorString();
        emit dictionaryError("字典数据解析错误");
        return;
    }

    QJsonArray entries = doc.array();
    if (entries.isEmpty()) {
        qDebug() << "未找到单词的字典信息";
        emit dictionaryError("未找到单词的字典信息");
        return;
    }

    QJsonObject firstEntry = entries[0].toObject();
    QString word = firstEntry["word"].toString();

    // 提取音标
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

    // 提取词性
    QString partOfSpeech = extractPartOfSpeech(entries);

    // 提取释义
    QString definition = "";
    if (firstEntry.contains("meanings")) {
        QJsonArray meanings = firstEntry["meanings"].toArray();
        for (int i = 0; i < meanings.size() && i < 3; i++) {
            QJsonObject meaning = meanings[i].toObject();
            QString pos = meaning["partOfSpeech"].toString();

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
                if (!definitions.isEmpty()) {
                    QJsonObject firstDef = definitions[0].toObject();
                    QString def = firstDef["definition"].toString();
                    definition += QString("【%1】\n%2\n").arg(posAbbr).arg(def);
                }
            }
        }
    }

    // 提取例句
    QString example = "";
    if (firstEntry.contains("meanings")) {
        QJsonArray meanings = firstEntry["meanings"].toArray();
        int exampleCount = 1;
        for (int i = 0; i < meanings.size() && i < 3; i++) {
            QJsonObject meaning = meanings[i].toObject();
            if (meaning.contains("definitions")) {
                QJsonArray definitions = meaning["definitions"].toArray();
                for (int j = 0; j < definitions.size() && exampleCount <= 5; j++) {
                    QJsonObject definitionObj = definitions[j].toObject();
                    if (definitionObj.contains("example")) {
                        QString ex = definitionObj["example"].toString();
                        if (!ex.isEmpty()) {
                            example += QString("%1. %2\n").arg(exampleCount).arg(ex);
                            exampleCount++;
                        }
                    }
                }
            }
        }
    }

    // 提取同义词
    QString synonyms = "";
    if (firstEntry.contains("meanings")) {
        QJsonArray meanings = firstEntry["meanings"].toArray();
        QStringList synonymList;
        for (int i = 0; i < meanings.size(); i++) {
            QJsonObject meaning = meanings[i].toObject();
            if (meaning.contains("synonyms")) {
                QJsonArray synonymArray = meaning["synonyms"].toArray();
                for (const QJsonValue &synonymVal : synonymArray) {
                    QString syn = synonymVal.toString();
                    if (!syn.isEmpty() && !synonymList.contains(syn)) {
                        synonymList.append(syn);
                    }
                }
            }
        }
        if (!synonymList.isEmpty()) {
            synonyms = synonymList.join(", ");
        }
    }

    // 提取反义词
    QString antonyms = "";
    if (firstEntry.contains("meanings")) {
        QJsonArray meanings = firstEntry["meanings"].toArray();
        QStringList antonymList;
        for (int i = 0; i < meanings.size(); i++) {
            QJsonObject meaning = meanings[i].toObject();
            if (meaning.contains("antonyms")) {
                QJsonArray antonymArray = meaning["antonyms"].toArray();
                for (const QJsonValue &antonymVal : antonymArray) {
                    QString ant = antonymVal.toString();
                    if (!ant.isEmpty() && !antonymList.contains(ant)) {
                        antonymList.append(ant);
                    }
                }
            }
        }
        if (!antonymList.isEmpty()) {
            antonyms = antonymList.join(", ");
        }
    }

    // 发射完整的字典结果信号
    emit dictionaryResult(word, phonetic, partOfSpeech, definition, example, synonyms, antonyms);

    qDebug() << "字典查询完成: 单词 =" << word
             << "音标 =" << phonetic
             << "词性 =" << partOfSpeech
             << "例句数 =" << example.count('\n');
}

QString Dictionary::extractPartOfSpeech(const QJsonArray &entries)
{
    if (entries.isEmpty()) {
        return "";
    }

    QJsonObject firstEntry = entries[0].toObject();
    if (!firstEntry.contains("meanings")) {
        return "";
    }

    QJsonArray meanings = firstEntry["meanings"].toArray();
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

    if (partsOfSpeech.isEmpty()) {
        return "";
    }

    QString result;
    for (const QString &part : partsOfSpeech) {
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
