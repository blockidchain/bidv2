// Copyright (c) 2026 The blockidcoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "qt/blockidcoin/assistantwidget.h"
#include "qt/blockidcoin/blockidcoingui.h"
#include "qt/blockidcoin/qtutils.h"

#include "chainparams.h"
#include "clientmodel.h"
#include "clientversion.h"
#include "main.h"
#include "masternode-sync.h"
#include "masternode.h"
#include "masternodeconfig.h"
#include "masternodeman.h"
#include "net.h"
#include "timedata.h"
#include "util.h"
#include "walletmodel.h"
#include "wallet/wallet.h"

#include <QCheckBox>
#include <QDateTime>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollBar>
#include <QSettings>
#include <QDesktopServices>
#include <QMouseEvent>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>

static const char* DEFAULT_ASSISTANT_URL = "https://bidexplorer.chainnomy.com/api/assistant";
static const int MAX_HISTORY = 12;      // messages sent with each question
static const int MAX_RECENT = 5;        // recent error messages kept

/** Read-only chat view. (QTextBrowser is not in the depends Qt build, so links are opened here.) */
class AssistantChatView : public QTextEdit
{
public:
    explicit AssistantChatView(QWidget* parent) : QTextEdit(parent)
    {
        setReadOnly(true);
        setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::LinksAccessibleByMouse);
        viewport()->setMouseTracking(true);
    }

protected:
    void mouseMoveEvent(QMouseEvent* e) override
    {
        viewport()->setCursor(anchorAt(e->pos()).isEmpty() ? Qt::IBeamCursor : Qt::PointingHandCursor);
        QTextEdit::mouseMoveEvent(e);
    }
    void mouseReleaseEvent(QMouseEvent* e) override
    {
        const QString href = anchorAt(e->pos());
        if (e->button() == Qt::LeftButton && href.startsWith("https://")) {
            QDesktopServices::openUrl(QUrl(href));
            return;
        }
        QTextEdit::mouseReleaseEvent(e);
    }
};

static QStringList& recentMessages()
{
    static QStringList list;
    return list;
}

/** Private keys and addresses never leave the wallet (in questions too). */
static QString scrubKeys(QString s)
{
    s.replace(QRegularExpression("\\b[1-9A-HJ-NP-Za-km-z]{51,52}\\b"), "<removed-key>");
    s.replace(QRegularExpression("\\b[GXDy][1-9A-HJ-NP-Za-km-z]{33}\\b"), "<address>");
    return s;
}

/** Wallet messages for the status: no keys, addresses, IPs or html, one short line. */
static QString scrub(QString s)
{
    s.replace(QRegularExpression("<[^>]*>"), " "); // html of the original message (before the placeholders below)
    s = scrubKeys(s);
    s.replace(QRegularExpression("\\b\\d{1,3}(\\.\\d{1,3}){3}(:\\d+)?\\b"), "<ip>");
    return s.simplified().left(400);
}

void AssistantWidget::recordMessage(const QString& title, const QString& text)
{
    if (text.trimmed().isEmpty()) return;
    QStringList& list = recentMessages();
    list.append(QDateTime::currentDateTime().toString("HH:mm") + " " + scrub(title.isEmpty() ? text : title + ": " + text));
    while (list.size() > MAX_RECENT) list.removeFirst();
}

