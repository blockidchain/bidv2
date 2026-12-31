//Copyright (c) 2019-2020 The PIVX developers
//Copyright (c) 2020 The blockidcoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "qt/blockidcoin/topbar.h"
#include "qt/blockidcoin/forms/ui_topbar.h"
#include "qt/blockidcoin/lockunlock.h"
#include "qt/blockidcoin/qtutils.h"
#include "qt/blockidcoin/receivedialog.h"
#include "qt/blockidcoin/loadingdialog.h"
#include "askpassphrasedialog.h"

#include "bitcoinunits.h"
#include "clientmodel.h"
#include "qt/guiconstants.h"
#include "qt/guiutil.h"
#include "optionsmodel.h"
#include "qt/platformstyle.h"
#include "walletmodel.h"
#include "addresstablemodel.h"
#include "guiinterface.h"

#include "masternode-sync.h"
#include "main.h"
#include "chainparams.h"
#include "wallet/wallet.h"

#include <QGridLayout>
#include <QPixmap>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>

#define REQUEST_UPGRADE_WALLET 1

TopBar::TopBar(blockidcoinGUI* _mainWindow, QWidget *parent) :
    PWidget(_mainWindow, parent),
    ui(new Ui::TopBar)
{
    ui->setupUi(this);

    // Set parent stylesheet
    this->setStyleSheet(_mainWindow->styleSheet());
    /* Containers */
    ui->containerTop->setContentsMargins(10, 4, 10, 10);
#ifdef Q_OS_MAC
    ui->containerTop->load("://bg-dashboard-banner");
    setCssProperty(ui->containerTop,"container-topbar-no-image");
#else
    ui->containerTop->setProperty("cssClass", "container-top");
#endif

    std::initializer_list<QWidget*> lblTitles = {ui->labelTitle1, ui->labelTitle3, ui->labelTitle4, ui->labelTitleVesting};
    setCssProperty(lblTitles, "text-title-topbar");
    QFont font;
    font.setWeight(QFont::Light);
    Q_FOREACH (QWidget* w, lblTitles) { w->setFont(font); }

    // Amount information top
    ui->widgetTopAmount->setVisible(false);
    setCssProperty({ui->labelAmountTopBID}, "amount-small-topbar");
    setCssProperty({ui->labelAmountBID}, "amount-topbar");
    setCssProperty({ui->labelPendingBID, ui->labelImmatureBID, ui->labelVestingBID}, "amount-small-topbar");
    ui->containerVesting->setVisible(false);

    // BID 3.0: live price under the balance. Every 5 minutes; off with -showprice=0, and off by default behind a proxy / Tor.
    if (GetBoolArg("-showprice", !(mapArgs.count("-proxy") || mapArgs.count("-onion")))) {
        labelPrice = new QLabel(this); // placed in the network info grid (the balance column has no room: top bar is 200 px)
        setCssProperty(labelPrice, "amount-small-topbar");
        priceNam = new QNetworkAccessManager(this);
        timerPrice = new QTimer(this);
        connect(timerPrice, &QTimer::timeout, this, &TopBar::fetchPrice);
        timerPrice->start(5 * 60 * 1000);
        QTimer::singleShot(3000, this, &TopBar::fetchPrice);
    }
    createNetInfo();

    // Progress Sync
    progressBar = new QProgressBar(ui->layoutSync);
    progressBar->setRange(1, 10);
    progressBar->setValue(4);
    progressBar->setTextVisible(false);
    progressBar->setMaximumHeight(2);
    progressBar->setMaximumWidth(36);
    setCssProperty(progressBar, "progress-sync");
    progressBar->show();
    progressBar->raise();
    progressBar->move(0, 34);

    ui->pushButtonFAQ->setButtonClassStyle("cssClass", "btn-check-faq");
    ui->pushButtonFAQ->setButtonText(tr("FAQ"));
    ui->pushButtonWalletConf->setButtonClassStyle("cssClass", "btn-check-conf");
    ui->pushButtonWalletConf->setButtonText(tr("Wallet Conf"));
    ui->pushButtonMNConf->setButtonClassStyle("cssClass", "btn-check-mnconf");
    ui->pushButtonMNConf->setButtonText(tr("Masternode Conf"));

    ui->pushButtonHDUpgrade->setButtonClassStyle("cssClass", "btn-check-hd-upgrade");
    ui->pushButtonHDUpgrade->setButtonText(tr("Upgrade to HD Wallet"));
    ui->pushButtonHDUpgrade->setNoIconText("HD");

    ui->pushButtonConnection->setButtonClassStyle("cssClass", "btn-check-connect-inactive");
    ui->pushButtonConnection->setButtonText(tr("No Connection"));

    //ui->pushButtonTor->setButtonClassStyle("cssClass", "btn-check-tor-inactive");
    //ui->pushButtonTor->setButtonText(tr("Tor Disabled"));
    //ui->pushButtonTor->setChecked(false);

    ui->pushButtonStack->setButtonClassStyle("cssClass", "btn-check-stack-inactive");
    ui->pushButtonStack->setButtonText(tr("Staking Disabled"));

    ui->pushButtonColdStaking->setButtonClassStyle("cssClass", "btn-check-cold-staking-inactive");
    ui->pushButtonColdStaking->setButtonText(tr("Cold Staking Disabled"));
    ui->pushButtonColdStaking->setVisible(true); // BID: cold staking toggle shown (it was hidden)

    ui->pushButtonSync->setButtonClassStyle("cssClass", "btn-check-sync");
    ui->pushButtonSync->setButtonText(tr(" %54 Synchronizing.."));

    ui->pushButtonLock->setButtonClassStyle("cssClass", "btn-check-lock");

    // BID 3.0: theme switch back on (light / electric blue)
    if (isLightTheme()) {
        ui->pushButtonTheme->setButtonClassStyle("cssClass", "btn-check-theme-light");
        ui->pushButtonTheme->setButtonText(tr("Light Theme"));
    } else {
        ui->pushButtonTheme->setButtonClassStyle("cssClass", "btn-check-theme-dark");
        ui->pushButtonTheme->setButtonText(tr("Electric Blue Theme"));
    }

    setCssProperty(ui->qrContainer, "container-qr");
    setCssProperty(ui->pushButtonQR, "btn-qr");

    // QR image
    QPixmap pixmap("://img-qr-test");
    ui->btnQr->setIcon(
                QIcon(pixmap.scaled(
                         70,
                         70,
                         Qt::KeepAspectRatio))
                );

    ui->pushButtonLock->setButtonText(tr("Wallet Locked "));
    ui->pushButtonLock->setButtonClassStyle("cssClass", "btn-check-status-lock");


    connect(ui->pushButtonQR, &QPushButton::clicked, this, &TopBar::onBtnReceiveClicked);
    connect(ui->btnQr, &QPushButton::clicked, this, &TopBar::onBtnReceiveClicked);
    connect(ui->pushButtonLock, &ExpandableButton::Mouse_Pressed, this, &TopBar::onBtnLockClicked);
    connect(ui->pushButtonTheme, &ExpandableButton::Mouse_Pressed, this, &TopBar::onThemeClicked);
    connect(ui->pushButtonFAQ, &ExpandableButton::Mouse_Pressed, [this](){window->openFAQ();});
    // BID: open blockidcoin.conf / masternode.conf straight from the top bar
    connect(ui->pushButtonWalletConf, &ExpandableButton::Mouse_Pressed, [this](){
        if (!GUIUtil::openConfigfile()) inform(tr("Unable to open blockidcoin.conf with the default application"));
    });
    connect(ui->pushButtonMNConf, &ExpandableButton::Mouse_Pressed, [this](){
        if (!GUIUtil::openMNConfigfile()) inform(tr("Unable to open masternode.conf with the default application"));
    });
    connect(ui->pushButtonColdStaking, &ExpandableButton::Mouse_Pressed, this, &TopBar::onColdStakingClicked);
    connect(ui->pushButtonSync, &ExpandableButton::Mouse_HoverLeave, this, &TopBar::refreshProgressBarSize);
    connect(ui->pushButtonSync, &ExpandableButton::Mouse_Hover, this, &TopBar::refreshProgressBarSize);
    connect(ui->pushButtonSync, &ExpandableButton::Mouse_Pressed, [this](){window->goToSettingsInfo();});
    connect(ui->pushButtonConnection, &ExpandableButton::Mouse_Pressed, [this](){window->openNetworkMonitor();});
}

