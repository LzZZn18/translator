#ifndef APIMANAGER_H
#define APIMANAGER_H

#include <QObject>
#include <QNetworkAccessManager>

class QNetworkReply;
class QUrlQuery;

class APIManager : public QObject
{
    Q_OBJECT

public:
    explicit APIManager(QNetworkAccessManager *networkManager, QObject *parent = nullptr);

    QNetworkReply* sendTranslationRequest(const QString &url, const QUrlQuery &query);
    QNetworkReply* sendDictionaryRequest(const QString &url);

private:
    QNetworkAccessManager *m_networkManager;
};

#endif // APIMANAGER_H