AssistantWidget::AssistantWidget(blockidcoinGUI* parent) : PWidget(parent)
{
    this->setStyleSheet(parent->styleSheet());
    setCssProperty(this, "container");

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(40, 24, 40, 24);
    root->setSpacing(12);

    auto* title = new QLabel(tr("BID Assistant"), this);
    setCssTitleScreen(title);
    auto* subtitle = new QLabel(tr("Ask about staking, masternodes, sending coins, sync problems or an error message."), this);
    setCssSubtitleScreen(subtitle);
    subtitle->setWordWrap(true);
    root->addWidget(title);
    root->addWidget(subtitle);

    // quick questions
    auto* quick = new QHBoxLayout();
    quick->setSpacing(8);
    const QList<QPair<QString, QString>> questions = {
        {tr("Why am I not staking?"), tr("Why am I not staking?")},
        {tr("Is my masternode OK?"), tr("Is my masternode OK? How do I set one up?")},
        {tr("Explain my last error"), tr("Explain my last error message and how to fix it.")},
        {tr("How do I send BID?"), tr("How do I send BID safely?")},
    };
    for (const auto& q : questions) {
        auto* b = new QPushButton(q.first, this);
        setCssBtnSecondary(b);
        b->setCursor(Qt::PointingHandCursor);
        const QString text = q.second;
        connect(b, &QPushButton::clicked, [this, text]() { if (!pending) ask(text); });
        quick->addWidget(b);
    }
    quick->addStretch();
    root->addLayout(quick);

    chat = new AssistantChatView(this);
    chat->setFrameShape(QFrame::NoFrame);
    setCssProperty(chat, "edit-primary");
    chat->setMinimumHeight(260);
    root->addWidget(chat, 1);

    auto* row = new QHBoxLayout();
    input = new QLineEdit(this);
    input->setPlaceholderText(tr("Type your question…"));
    input->setMaxLength(1000);
    initCssEditLine(input);
    btnSend = new QPushButton(tr("Ask"), this);
    setCssBtnPrimary(btnSend);
    btnSend->setMinimumWidth(110);
    auto* btnClear = new QPushButton(tr("Clear"), this);
    setCssBtnSecondary(btnClear);
    row->addWidget(input, 1);
    row->addWidget(btnSend);
    row->addWidget(btnClear);
    root->addLayout(row);

    shareStatus = new QCheckBox(tr("Share wallet status for better answers (sync, staking, masternode state, balances, recent errors; never keys, passwords or addresses)"), this);
    setCssProperty(shareStatus, "text-main-grey");
    QSettings settings;
    shareStatus->setChecked(settings.value("assistantShareStatus", true).toBool());
    connect(shareStatus, &QCheckBox::toggled, [](bool on) { QSettings().setValue("assistantShareStatus", on); });
    root->addWidget(shareStatus);

    hint = new QLabel(tr("Answers are generated by AI and can be wrong. BID staff will never ask for your passphrase or private keys."), this);
    setCssProperty(hint, "text-main-grey");
    hint->setWordWrap(true);
    root->addWidget(hint);

    net = new QNetworkAccessManager(this);
    connect(net, &QNetworkAccessManager::finished, this, &AssistantWidget::onReply);
    timeout = new QTimer(this);
    timeout->setSingleShot(true);
    connect(timeout, &QTimer::timeout, this, &AssistantWidget::onTimeout);

    connect(btnSend, &QPushButton::clicked, this, &AssistantWidget::onSend);
    connect(input, &QLineEdit::returnPressed, this, &AssistantWidget::onSend);
    connect(btnClear, &QPushButton::clicked, this, &AssistantWidget::onClear);

    addBubble("assistant", tr("Hi! I'm the BID Assistant. Ask me anything about your BID wallet, for example why you are not staking, "
                              "how to set up a masternode, or what an error message means."));
}

AssistantWidget::~AssistantWidget() {}

void AssistantWidget::loadClientModel() {}

QString AssistantWidget::serviceUrl() const
{
    const std::string url = GetArg("-assistanturl", DEFAULT_ASSISTANT_URL);
    return (url == "0" || url.empty()) ? QString() : QString::fromStdString(url);
}

void AssistantWidget::onSend()
{
    const QString q = input->text().trimmed();
    if (q.isEmpty() || pending) return;
    input->clear();
    ask(q);
}

void AssistantWidget::onClear()
{
    if (pending) return;
    history.clear();
    chat->clear();
}

void AssistantWidget::ask(const QString& question)
{
    addBubble("user", question);
    lastQuestion = question;

    const QString url = serviceUrl();
    if (url.isEmpty()) {
        const QString a = offlineAnswer(question);
        addBubble("assistant", a, tr("built-in help"));
        history.append({"user", question});
        history.append({"assistant", a});
        return;
    }

    history.append({"user", question});
    while (history.size() > MAX_HISTORY) history.removeFirst();

    QJsonArray msgs;
    for (const auto& m : history) {
        QJsonObject o;
        o["role"] = m.first;
        o["content"] = scrubKeys(m.second).left(2000);
        msgs.append(o);
    }
    QJsonObject body;
    body["messages"] = msgs;
    body["version"] = QString::fromStdString(FormatVersionFriendly());
    if (shareStatus->isChecked()) body["status"] = walletStatus();

    QNetworkRequest req{QUrl(url)};
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    req.setRawHeader("User-Agent", QString("BID-Wallet/%1").arg(QString::fromStdString(FormatVersionFriendly())).toUtf8());
    pending = net->post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    timeout->start(70 * 1000);
    setBusy(true);
}

