// Copyright (c) 2026 The Blockidcoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef BLOCKIDCOIN_MNMONITOR_H
#define BLOCKIDCOIN_MNMONITOR_H

#include <map>
#include <string>
#include <QStringList>

/**
 * Smart masternode monitor: checks this wallet's masternodes (masternode.conf) every minute and warns
 * BEFORE a node stops earning:
 *  - not in the network list / not ENABLED                 -> offline now
 *  - no ping for 40+ min (dropped at 120 min)              -> "goes offline in ~N min, check the server"
 *  - collateral won't match the next phase within 1 day    -> "add X BID before block N"
 * Each problem is reported once, and again only when it changes or is fixed.
 */
class MnMonitor
{
public:
    /** New alerts since the last call (empty when nothing changed). */
    QStringList check();

private:
    std::map<std::string, std::string> lastState; // alias -> last problem ("" = OK)
};

#endif // BLOCKIDCOIN_MNMONITOR_H
