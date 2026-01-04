#include "apimanager.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QUrlQuery>

APIManager::APIManager(QNetworkAccessManager *networkManager, QObject *parent)
    : QObject(parent)
    , m_networkManager(networkManager)
{
}

QNetworkReply* APIManager::sendTranslationRequest(const QString &url, const QUrlQuery &query)
{
    if (!m_networkManager) {
        qDebug() << "网络管理器未初始化";
        return nullptr;
    }

    QUrl requestUrl(url);
    requestUrl.setQuery(query);

    QNetworkRequest request(requestUrl);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");

    return m_networkManager->get(request);
}

QNetworkReply* APIManager::sendDictionaryRequest(const QString &url)
{
    if (!m_networkManager) {
        qDebug() << "网络管理器未初始化";
        return nullptr;
    }

    QUrl requestUrl(url);
    QNetworkRequest request(requestUrl);

    QNetworkReply *reply = m_networkManager->get(request);
    reply->setProperty("queryType", "dictionary");
    return reply;
}