void AssistantWidget::onTimeout()
{
    if (pending) pending->abort(); // onReply handles it as a failure
}

void AssistantWidget::onReply(QNetworkReply* reply)
{
    reply->deleteLater();
    if (reply != pending) return;
    pending = nullptr;
    timeout->stop();
    setBusy(false);

    const QByteArray data = reply->readAll();
    const QJsonObject obj = QJsonDocument::fromJson(data).object();
    const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

    if (reply->error() == QNetworkReply::NoError && obj.contains("answer")) {
        const QString a = obj.value("answer").toString();
        addBubble("assistant", a);
        history.append({"assistant", a});
        return;
    }

    // Service unreachable, not set up or busy: answer from the built-in help instead.
    history.removeLast(); // the question goes again next time
    QString why = obj.value("error").toString();
    if (why.isEmpty()) why = (code == 0) ? tr("The online assistant can't be reached.") : tr("The online assistant is not available right now.");
    addBubble("assistant", offlineAnswer(lastQuestion), why + " " + tr("This is the built-in help."));
}

void AssistantWidget::setBusy(bool busy)
{
    btnSend->setEnabled(!busy);
    btnSend->setText(busy ? tr("Thinking…") : tr("Ask"));
    input->setEnabled(!busy);
    if (!busy) input->setFocus();
}

void AssistantWidget::addBubble(const QString& role, const QString& text, const QString& note)
{
    const bool me = role == "user";
    const QString who = me ? tr("You") : tr("BID Assistant");
    const QString color = me ? "#33C3FF" : "#4CF0AA";
    QString html = QString("<div style=\"margin:10px 0;\"><b style=\"color:%1;\">%2</b><br>%3").arg(color, who, toHtml(text));
    if (!note.isEmpty()) html += QString("<br><i style=\"color:#8FB3DA; font-size:11px;\">%1</i>").arg(note.toHtmlEscaped());
    html += "</div>";
    chat->append(html);
    chat->verticalScrollBar()->setValue(chat->verticalScrollBar()->maximum());
}

/** The small markdown the service uses: **bold**, `code`, lists, links. */
QString AssistantWidget::toHtml(const QString& text)
{
    QString h = text.toHtmlEscaped();
    h.replace(QRegularExpression("\\*\\*(.+?)\\*\\*"), "<b>\\1</b>");
    h.replace(QRegularExpression("`([^`]+)`"), "<code style=\"color:#4CF0AA;\">\\1</code>");
    h.replace(QRegularExpression("(https?://[^\\s<]+[^\\s<.,;:)])"), "<a style=\"color:#33C3FF;\" href=\"\\1\">\\1</a>");
    h.replace(QRegularExpression("(^|\\n)[-*] "), "\\1&nbsp;&nbsp;• ");
    h.replace("\n", "<br>");
    return h;
}