void TopBar::onThemeClicked()
{
    // Store theme
    bool lightTheme = !isLightTheme();

    setTheme(lightTheme);

    if (lightTheme) {
        ui->pushButtonTheme->setButtonClassStyle("cssClass", "btn-check-theme-light",  true);
        ui->pushButtonTheme->setButtonText(tr("Light Theme"));
    } else {
        ui->pushButtonTheme->setButtonClassStyle("cssClass", "btn-check-theme-dark", true);
        ui->pushButtonTheme->setButtonText(tr("Electric Blue Theme"));
    }
    updateStyle(ui->pushButtonTheme);

    Q_EMIT themeChanged(lightTheme);
}

void TopBar::onBtnLockClicked()
{
    if (walletModel) {
        if (walletModel->getEncryptionStatus() == WalletModel::Unencrypted) {
            encryptWallet();
        } else {
            if (!lockUnlockWidget) {
                lockUnlockWidget = new LockUnlock(window);
                lockUnlockWidget->setStyleSheet("margin:0px; padding:0px;");
                connect(lockUnlockWidget, &LockUnlock::Mouse_Leave, this, &TopBar::lockDropdownMouseLeave);
                connect(ui->pushButtonLock, &ExpandableButton::Mouse_HoverLeave, [this]() {
                    QMetaObject::invokeMethod(this, "lockDropdownMouseLeave", Qt::QueuedConnection);
                });
                connect(lockUnlockWidget, &LockUnlock::lockClicked ,this, &TopBar::lockDropdownClicked);
            }

            lockUnlockWidget->updateStatus(walletModel->getEncryptionStatus());
            if (ui->pushButtonLock->width() <= 40) {
                ui->pushButtonLock->setExpanded();
            }
            // Keep it open
            ui->pushButtonLock->setKeepExpanded(true);
            QMetaObject::invokeMethod(this, "openLockUnlock", Qt::QueuedConnection);
        }
    }
}

