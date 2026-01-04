#ifndef UIHELPER_H
#define UIHELPER_H

#include <QString>

class UiHelper
{
public:
    static QString getTranslationDirectionText(const QString &fromLang, const QString &toLang);
    static QString formatErrorText(const QString &message);
    static QString formatTranslationResult(const QString &original, const QString &translated,
                                           const QString &fromLang, const QString &toLang,
                                           const QString &partOfSpeech = "");
};

#endif // UIHELPER_H
