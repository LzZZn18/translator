#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSqlDatabase>
#include "idatabase.h"

// 前置声明
class QNetworkAccessManager;
class Translator;
class Dictionary;
class APIManager;
class UIHelper;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_btnqingchu_clicked();
    void on_btnfanyi_clicked();
    void onNetworkReply(QNetworkReply *reply);

    // 新增：生词本相关槽函数
    void on_btnscbook_clicked();  // 加入生词本按钮
    void refreshVocabularyTable();

    //用于接收模块信号的槽函数
    void onTranslationResult(const QString &original, const QString &translated,
                             const QString &fromLang, const QString &toLang);
    void onDictionaryResult(const QString &word,
                            const QString &phonetic,
                            const QString &partOfSpeech,
                            const QString &definition,
                            const QString &example,
                            const QString &synonyms,
                            const QString &antonyms);
    void onTranslationError(const QString &message);

    //历史记录相关槽函数
    void saveToHistory(const QString &word, const QString &translation,
                       const QString &sourceLang = "en", const QString &targetLang = "zh");

    // 新增：搜索历史记录
    void on_btnSearchlishi_clicked();

    // 新增：生词本搜索功能
    void on_btnSearchscbook_clicked();

    // 新增：清除搜索功能
    void on_btnClearlishi_clicked();  // 清除历史记录搜索
    void on_btnClearscbook_clicked(); // 清除生词本搜索

private:
    Ui::MainWindow *ui;
    QNetworkAccessManager *networkManager;
    IDatabase *m_database;

    // 模块指针
    APIManager *apiManager;
    Translator *translator;
    Dictionary *dictionary;

    void initUI();
    void initHistoryTable();
    void refreshHistoryTable();
    void displayResult(const QString &original, const QString &translated,
                       const QString &fromLang, const QString &toLang,
                       const QString &partOfSpeech = "");
    void displayError(const QString &message);

    //搜索历史记录函数
    void searchHistory(const QString &keyword);

    QSqlDatabase m_db;

    // 新增：生词本相关函数
    void initVocabularyTable();
    bool addToVocabulary(const QString &word, const QString &translation,
                         const QString &sourceLang, const QString &targetLang);
    void removeFromVocabulary(const QString &word);
    void updateVocabularyButtonState(const QString &word);

    // 新增：生词本搜索函数
    void searchVocabulary(const QString &keyword);
};
#endif // MAINWINDOW_H