void TopBar::openLockUnlock()
{
    lockUnlockWidget->setFixedWidth(ui->pushButtonLock->width());
    lockUnlockWidget->adjustSize();

    lockUnlockWidget->move(
            ui->pushButtonLock->pos().rx() + window->getNavWidth() + 10,
            ui->pushButtonLock->y() + 36
    );

    lockUnlockWidget->raise();
    lockUnlockWidget->activateWindow();
    lockUnlockWidget->show();
}

void TopBar::openPassPhraseDialog(AskPassphraseDialog::Mode mode, AskPassphraseDialog::Context ctx)
{
    if (!walletModel)
        return;

    showHideOp(true);
    AskPassphraseDialog *dlg = new AskPassphraseDialog(mode, window, walletModel, ctx);
    dlg->adjustSize();
    openDialogWithOpaqueBackgroundY(dlg, window);

    refreshStatus();
    dlg->deleteLater();
}

void TopBar::encryptWallet()
{
    return openPassPhraseDialog(AskPassphraseDialog::Mode::Encrypt, AskPassphraseDialog::Context::Encrypt);
}

void TopBar::unlockWallet()
{
    if (!walletModel)
        return;
    // Unlock wallet when requested by wallet model (if unlocked or unlocked for staking only)
    if (walletModel->isWalletLocked(false))
        return openPassPhraseDialog(AskPassphraseDialog::Mode::Unlock, AskPassphraseDialog::Context::Unlock_Full);
}

static bool isExecuting = false;

void TopBar::lockDropdownClicked(const StateClicked& state)
{
    lockUnlockWidget->close();
    if (walletModel && !isExecuting) {
        isExecuting = true;

        switch (lockUnlockWidget->lock) {
            case 0: {
                if (walletModel->getEncryptionStatus() == WalletModel::Locked)
                    break;
                walletModel->setWalletLocked(true);
                ui->pushButtonLock->setButtonText(tr("Wallet Locked"));
                ui->pushButtonLock->setButtonClassStyle("cssClass", "btn-check-status-lock", true);
                // Directly update the staking status icon when the wallet is manually locked here
                // so the feedback is instant (no need to wait for the polling timeout)
                setStakingStatusActive(false);
                break;
            }
            case 1: {
                if (walletModel->getEncryptionStatus() == WalletModel::Unlocked)
                    break;
                showHideOp(true);
                AskPassphraseDialog *dlg = new AskPassphraseDialog(AskPassphraseDialog::Mode::Unlock, window, walletModel,
                                        AskPassphraseDialog::Context::ToggleLock);
                dlg->adjustSize();
                openDialogWithOpaqueBackgroundY(dlg, window);
                if (walletModel->getEncryptionStatus() == WalletModel::Unlocked) {
                    ui->pushButtonLock->setButtonText(tr("Wallet Unlocked"));
                    ui->pushButtonLock->setButtonClassStyle("cssClass", "btn-check-status-unlock", true);
                }
                dlg->deleteLater();
                break;
            }
            case 2: {
                WalletModel::EncryptionStatus status = walletModel->getEncryptionStatus();
                if (status == WalletModel::UnlockedForStaking)
                    break;

                if (status == WalletModel::Unlocked) {
                    walletModel->lockForStakingOnly();
                } else {
                    showHideOp(true);
                    AskPassphraseDialog *dlg = new AskPassphraseDialog(AskPassphraseDialog::Mode::UnlockAnonymize,
                                                                       window, walletModel,
                                                                       AskPassphraseDialog::Context::ToggleLock);
                    dlg->adjustSize();
                    openDialogWithOpaqueBackgroundY(dlg, window);
                    dlg->deleteLater();
                }
                if (walletModel->getEncryptionStatus() == WalletModel::UnlockedForStaking) {
                    ui->pushButtonLock->setButtonText(tr("Wallet Unlocked for staking"));
                    ui->pushButtonLock->setButtonClassStyle("cssClass", "btn-check-status-staking", true);
                }
                break;
            }
        }

        ui->pushButtonLock->setKeepExpanded(false);
        ui->pushButtonLock->setSmall();
        ui->pushButtonLock->update();

        isExecuting = false;
    }
}

void TopBar::lockDropdownMouseLeave()
{
    if (lockUnlockWidget->isVisible() && !lockUnlockWidget->isHovered()) {
        lockUnlockWidget->hide();
        ui->pushButtonLock->setKeepExpanded(false);
        ui->pushButtonLock->setSmall();
        ui->pushButtonLock->update();
    }
}

