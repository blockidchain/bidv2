//Copyright (c) 2019-2020 The PIVX developers
//Copyright (c) 2020 The blockidcoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef TOPBAR_H
#define TOPBAR_H

#include <QWidget>
#include "qt/blockidcoin/pwidget.h"
#include "qt/blockidcoin/lockunlock.h"
#include "amount.h"
#include <QTimer>
#include <QProgressBar>
#include <QLabel>

class QNetworkAccessManager;

class blockidcoinGUI;
class WalletModel;
class ClientModel;

namespace Ui {
class TopBar;
}

class TopBar : public PWidget
{
    Q_OBJECT

public:
    explicit TopBar(blockidcoinGUI* _mainWindow, QWidget *parent = nullptr);
    ~TopBar();

    void showTop();
    void showBottom();

    void loadWalletModel() override;
    void loadClientModel() override;

    void openPassPhraseDialog(AskPassphraseDialog::Mode mode, AskPassphraseDialog::Context ctx);
    void encryptWallet();
    void showUpgradeDialog();

    void run(int type) override;
    void onError(QString error, int type) override;
    void unlockWallet();

public Q_SLOTS:
    void updateBalances(const CAmount& balance, const CAmount& unconfirmedBalance, const CAmount& immatureBalance,
                        const CAmount& watchOnlyBalance, const CAmount& watchUnconfBalance, const CAmount& watchImmatureBalance,
                        const CAmount& delegatedBalance, const CAmount& coldStakedBalance);
    void updateDisplayUnit();

    void setNumConnections(int count);
    void setNumBlocks(int count);
    void setStakingStatusActive(bool fActive);
    void setStakingStatus(bool fGreen, const QString& text, const QString& tooltip);
    void updateStakingStatus();
    void updateHDState(const bool& upgraded, const QString& upgradeError);

Q_SIGNALS:
    void themeChanged(bool isLight);
    void walletSynced(bool isSync);
    void onShowHideColdStakingChanged(bool show);

protected:
    void resizeEvent(QResizeEvent *event) override;
private Q_SLOTS:
    void onBtnReceiveClicked();
    void onThemeClicked();
    void onBtnLockClicked();
    void lockDropdownMouseLeave();
    void lockDropdownClicked(const StateClicked&);
    void refreshStatus();
    void openLockUnlock();
    void onColdStakingClicked();
    void refreshProgressBarSize();
    void expandSync();
private:
    Ui::TopBar *ui;
    LockUnlock *lockUnlockWidget = nullptr;
    QProgressBar* progressBar = nullptr;

    int nDisplayUnit = -1;
    QTimer* timerStakingIcon = nullptr;
    bool isInitializing = true;

    void updateTorIcon();

    // BID 3.0: live BID price (CoinGecko, fallback Sharesbits ticker)
    QNetworkAccessManager* priceNam = nullptr;
    QTimer* timerPrice = nullptr;
    QLabel* labelPrice = nullptr;
    double bidPriceUsd = -1;
    CAmount lastTotalBalance = 0;
    QString availableTitle = tr("Available");
    void fetchPrice();
    void fetchPriceFallback();
    void showPrice();

    // BID 3.0: network info in the top bar (rewards, collateral, blocks to the next collateral change, height)
    QWidget* netInfo = nullptr;
    QLabel* lblStakeReward = nullptr;
    QLabel* lblMnReward = nullptr;
    QLabel* lblCollateral = nullptr;
    QLabel* lblBlocksLeft = nullptr;
    QLabel* lblHeight = nullptr;
    void createNetInfo();
    void updateNetInfo(int height);
};

#endif // TOPBAR_H
