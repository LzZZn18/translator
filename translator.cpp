#include "translator.h"
#include "apimanager.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrlQuery>
#include <QCryptographicHash>
#include <QRandomGenerator>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>

Translator::Translator(QObject *parent)
    : QObject(parent)
{
}

Translator::~Translator()
{
}

QString Translator::generateSign(const QString &text, qint64 salt)
{
    QString signStr = apiKey.appId + text + QString::number(salt) + apiKey.secretKey;
    QByteArray signData = QCryptographicHash::hash(signStr.toUtf8(), QCryptographicHash::Md5);
    return QString(signData.toHex());
}

void Translator::translateWithBaiduAPI(const QString &text, const QString &from, const QString &to)
{
    // 百度翻译API URL
    QString urlStr = "https://fanyi-api.baidu.com/api/trans/vip/translate";

    // 生成随机数
    qint64 salt = QRandomGenerator::global()->generate64();

    // 生成签名
    QString sign = generateSign(text, salt);

    // 设置请求参数
    QUrlQuery query;
    query.addQueryItem("q", text);
    query.addQueryItem("from", from);
    query.addQueryItem("to", to);
    query.addQueryItem("appid", apiKey.appId);
    query.addQueryItem("salt", QString::number(salt));
    query.addQueryItem("sign", sign);

    // 通过父对象获取APIManager
    QObject *parentObj = parent();
    if (parentObj) {
        APIManager *apiManager = parentObj->findChild<APIManager*>();
        if (apiManager) {
            QNetworkReply *reply = apiManager->sendTranslationRequest(urlStr, query);
            if (reply) {
                // 设置属性以便识别
                reply->setProperty("queryType", "translation");
                qDebug() << "翻译请求已发送:" << text;
            }
        } else {
            qDebug() << "未找到APIManager";
            emit translationError("内部错误: 网络管理器未初始化");
        }
    }
}

void Translator::handleTranslationResponse(const QByteArray &data)
{
    QJsonParseError jsonError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &jsonError);

    if (jsonError.error != QJsonParseError::NoError) {
        emit translationError("数据解析错误");
        return;
    }

    QJsonObject jsonObj = doc.object();

    if (jsonObj.contains("error_code")) {
        int errorCode = jsonObj["error_code"].toInt();
        QString errorMsg = jsonObj["error_msg"].toString();
        emit translationError(QString("API错误 %1: %2").arg(errorCode).arg(errorMsg));
        return;
    }

    if (jsonObj.contains("trans_result")) {
        QJsonArray transArray = jsonObj["trans_result"].toArray();
        QString fromLang = jsonObj["from"].toString();
        QString toLang = jsonObj["to"].toString();

        if (!transArray.isEmpty()) {
            QJsonObject firstTrans = transArray[0].toObject();
            QString srcText = firstTrans["src"].toString();
            QString dstText = firstTrans["dst"].toString();

            emit translationResult(srcText, dstText, fromLang, toLang);
        } else {
            emit translationError("翻译结果为空");
        }
    } else {
        emit translationError("API响应格式错误");
    }
}