void TopBar::onBtnReceiveClicked()
{
    if (walletModel) {
        QString addressStr = walletModel->getAddressTableModel()->getAddressToShow();
        if (addressStr.isNull()) {
            inform(tr("Error generating address"));
            return;
        }
        showHideOp(true);
        ReceiveDialog *receiveDialog = new ReceiveDialog(window);
        receiveDialog->updateQr(addressStr);
        if (openDialogWithOpaqueBackground(receiveDialog, window)) {
            inform(tr("Address Copied"));
        }
        receiveDialog->deleteLater();
    }
}

void TopBar::showTop()
{
    if (ui->bottom_container->isVisible()) {
        ui->bottom_container->setVisible(false);
        ui->widgetTopAmount->setVisible(true);
        this->setFixedHeight(75);
    }
}

void TopBar::showBottom()
{
    ui->widgetTopAmount->setVisible(false);
    ui->bottom_container->setVisible(true);
    this->setFixedHeight(200);
    this->adjustSize();
}

void TopBar::onColdStakingClicked()
{
    bool isColdStakingEnabled = walletModel->isColdStaking();
    ui->pushButtonColdStaking->setChecked(isColdStakingEnabled);

    bool show = (isInitializing) ? walletModel->getOptionsModel()->isColdStakingScreenEnabled() :
            walletModel->getOptionsModel()->invertColdStakingScreenStatus();
    QString className;
    QString text;

    if (isColdStakingEnabled) {
        text = "Cold Staking Active";
        className = (show) ? "btn-check-cold-staking-checked" : "btn-check-cold-staking-unchecked";
    } else if (show) {
        className = "btn-check-cold-staking";
        text = "Cold Staking Enabled";
    } else {
        className = "btn-check-cold-staking-inactive";
        text = "Cold Staking Disabled";
    }

    ui->pushButtonColdStaking->setButtonClassStyle("cssClass", className, true);
    ui->pushButtonColdStaking->setButtonText(text);
    updateStyle(ui->pushButtonColdStaking);

    Q_EMIT onShowHideColdStakingChanged(show);
}

TopBar::~TopBar()
{
    if (timerStakingIcon) {
        timerStakingIcon->stop();
    }
    delete ui;
}

void TopBar::loadClientModel()
{
    if (clientModel) {
        // Keep up to date with client
        setNumConnections(clientModel->getNumConnections());
        connect(clientModel, &ClientModel::numConnectionsChanged, this, &TopBar::setNumConnections);

        setNumBlocks(clientModel->getNumBlocks());
        connect(clientModel, &ClientModel::numBlocksChanged, this, &TopBar::setNumBlocks);

        timerStakingIcon = new QTimer(ui->pushButtonStack);
        connect(timerStakingIcon, &QTimer::timeout, this, &TopBar::updateStakingStatus);
        timerStakingIcon->start(15000);
        updateStakingStatus();
    }
}

void TopBar::setStakingStatusActive(bool fActive)
{
    setStakingStatus(fActive, fActive ? tr("Staking active") : tr("Staking disabled"), QString());
}

void TopBar::setStakingStatus(bool fGreen, const QString& text, const QString& tooltip)
{
    ui->pushButtonStack->setButtonText(text);
    ui->pushButtonStack->setToolTip(tooltip);
    if (ui->pushButtonStack->isChecked() != fGreen) {
        ui->pushButtonStack->setChecked(fGreen);
        ui->pushButtonStack->setButtonClassStyle("cssClass", (fGreen ?
                                                                "btn-check-stack" :
                                                                "btn-check-stack-inactive"), true);
    }
}

// BID 3.0: the old icon was green only if a kernel search happened in the last 30 s and was checked every 50 s,
// so a wallet that was staking (or whose coins were maturing after a stake) showed "disabled".
// Green = staking is on and the wallet can stake; the text says if it is searching now or waiting for mature coins.
void TopBar::updateStakingStatus()
{
    if (!walletModel) return;
    if (!walletModel->isStakingEnabled()) {
        setStakingStatus(false, tr("Staking disabled"), tr("Staking is turned off in blockidcoin.conf (staking=0)."));
        return;
    }
    if (walletModel->isWalletLocked()) {
        setStakingStatus(false, tr("Staking disabled (wallet locked)"), tr("Unlock the wallet \"for staking only\" to stake."));
        return;
    }
    if (walletModel->isStakingStatusActive()) {
        setStakingStatus(true, tr("Staking active"), tr("The wallet is searching for blocks with its coins."));
        return;
    }
    const int nCoins = walletModel->stakeableCoinsCount();
    if (nCoins > 0) {
        setStakingStatus(true, tr("Staking enabled"), tr("%1 coins ready to stake. Waiting for sync / peers or the next block.").arg(nCoins));
    } else {
        setStakingStatus(true, tr("Staking enabled (waiting for mature coins)"),
                         tr("No coins can stake right now. Coins that just staked are Immature for 90 blocks; "
                            "other coins need 1,000+ BID in one output and 100 confirmations."));
    }

    // Taking advantage of this timer to update Tor status if needed.
    //updateTorIcon();
}

