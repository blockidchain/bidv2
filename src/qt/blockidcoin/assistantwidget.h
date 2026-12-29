// Copyright (c) 2026 The blockidcoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef ASSISTANTWIDGET_H
#define ASSISTANTWIDGET_H

#include "qt/blockidcoin/pwidget.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QPair>

class QCheckBox;
class QLabel;
class QLineEdit;
class QNetworkAccessManager;
class QNetworkReply;
class QPushButton;
class QTextEdit;
class QTimer;

/**
 * BID Assistant: a chat page that answers wallet questions (staking, masternodes, sending, sync, errors).
 * Questions go to the BID assistant service (default https://bidexplorer.chainnomy.com/api/assistant,
 * -assistanturl=<url> to change, -assistanturl=0 to turn the online assistant off).
 * With "Share wallet status" on, a short status is sent too: sync, staking, masternode states, balances and
 * recent error messages. Never keys, passphrases, addresses or IPs.
 * Without the service (offline, not set up) the page answers from a built-in FAQ.
 */
class AssistantWidget : public PWidget
{
    Q_OBJECT

public:
    explicit AssistantWidget(blockidcoinGUI* parent);
    ~AssistantWidget();

    /** Error / warning messages the wallet showed, so the assistant can explain them. */
    static void recordMessage(const QString& title, const QString& text);

    void loadClientModel() override;

private Q_SLOTS:
    void onSend();
    void onReply(QNetworkReply* reply);
    void onTimeout();
    void onClear();

private:
    QTextEdit* chat = nullptr;
    QLineEdit* input = nullptr;
    QPushButton* btnSend = nullptr;
    QCheckBox* shareStatus = nullptr;
    QLabel* hint = nullptr;
    QNetworkAccessManager* net = nullptr;
    QNetworkReply* pending = nullptr;
    QTimer* timeout = nullptr;

    QList<QPair<QString, QString>> history; // role, text
    QString lastQuestion;

    void ask(const QString& question);
    void addBubble(const QString& role, const QString& text, const QString& note = QString());
    void setBusy(bool busy);
    QJsonObject walletStatus() const;
    QString offlineAnswer(const QString& question) const;
    QString serviceUrl() const;
    static QString toHtml(const QString& text);
};

#endif // ASSISTANTWIDGET_H
