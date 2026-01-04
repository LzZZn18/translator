#ifndef TRANSLATOR_H
#define TRANSLATOR_H

#include <QObject>
#include <QString>

class Translator : public QObject
{
    Q_OBJECT

public:
    struct APIKey {
        QString appId = "20260103002532231";
        QString secretKey = "as79WXlHiugTd0svTde5";
    };

    explicit Translator(QObject *parent = nullptr);
    ~Translator();

    void translateWithBaiduAPI(const QString &text, const QString &from, const QString &to);
    void handleTranslationResponse(const QByteArray &data);

signals:
    void translationResult(const QString &original, const QString &translated,
                           const QString &fromLang, const QString &toLang);
    void translationError(const QString &message);

private:
    APIKey apiKey;

    QString generateSign(const QString &text, qint64 salt);
};
#endif // TRANSLATOR_H