QJsonObject AssistantWidget::walletStatus() const
{
    QJsonObject st;
    st["wallet_version"] = QString::fromStdString(FormatVersionFriendly());
    st["network"] = QString::fromStdString(Params().NetworkIDString());
    st["connections"] = clientModel ? clientModel->getNumConnections() : (int)vNodes.size();
    st["blockchain_synced"] = masternodeSync.IsBlockchainSynced();
    st["masternode_list_synced"] = !masternodeSync.NotCompleted();

    int height = -1;
    {
        TRY_LOCK(cs_main, lockMain);
        if (lockMain && chainActive.Tip()) {
            height = chainActive.Height();
            st["block_height"] = height;
            st["last_block_minutes_ago"] = (int)((GetAdjustedTime() - chainActive.Tip()->GetBlockTime()) / 60);
        }
    }
    if (height >= 0) {
        const int next = height + 1;
        st["phase"] = GetBIDPhase(next);
        st["pos_started"] = next > Params().GetConsensus().height_last_PoW;
        st["masternode_collateral_now"] = (qint64)GetMNCollateral(next);
    }

    if (walletModel) {
        switch (walletModel->getEncryptionStatus()) {
            case WalletModel::Unencrypted: st["wallet"] = "not encrypted"; break;
            case WalletModel::Locked: st["wallet"] = "encrypted, locked"; break;
            case WalletModel::Unlocked: st["wallet"] = "encrypted, unlocked"; break;
            case WalletModel::UnlockedForStaking: st["wallet"] = "encrypted, unlocked for staking only"; break;
        }
        auto bid = [](CAmount a) { return QString::number((double)a / COIN, 'f', 2); };
        st["balance_available"] = bid(walletModel->getBalance());
        st["balance_immature"] = bid(walletModel->getImmatureBalance());
        st["balance_unconfirmed"] = bid(walletModel->getUnconfirmedBalance());
        st["balance_locked"] = bid(walletModel->getLockedBalance());
    }

    if (pwalletMain) {
        st["staking_enabled_in_config"] = GetBoolArg("-staking", true);
        TRY_LOCK(cs_main, lockMain);
        if (lockMain) {
            TRY_LOCK(pwalletMain->cs_wallet, lockWallet);
            if (lockWallet) {
                st["staking_active"] = pwalletMain->pStakerStatus && pwalletMain->pStakerStatus->IsActive();
                std::vector<COutput> vCoins;
                pwalletMain->StakeableCoins(&vCoins);
                st["stakeable_outputs"] = (int)vCoins.size(); // 1,000+ BID, mature, unlocked
                st["staking_balance"] = QString::number((double)pwalletMain->GetStakingBalance(false) / COIN, 'f', 2);
            }
        }
    }

    QJsonArray mns;
    int i = 0;
    for (const CMasternodeConfig::CMasternodeEntry& mne : masternodeConfig.getEntries()) {
        QJsonObject m;
        m["name"] = QString("masternode %1").arg(++i);
        int nIndex;
        if (!mne.castOutputIndex(nIndex)) { m["status"] = "bad output index in masternode.conf"; mns.append(m); continue; }
        CMasternode* pmn = mnodeman.Find(CTxIn(uint256S(mne.getTxHash()), uint32_t(nIndex)));
        if (!pmn) {
            m["status"] = "not in the network list (offline or not started)";
        } else {
            m["status"] = QString::fromStdString(pmn->Status());
            m["last_ping_minutes_ago"] = (int)((GetAdjustedTime() - pmn->lastPing.sigTime) / 60);
            if (height >= 0) m["collateral_matches_phase"] = pmn->nCollateralValue == GetMNCollateral(height + 1) * COIN;
        }
        mns.append(m);
    }
    st["my_masternodes"] = mns;

    const QString warn = QString::fromStdString(GetWarnings("statusbar"));
    if (!warn.isEmpty()) st["node_warning"] = scrub(warn);
    st["recent_errors"] = QJsonArray::fromStringList(recentMessages());
    return st;
}