void TopBar::setNumConnections(int count)
{
    if (count > 0) {
        if (!ui->pushButtonConnection->isChecked()) {
            ui->pushButtonConnection->setChecked(true);
            ui->pushButtonConnection->setButtonClassStyle("cssClass", "btn-check-connect", true);
        }
    } else {
        if (ui->pushButtonConnection->isChecked()) {
            ui->pushButtonConnection->setChecked(false);
            ui->pushButtonConnection->setButtonClassStyle("cssClass", "btn-check-connect-inactive", true);
        }
    }

    ui->pushButtonConnection->setButtonText(tr("%n active connection(s)", "", count));
}

void TopBar::setNumBlocks(int count)
{
    if (!clientModel)
        return;

    updateNetInfo(count);

    // Acquire current block source
    enum BlockSource blockSource = clientModel->getBlockSource();
    std::string text = "";
    switch (blockSource) {
        case BLOCK_SOURCE_NETWORK:
            text = "Synchronizing..";
            break;
        case BLOCK_SOURCE_DISK:
            text = "Importing blocks from disk..";
            break;
        case BLOCK_SOURCE_REINDEX:
            text = "Reindexing blocks on disk..";
            break;
        case BLOCK_SOURCE_NONE:
            // Case: not Importing, not Reindexing and no network connection
            text = "No block source available..";
            ui->pushButtonSync->setChecked(false);
            break;
    }

    bool needState = true;
    if (masternodeSync.IsBlockchainSynced()) {
        // chain synced
        Q_EMIT walletSynced(true);
        if (masternodeSync.IsSynced()) {
            // Node synced
            ui->pushButtonSync->setButtonText(tr("Synchronized - Block: %1").arg(QString::number(count)));
            progressBar->setRange(0,100);
            progressBar->setValue(100);
            return;
        } else {

            // TODO: Show out of sync warning
            int nAttempt = masternodeSync.RequestedMasternodeAttempt < MASTERNODE_SYNC_THRESHOLD ?
                       masternodeSync.RequestedMasternodeAttempt + 1 :
                       MASTERNODE_SYNC_THRESHOLD;
            int progress = nAttempt + (masternodeSync.RequestedMasternodeAssets - 1) * MASTERNODE_SYNC_THRESHOLD;
            if (progress >= 0) {
                // todo: MN progress..
                text = strprintf("%s - Block: %d", masternodeSync.GetSyncStatus(), count);
                //progressBar->setMaximum(4 * MASTERNODE_SYNC_THRESHOLD);
                //progressBar->setValue(progress);
                needState = false;
            }
        }
    } else {
        Q_EMIT walletSynced(false);
    }

    if (needState) {
        // Represent time from last generated block in human readable text
        QDateTime lastBlockDate = clientModel->getLastBlockDate();
        QDateTime currentDate = QDateTime::currentDateTime();
        int secs = lastBlockDate.secsTo(currentDate);

        QString timeBehindText;
        const int HOUR_IN_SECONDS = 60 * 60;
        const int DAY_IN_SECONDS = 24 * 60 * 60;
        const int WEEK_IN_SECONDS = 7 * 24 * 60 * 60;
        const int YEAR_IN_SECONDS = 31556952; // Average length of year in Gregorian calendar
        if (secs < 2 * DAY_IN_SECONDS) {
            timeBehindText = tr("%n hour(s)", "", secs / HOUR_IN_SECONDS);
        } else if (secs < 2 * WEEK_IN_SECONDS) {
            timeBehindText = tr("%n day(s)", "", secs / DAY_IN_SECONDS);
        } else if (secs < YEAR_IN_SECONDS) {
            timeBehindText = tr("%n week(s)", "", secs / WEEK_IN_SECONDS);
        } else {
            int years = secs / YEAR_IN_SECONDS;
            int remainder = secs % YEAR_IN_SECONDS;
            timeBehindText = tr("%1 and %2").arg(tr("%n year(s)", "", years)).arg(
                    tr("%n week(s)", "", remainder / WEEK_IN_SECONDS));
        }
        QString timeBehind(" behind. Scanning block ");
        QString str = timeBehindText + timeBehind + QString::number(count);
        text = str.toStdString();

        progressBar->setMaximum(1000000000);
        progressBar->setValue(clientModel->getVerificationProgress() * 1000000000.0 + 0.5);
    }

    if (text.empty()) {
        text = "No block source available..";
    }

    ui->pushButtonSync->setButtonText(tr(text.data()));
}

void TopBar::showUpgradeDialog()
{
    QString title = tr("Wallet Upgrade");
    if (ask(title,
            tr("Upgrading to HD wallet will improve\nthe wallet's reliability and security.\n\n\n"
                    "NOTE: after the upgrade, a new \nbackup will be created.\n"))) {

        std::unique_ptr<WalletModel::UnlockContext> pctx = MakeUnique<WalletModel::UnlockContext>(walletModel->requestUnlock());
        if (!pctx->isValid()) {
            warn(tr("Upgrade Wallet"), tr("Wallet unlock cancelled"));
            return;
        }
        // Action performed on a separate thread, it's locking cs_main and cs_wallet.
        LoadingDialog *dialog = new LoadingDialog(window);
        dialog->execute(this, REQUEST_UPGRADE_WALLET, std::move(pctx));
        openDialogWithOpaqueBackgroundFullScreen(dialog, window);
    }
}

