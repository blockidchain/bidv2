// Copyright (c) 2026 The Blockidcoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "qt/blockidcoin/mnmonitor.h"

#include "main.h"
#include "masternode-sync.h"
#include "masternode.h"
#include "masternodeconfig.h"
#include "masternodeman.h"
#include "timedata.h"
#include "uint256.h"

#include <QObject>

static const int64_t WARN_PING_SECONDS = 40 * 60;       // normal pings come every 5 min
static const int WARN_PHASE_BLOCKS = 1440;              // ~1 day before a collateral change

QStringList MnMonitor::check()
{
    QStringList alerts;
    if (!masternodeSync.IsBlockchainSynced()) return alerts; // the list is not reliable yet

    int nHeight;
    {
        LOCK(cs_main);
        nHeight = chainActive.Height();
    }
    const int nextPhaseStart = (GetBIDPhase(nHeight + 1) + 1) * BID_PHASE_BLOCKS + 1;
    const int64_t nextCollateral = GetMNCollateral(nextPhaseStart);
    const bool phaseSoon = GetBIDPhase(nHeight + 1) < BID_LAST_PHASE && nextPhaseStart - nHeight <= WARN_PHASE_BLOCKS;

    for (const CMasternodeConfig::CMasternodeEntry& mne : masternodeConfig.getEntries()) {
        const std::string alias = mne.getAlias();
        int nIndex;
        if (!mne.castOutputIndex(nIndex)) continue;
        CTxIn txIn(uint256S(mne.getTxHash()), uint32_t(nIndex));
        CMasternode* pmn = mnodeman.Find(txIn);

        QString problem;
        if (!pmn) {
            problem = QObject::tr("Masternode %1 is OFFLINE: it is not in the network list. Start it from the Masternodes page.")
                          .arg(QString::fromStdString(alias));
        } else {
            const std::string status = pmn->Status();
            const int64_t pingAge = GetAdjustedTime() - pmn->lastPing.sigTime;
            if (status != "ENABLED" && status != "ACTIVE") { // ACTIVE = just started, waiting for its 2nd ping
                problem = QObject::tr("Masternode %1 is %2 and earns nothing. Check the server and restart it.")
                              .arg(QString::fromStdString(alias), QString::fromStdString(status));
            } else if (pingAge > WARN_PING_SECONDS) {
                const int64_t left = std::max<int64_t>(0, (MASTERNODE_EXPIRATION_SECONDS - pingAge) / 60);
                problem = QObject::tr("Masternode %1 has not pinged for %2 min. It goes offline in about %3 min: check the server now.")
                              .arg(QString::fromStdString(alias)).arg(pingAge / 60).arg(left);
            } else if (phaseSoon && pmn->nCollateralValue > 0 && pmn->nCollateralValue != nextCollateral * COIN) {
                problem = QObject::tr("Masternode %1: collateral becomes %2 BID at block %3 (%4 blocks left). "
                                      "Move it to a new %2 BID collateral, or it stops earning.")
                              .arg(QString::fromStdString(alias)).arg(nextCollateral).arg(nextPhaseStart).arg(nextPhaseStart - nHeight);
            }
        }

        const std::string key = problem.toStdString();
        auto it = lastState.find(alias);
        if (it == lastState.end()) {
            if (!problem.isEmpty()) alerts << problem;
        } else if (it->second != key) {
            alerts << (problem.isEmpty() ? QObject::tr("Masternode %1 is OK again.").arg(QString::fromStdString(alias)) : problem);
        }
        lastState[alias] = key;
    }
    return alerts;
}