/** Built-in help: used when the online assistant can't be reached. Uses the wallet status for staking. */
QString AssistantWidget::offlineAnswer(const QString& question) const
{
    const QString q = question.toLower();
    auto has = [&q](std::initializer_list<const char*> words) {
        for (const char* w : words) if (q.contains(QString::fromUtf8(w))) return true;
        return false;
    };

    if (has({"error", "fail", "wrong", "problem", "explain"})) {
        const QStringList& r = recentMessages();
        if (r.isEmpty()) return tr("I don't see any recent error messages in this wallet. Copy the exact message here and I'll explain it.");
        return tr("Recent messages in this wallet:\n") + "- " + r.join("\n- ") +
               tr("\n\nCommon causes:\n- **Insufficient funds**: part of the balance is immature (recent rewards), locked (premine vesting or masternode collateral) or unconfirmed.\n"
                  "- **Wallet locked**: unlock it with your passphrase.\n- **Invalid address**: a BID address starts with \"G\" and has 34 characters.\n"
                  "- **Masternode not in list**: the VPS is offline, not synced, port 8351 is closed, or the IP/key in masternode.conf is wrong.");
    }
    if (has({"stak", "stake", "reward"})) {
        const QJsonObject st = walletStatus();
        QStringList why;
        if (!st.value("pos_started").toBool(true)) why << tr("Staking starts at block 1001 (blocks 2–1000 are PoW).");
        if (!st.value("blockchain_synced").toBool()) why << tr("The wallet is not synced yet. Wait until the top bar shows it is synced.");
        if (st.value("connections").toInt() == 0) why << tr("No connections. Check your internet connection and firewall.");
        if (st.value("wallet").toString() == "encrypted, locked") why << tr("The wallet is locked. Unlock it \"for staking only\" (top bar lock icon).");
        if (!st.value("staking_enabled_in_config").toBool(true)) why << tr("Staking is turned off in blockidcoin.conf (staking=0).");
        if (st.contains("stakeable_outputs") && st.value("stakeable_outputs").toInt() == 0)
            why << tr("No coins can stake yet. Each output must be 1,000 BID or more and 100 blocks deep. Send 1,000+ BID to your own address in one amount, then wait about 100 minutes.");
        QString a = why.isEmpty() ? tr("Everything needed for staking looks fine. Staking rewards are random: the more coins you stake, the more often you win a block (0.75 BID per block in phase 0, plus 20% of the fees).")
                                  : tr("Here is what I see:\n- ") + why.join("\n- ");
        return a + tr("\n\nRequirements: synced wallet, peers, wallet unlocked for staking, outputs of 1,000+ BID that are 100 blocks deep.");
    }
    if (has({"masternode", "master node", "collateral", "mn"})) {
        return tr("**Masternode setup**\n1. Send exactly the collateral (10,000 BID in phase 0, +5,000 each phase) to a new address of your own in one transaction. Wait 15+ confirmations.\n"
                  "2. Console: `createmasternodekey` and `getmasternodeoutputs`.\n"
                  "3. On a VPS with a fixed IP and port 8351 open, set in blockidcoin.conf: `masternode=1`, `masternodeprivkey=<key>`, `externalip=<IP>`, `masternodeaddr=<IP>:8351`, then start blockidcoind.\n"
                  "4. In masternode.conf add: `<alias> <IP>:8351 <key> <txhash> <index>` and restart the wallet.\n"
                  "5. Start it from the Masternodes page. It becomes ENABLED after a few minutes.\n\n"
                  "After a phase change the old collateral is accepted for 50 blocks but not paid: move to the new amount.");
    }
    if (has({"send", "transfer", "withdraw"})) {
        return tr("**Sending BID**\n1. Open Send, paste the address (starts with \"G\"), enter the amount.\n2. Check the address carefully: a transaction can't be reversed.\n"
                  "3. Click Send and confirm. The scam check warns about risky addresses.\nLocked vesting coins and masternode collateral can't be sent.");
    }
    if (has({"receive", "address", "deposit"})) {
        return tr("Open **Receive** and copy your address (it starts with \"G\"). You can create new addresses there too.");
    }
    if (has({"sync", "connect", "peer", "stuck", "fork", "block"})) {
        return tr("**Sync problems**\n- Make sure port 8351 isn't blocked and you have internet.\n"
                  "- Compare your block height with https://bidexplorer.chainnomy.com\n"
                  "- If stuck: restart the wallet. Still stuck: Settings → Wallet repair → resync. Your coins are safe in wallet.dat.\n"
                  "- You can add the seed nodes to blockidcoin.conf: `addnode=155.138.149.22:8351`, `addnode=199.247.1.227:8351`, `addnode=104.156.233.29:8351`.");
    }
    if (has({"backup", "encrypt", "password", "passphrase", "safe", "seed", "private key"})) {
        return tr("**Keep your wallet safe**\n- Encrypt it: Settings → Encrypt wallet. The passphrase can't be recovered.\n"
                  "- Back up wallet.dat: Settings → Backup wallet. Keep copies offline.\n"
                  "- Never share your passphrase, private keys or wallet.dat. BID staff will never ask for them.");
    }
    if (has({"price", "buy", "sell", "exchange", "trade"})) {
        return tr("The top bar shows the live BID price. BID trades on Sharesbits. I can't give investment advice.");
    }
    return tr("I can help with staking, masternodes, sending and receiving, sync problems, wallet safety and error messages. "
              "The online assistant isn't available right now, so try one of those topics, or visit https://blockidcoin.com");
}