void TopBar::loadWalletModel()
{
    // Upgrade wallet.
    if (walletModel->isHDEnabled()) {
        ui->pushButtonHDUpgrade->setVisible(false);
    } else {
        connect(ui->pushButtonHDUpgrade, &ExpandableButton::Mouse_Pressed, this, &TopBar::showUpgradeDialog);

        // Upgrade wallet timer, only once. launched 4 seconds after the wallet started.
        QTimer::singleShot(4000, [this](){
            showUpgradeDialog();
        });
    }

    connect(walletModel, &WalletModel::balanceChanged, this, &TopBar::updateBalances);
    connect(walletModel->getOptionsModel(), &OptionsModel::displayUnitChanged, this, &TopBar::updateDisplayUnit);
    connect(walletModel, &WalletModel::encryptionStatusChanged, this, &TopBar::refreshStatus);
    // Ask for passphrase if needed
    connect(walletModel, &WalletModel::requireUnlock, this, &TopBar::unlockWallet);
    // update the display unit, to not use the default ("blockidcoin")
    updateDisplayUnit();

    refreshStatus();
    onColdStakingClicked();

    isInitializing = false;
}
/*
void TopBar::updateTorIcon()
{
    std::string ip_port;
    bool torEnabled = clientModel->getTorInfo(ip_port);

    if (torEnabled) {
        if (!ui->pushButtonTor->isChecked()) {
            ui->pushButtonTor->setChecked(true);
            ui->pushButtonTor->setButtonClassStyle("cssClass", "btn-check-tor", true);
        }
        QString ip_port_q = QString::fromStdString(ip_port);
        ui->pushButtonTor->setButtonText(tr("Tor Active: %1").arg(ip_port_q));
    } else {
        if (ui->pushButtonTor->isChecked()) {
            ui->pushButtonTor->setChecked(false);
            ui->pushButtonTor->setButtonClassStyle("cssClass", "btn-check-tor-inactive", true);
            ui->pushButtonTor->setButtonText(tr("Tor Disabled"));
        }
    }
}
*/
void TopBar::refreshStatus()
{
    // Check lock status
    if (!this->walletModel)
        return;

    WalletModel::EncryptionStatus encStatus = walletModel->getEncryptionStatus();

    switch (encStatus) {
        case WalletModel::EncryptionStatus::Unencrypted:
            ui->pushButtonLock->setButtonText(tr("Wallet Unencrypted"));
            ui->pushButtonLock->setButtonClassStyle("cssClass", "btn-check-status-unlock", true);
            break;
        case WalletModel::EncryptionStatus::Locked:
            ui->pushButtonLock->setButtonText(tr("Wallet Locked"));
            ui->pushButtonLock->setButtonClassStyle("cssClass", "btn-check-status-lock", true);
            break;
        case WalletModel::EncryptionStatus::UnlockedForStaking:
            ui->pushButtonLock->setButtonText(tr("Wallet Unlocked for staking"));
            ui->pushButtonLock->setButtonClassStyle("cssClass", "btn-check-status-staking", true);
            break;
        case WalletModel::EncryptionStatus::Unlocked:
            ui->pushButtonLock->setButtonText(tr("Wallet Unlocked"));
            ui->pushButtonLock->setButtonClassStyle("cssClass", "btn-check-status-unlock", true);
            break;
    }
    updateStyle(ui->pushButtonLock);
}

void TopBar::updateDisplayUnit()
{
    if (walletModel && walletModel->getOptionsModel()) {
        int displayUnitPrev = nDisplayUnit;
        nDisplayUnit = walletModel->getOptionsModel()->getDisplayUnit();
        if (displayUnitPrev != nDisplayUnit)
            updateBalances(walletModel->getBalance(), walletModel->getUnconfirmedBalance(), walletModel->getImmatureBalance(),
                           walletModel->getWatchBalance(), walletModel->getWatchUnconfirmedBalance(), walletModel->getWatchImmatureBalance(),
                           walletModel->getDelegatedBalance(), walletModel->getColdStakedBalance());
    }
}

void TopBar::updateBalances(const CAmount& balance, const CAmount& unconfirmedBalance, const CAmount& immatureBalance,
                            const CAmount& watchOnlyBalance, const CAmount& watchUnconfBalance, const CAmount& watchImmatureBalance,
                            const CAmount& delegatedBalance, const CAmount& coldStakedBalance)
{
    // Locked balance. //TODO move this to the signal properly in the future..
    CAmount nLockedBalance = 0;
    if (walletModel) {
        nLockedBalance = walletModel->getLockedBalance();
    }
    availableTitle = nLockedBalance > 0 ? tr("Available (Locked included)") : tr("Available"); // shown by showPrice() below

    // BID Total
    QString totalBID = GUIUtil::formatBalance(balance, nDisplayUnit);

    // BID
    // Top
    ui->labelAmountTopBID->setText(totalBID);
    // Expanded
    ui->labelAmountBID->setText(totalBID);
    ui->labelPendingBID->setText(GUIUtil::formatBalance(unconfirmedBalance, nDisplayUnit));
    ui->labelImmatureBID->setText(GUIUtil::formatBalance(immatureBalance, nDisplayUnit));
    ui->labelImmatureBID->setToolTip(tr("Coins that just staked (the staked coins plus the reward) and new rewards. They return to Available after 90 blocks (about 1.5 hours)."));

    // BID 3.0: premine vesting and 1-year collateral lock; not in Available, shown on its own
    const CAmount nVesting = walletModel ? walletModel->getVestingLockedBalance() : 0;
    ui->containerVesting->setVisible(nVesting > 0);
    ui->labelVestingBID->setText(GUIUtil::formatBalance(nVesting, nDisplayUnit));
    ui->containerVesting->setToolTip(tr("Coins you own that can't be sent or staked yet: premine locked by the vesting schedule, and outputs of exactly the masternode collateral amount (locked for 1 year). They are not in Available and not in coin control."));

    lastTotalBalance = balance;
    showPrice();
}

static double jsonNumber(const QJsonValue& v)
{
    return v.isString() ? v.toString().toDouble() : v.toDouble(-1);
}

void TopBar::fetchPrice()
{
    if (!priceNam) return;
    const QString id = QString::fromStdString(GetArg("-pricecoingeckoid", "blockidcoin"));
    QNetworkRequest req(QUrl("https://api.coingecko.com/api/v3/simple/price?ids=" + id + "&vs_currencies=usd"));
    req.setRawHeader("User-Agent", "BLOCKIDCOIN-Wallet");
    QNetworkReply* reply = priceNam->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, id]() {
        reply->deleteLater();
        double price = -1;
        if (reply->error() == QNetworkReply::NoError)
            price = jsonNumber(QJsonDocument::fromJson(reply->readAll()).object().value(id).toObject().value("usd"));
        if (price > 0) {
            bidPriceUsd = price;
            showPrice();
        } else {
            fetchPriceFallback(); // not listed on CoinGecko (yet): use the exchange price
        }
    });
}

void TopBar::fetchPriceFallback()
{
    QNetworkRequest req(QUrl(QString::fromStdString(GetArg("-priceurl", "https://sharesbits.com/api/v1/ticker/BIDUSDT"))));
    req.setRawHeader("User-Agent", "BLOCKIDCOIN-Wallet");
    QNetworkReply* reply = priceNam->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) return;
        const double price = jsonNumber(QJsonDocument::fromJson(reply->readAll()).object().value("last_price"));
        if (price > 0) {
            bidPriceUsd = price;
            showPrice();
        }
    });
}

void TopBar::showPrice()
{
    if (!labelPrice || bidPriceUsd <= 0) {
        if (labelPrice) labelPrice->setText("-");
        ui->labelTitle1->setText(availableTitle);
        return;
    }
    const double value = bidPriceUsd * (double)lastTotalBalance / COIN;
    labelPrice->setText("$" + QString::number(bidPriceUsd, 'f', bidPriceUsd < 1 ? 6 : 4));
    ui->labelTitle1->setText(availableTitle + "   ≈ $" + QLocale(QLocale::English).toString(value, 'f', 2));
}

void TopBar::resizeEvent(QResizeEvent *event)
{
    if (lockUnlockWidget && lockUnlockWidget->isVisible()) lockDropdownMouseLeave();
    if (netInfo) netInfo->setVisible(width() >= 1050); // hide on small windows so the balances keep their room
    QWidget::resizeEvent(event);
}

void TopBar::refreshProgressBarSize()
{
    QMetaObject::invokeMethod(this, "expandSync", Qt::QueuedConnection);
}

void TopBar::expandSync()
{
    if (progressBar) {
        progressBar->setMaximumWidth(ui->pushButtonSync->maximumWidth());
        progressBar->setFixedWidth(ui->pushButtonSync->width());
        progressBar->setMinimumWidth(ui->pushButtonSync->width() - 2);
    }
}

void TopBar::updateHDState(const bool& upgraded, const QString& upgradeError)
{
    if (upgraded) {
        ui->pushButtonHDUpgrade->setVisible(false);
        if (ask("HD Upgrade Complete", tr("The wallet has been successfully upgraded to HD.") + "\n" +
                tr("It is advised to make a backup.") + "\n\n" + tr("Do you wish to backup now?") + "\n\n")) {
            // backup wallet
            QString filename = GUIUtil::getSaveFileName(this,
                                                tr("Backup Wallet"), QString(),
                                                tr("Wallet Data (*.dat)"), NULL);
            if (!filename.isEmpty()) {
                inform(walletModel->backupWallet(filename) ? tr("Backup created") : tr("Backup creation failed"));
            } else {
                warn(tr("Backup creation failed"), tr("no file selected"));
            }
        } else {
            inform(tr("Wallet upgraded successfully, but no backup created.") + "\n" +
                    tr("WARNING: remember to make a copy of your wallet.dat file!"));
        }
    } else {
        warn(tr("Upgrade Wallet Error"), upgradeError);
    }
}

void TopBar::run(int type)
{
    if (type == REQUEST_UPGRADE_WALLET) {
        std::string upgradeError;
        bool ret = this->walletModel->upgradeWallet(upgradeError);
        QMetaObject::invokeMethod(this,
                "updateHDState",
                Qt::QueuedConnection,
                Q_ARG(bool, ret),
                Q_ARG(QString, QString::fromStdString(upgradeError))
        );
    }
}

void TopBar::onError(QString error, int type)
{
    if (type == REQUEST_UPGRADE_WALLET) {
        warn(tr("Upgrade Wallet Error"), error);
    }
}

// ---- BID 3.0: network info (blank area left of the QR button) ----

// same number style and unit as the balances (e.g. "10,000 BID", "0.75 tBID" on testnet)
static QString formatBID(CAmount v)
{
    return BitcoinUnits::format(BitcoinUnits::BID, v, false, BitcoinUnits::separatorAlways, true) + " " + BitcoinUnits::name(BitcoinUnits::BID);
}

void TopBar::createNetInfo()
{
    netInfo = new QWidget(this);
    QGridLayout* grid = new QGridLayout(netInfo);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(32);
    grid->setVerticalSpacing(0);

    QFont light;
    light.setWeight(QFont::Light);
    const QStringList titles = {tr("Staking reward"), tr("Masternode reward"), tr("MN collateral"),
                                tr("Collateral change in"), tr("Block height")};
    QLabel** values[] = {&lblStakeReward, &lblMnReward, &lblCollateral, &lblBlocksLeft, &lblHeight};
    // 3 columns x 2 rows (title above value): rewards | collateral | height
    const int pos[][2] = {{0, 0}, {1, 0}, {0, 1}, {1, 1}, {0, 2}}; // {row, column}
    for (int i = 0; i < titles.size(); i++) {
        QLabel* t = new QLabel(titles[i], netInfo);
        setCssProperty(t, "text-title-topbar");
        t->setFont(light);
        *values[i] = new QLabel("-", netInfo);
        setCssProperty(*values[i], "amount-small-topbar");
        grid->addWidget(t, pos[i][0] * 2, pos[i][1]);
        grid->addWidget(*values[i], pos[i][0] * 2 + 1, pos[i][1]);
    }
    if (labelPrice) { // 6th cell: live BID price
        QLabel* t = new QLabel(tr("BID price"), netInfo);
        setCssProperty(t, "text-title-topbar");
        t->setFont(light);
        labelPrice->setParent(netInfo);
        labelPrice->setText("-");
        grid->addWidget(t, 2, 2);
        grid->addWidget(labelPrice, 3, 2);
    }
    grid->setRowMinimumHeight(1, 34); // small gap between the two rows
    lblStakeReward->setToolTip(tr("Reward for each block you stake (per block, this phase)"));
    lblMnReward->setToolTip(tr("Reward paid to a masternode for each block (only created when a masternode is online)"));
    lblCollateral->setToolTip(tr("Collateral needed for a new masternode now"));
    lblBlocksLeft->setToolTip(tr("Blocks left until the masternode collateral goes up (about 1 block per minute)"));

    // botton_container: [balances] [spacer] [QR] -> [balances] [gap] [network info] [spacer] [QR]
    ui->botton_container->insertSpacing(1, 30);
    ui->botton_container->insertWidget(2, netInfo, 0, Qt::AlignVCenter);
}

void TopBar::updateNetInfo(int height)
{
    if (!netInfo) return;
    const int next = height + 1; // the block being staked next
    const int lastPoW = Params().GetConsensus().height_last_PoW;

    if (next <= lastPoW) {
        lblStakeReward->setText(tr("from block %1").arg(lastPoW + 1));
        lblMnReward->setText(tr("from block %1").arg(lastPoW + 1));
    } else {
        const CAmount value = GetBlockValue(next);
        const CAmount mn = GetMasternodePayment(next, value);
        lblStakeReward->setText(formatBID(value - mn));
        lblMnReward->setText(formatBID(mn));
    }

    lblCollateral->setText(QLocale(QLocale::English).toString((qlonglong)GetMNCollateral(next)) + " " + BitcoinUnits::name(BitcoinUnits::BID));

    const int phase = GetBIDPhase(next);
    if (phase >= BID_LAST_PHASE) {
        lblBlocksLeft->setText(tr("none (final)"));
    } else {
        const int changeAt = (phase + 1) * BID_PHASE_BLOCKS + 1;
        lblBlocksLeft->setText(tr("%1 blocks").arg(QLocale(QLocale::English).toString(changeAt - next)));
        lblBlocksLeft->setToolTip(tr("At block %1 the collateral becomes %2")
                                      .arg(changeAt).arg(QLocale(QLocale::English).toString((qlonglong)GetMNCollateral(changeAt)) + " " + BitcoinUnits::name(BitcoinUnits::BID)));
    }

    lblHeight->setText(QLocale(QLocale::English).toString(height));
}

